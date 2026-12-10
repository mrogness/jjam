/** @file main.cpp
 * @brief Hardware-loop adapters for buttons, display, RPiCamera, OCR and audio.
 */
#include <atomic>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <future>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../camera/RPiCamera.h"
#include "../camera/RequestHandler/StillFramePNG.h"
#include "../display/display.h"
#include "../ocr/ocr.h"
#include "../ocr/pipeline.h"
#include "buttons_lgpio.h"
#include "command_input.h"
#include "hardware_loop.h"
#include "tts/tts_pipeline.h"
#include <libcamera/formats.h>

/// Process environment forwarded unchanged to the audio player.
extern char **environ;
namespace fs = std::filesystem;

namespace {
// Pass arguments directly; paths and OCR text are never shell commands.
pid_t startProcess(std::vector<std::string> arguments) {
  std::vector<char *> argv;
  for (auto &argument : arguments)
    argv.push_back(argument.data());
  argv.push_back(nullptr);
  pid_t child;
  const int error =
      posix_spawnp(&child, argv[0], nullptr, nullptr, argv.data(), environ);
  if (error != 0)
    throw std::runtime_error("Cannot start " + arguments[0] + " (error " +
                             std::to_string(error) + ")");
  return child;
}

/** @brief Observe completion of the existing StillFramePNG handler.
 * @details The current handler fulfills its writer promise on sequence 10 but
 * has no readiness accessor. This adapter signals only after that existing
 * conversion succeeds. It skips blocking end()/finish() after a timeout or
 * callback failure, and carries callback/write errors back to the loop thread.
 * No camera buffers, formats or capture algorithms are implemented here.
 */
class CaptureCompletion : public RPiCamera::RequestHandler::StillFramePNG {
public:
  explicit CaptureCompletion(const char *filename) : StillFramePNG(filename) {}
  std::future<void> completion() { return done_.get_future(); }
  void fulfillRequest(libcamera::Request *request) override {
    if (finished_)
      return;
    try {
      if (request->status() == libcamera::Request::RequestCancelled)
        return;
      bool lastFrame = false;
      for (const auto &entry : request->buffers())
        lastFrame = lastFrame || entry.second->metadata().sequence == 10;
      StillFramePNG::fulfillRequest(request);
      if (lastFrame) {
        hasFrame_ = true;
        finished_ = true;
        done_.set_value();
      }
    } catch (...) {
      finished_ = true;
      done_.set_exception(std::current_exception());
    }
  }
  void end() override {
    if (hasFrame_)
      StillFramePNG::end();
  }
  void finish() override {
    if (!hasFrame_)
      return;
    try {
      StillFramePNG::finish();
    } catch (...) {
      writeError_ = std::current_exception();
    }
  }
  void checkWrite() const {
    if (writeError_)
      std::rethrow_exception(writeError_);
  }

private:
  std::promise<void> done_;
  std::atomic<bool> finished_{false};
  std::atomic<bool> hasFrame_{false};
  std::exception_ptr writeError_;
};

/** @brief Capture through RPiCamera and its existing PNG request handler.
 * @param imagePath Destination kept alive until the handler has finished.
 * @return Whether a nonempty PNG was written.
 * @throws std::exception On setup, callback, timeout or write failure.
 */
bool captureImage(const fs::path &imagePath) {
  fs::remove(imagePath);
  const std::string filename = imagePath.string();
  RPiCamera::RPiCamera camera;
  const auto cameras = camera.getAvailableCameras();
  if (cameras.empty())
    throw std::runtime_error("No camera found");
  camera.setActiveCamera(cameras.front());
  auto config = camera.createConfig(libcamera::StreamRole::StillCapture);
  // StillFramePNG consumes planar YUV420, not arbitrary validated formats.
  config.getStreamConfig().pixelFormat = libcamera::formats::YUV420;
  if (!camera.makeConfiguration(config))
    throw std::runtime_error("Camera configuration failed");
  if (config.getStreamConfig().pixelFormat != libcamera::formats::YUV420)
    throw std::runtime_error("Camera does not support YUV420 still capture");
  auto handler = std::make_shared<CaptureCompletion>(filename.c_str());
  auto completed = handler->completion();
  if (!camera.setRequestHandler(handler))
    throw std::runtime_error("Camera handler setup failed");
  camera.startCamera();
  const bool ready =
      completed.wait_for(std::chrono::seconds(10)) == std::future_status::ready;
  camera.close();
  if (!ready)
    throw std::runtime_error("Camera capture timed out");
  completed.get();
  handler->checkWrite();
  return fs::is_regular_file(imagePath) && fs::file_size(imagePath) > 0;
}

// Own exactly one player. Always stop/reap it on navigation or exceptions.
class Player {
public:
  explicit Player(const fs::path &path)
      : child_(startProcess({"mpg123", "-q", path.string()})) {}
  ~Player() {
    if (child_ > 0) {
      kill(child_, SIGKILL);
      int status;
      while (waitpid(child_, &status, 0) == -1 && errno == EINTR) {
      }
    }
  }
  bool finished() {
    int status;
    pid_t result = waitpid(child_, &status, WNOHANG);
    if (result == 0 || (result == -1 && errno == EINTR))
      return false;
    child_ = -1;
    if (result == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
      throw std::runtime_error(
          "mpg123 playback failed; check the audio output");
    return true;
  }
  Player(const Player &) = delete;
  Player &operator=(const Player &) = delete;

private:
  pid_t child_;
};

} // namespace

/** @brief Initialize device adapters and run the reader until quit or fatal
 * input failure. */
int main() try {
  display::Display screen("Main Display", true);
  std::unique_ptr<hardware::GpioButtons> gpio;
  std::unique_ptr<hardware::ButtonInput> buttons;
  const char *buttonMode = std::getenv("JJAM_BUTTONS");
  if (buttonMode && std::string(buttonMode) != "0" &&
      std::string(buttonMode) != "1")
    throw std::invalid_argument("JJAM_BUTTONS must be 0 or 1");
  if (!buttonMode || std::string(buttonMode) != "0") {
    gpio = std::make_unique<hardware::GpioButtons>(screen.gpio_handle());
    buttons = std::make_unique<hardware::ButtonInput>(
        gpio->pins(), [&](int pin) { return gpio->readHigh(pin); },
        gpio->commands());
    screen.set_button_actions(gpio->commands());
    std::cout << "Buttons (top,left,right,bottom), BCM:";
    for (auto pin : gpio->pins())
      std::cout << ' ' << pin;
    std::cout << "; actions:";
    for (const auto &command : gpio->commands())
      std::cout << ' ' << command;
    std::cout << "\n";
  }
  hardware::CommandInput input(buttons.get());
  const fs::path imagePath = "capture.png";
  const fs::path processedImagePath = "capture_processed.png";
  const fs::path textPath = "ocr/text/text_out.txt";
  const fs::path outputDir = "output";
  std::unique_ptr<tts::PiperTTS> piper;
  std::unique_ptr<Player> player;
  hardware::LoopServices services{
      [&](int timeout) { return input.read(timeout); },
      [&] {
        // Validate the voice and prepare output before starting a new capture.
        piper = std::make_unique<tts::PiperTTS>(PIPER_EXECUTABLE_DEFAULT,
                                                PIPER_MODEL_DEFAULT);
        fs::create_directories(textPath.parent_path());
        return captureImage(imagePath);
      },
      [&] {
        return runPipeline(imagePath.string(), processedImagePath.string()) &&
               runOCR(processedImagePath.string(), textPath.string());
      },
      [&](const tts::SentenceReadyCallback &onReady) {
        return tts::textFileToMp3s(textPath, outputDir, *piper, onReady);
      },
      [&](const fs::path &path) { player = std::make_unique<Player>(path); },
      [&] { return player->finished(); },
      [&] { player.reset(); },
      [&](const std::string &text) { screen.show_status(text); },
      [&] { screen.show_preview_feed(); }};
  hardware::runHardwareLoop(services, std::cout, std::cerr);
  return 0;
} catch (const std::exception &error) {
  std::cerr << "Fatal: " << error.what() << '\n';
  return 1;
}
