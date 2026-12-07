/** @file DisplayWaveshare.cpp
 * @brief Landscape status cards, pipeline progress and contextual button hints.
 */
#include "display.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <utility>

extern "C" {
#include "DEV_Config.h"
#include "GUI_Paint.h"
#include "LCD_2inch.h"
#if USE_DEV_LIB
extern int GPIO_Handle;
#endif
}

namespace display {
namespace {
constexpr UWORD background = 0xEF7D;
constexpr UWORD ink = 0x1084;
constexpr UWORD muted = 0x52CA;
constexpr UWORD accent = 0x0473;
constexpr UWORD errorColor = 0xB8A3;
constexpr UWORD inactive = 0xD69A;

// The bundled fonts contain printable ASCII only. Consume UTF-8 continuations
// with their leading byte so one unsupported code point becomes one question
// mark.
std::string printable(const std::string &text) {
  std::string result;
  for (unsigned char ch : text) {
    if (ch >= 0x80 && ch < 0xC0)
      continue;
    result += ch == '\n' ? '\n' : (ch >= 32 && ch <= 126 ? char(ch) : '?');
  }
  return result;
}

std::vector<std::string> wrapped(const std::string &text, std::size_t columns,
                                 std::size_t rows) {
  std::vector<std::string> lines;
  std::string remaining = printable(text);
  while (!remaining.empty() && lines.size() < rows) {
    const auto newline = remaining.find('\n');
    std::size_t count = std::min(columns, remaining.size());
    if (newline <= count)
      count = newline;
    else if (count < remaining.size()) {
      const auto space = remaining.rfind(' ', count);
      if (space != std::string::npos && space > 0)
        count = space;
    }
    lines.push_back(remaining.substr(0, count));
    remaining.erase(0, count);
    if (!remaining.empty() && remaining.front() == '\n')
      remaining.erase(0, 1);
    else
      while (!remaining.empty() && remaining.front() == ' ')
        remaining.erase(0, 1);
  }
  if (!remaining.empty() && !lines.empty()) {
    auto &last = lines.back();
    last.resize(std::min(last.size(), columns - 3));
    last += "...";
  }
  return lines;
}

void box(int x, int y, int right, int bottom, UWORD color) {
  Paint_DrawRectangle(x, y, right, bottom, color, DOT_PIXEL_1X1,
                      DRAW_FILL_FULL);
}

void text(int x, int y, const std::string &value, sFONT &font, UWORD foreground,
          UWORD bg, int maxWidth) {
  auto line = printable(value);
  line.resize(
      std::min(line.size(), static_cast<std::size_t>(maxWidth / font.Width)));
  // This bundled Paint_DrawString_EN reverses the two color arguments when
  // calling Paint_DrawChar. Compensate here without changing vendor sources.
  Paint_DrawString_EN(x, y, line.c_str(), &font, bg, foreground);
}

std::string actionName(const std::string &command, bool playing) {
  if (command == "o")
    return playing ? "Stop" : "Capture";
  if (command == "b")
    return "Previous";
  if (command == "n")
    return "Next";
  if (command == "l")
    return playing ? "Restart" : "Replay";
  if (command == "s")
    return "Stop";
  if (command == "r")
    return "Restart";
  if (command == "p")
    return "Preview";
  if (command == "q")
    return "Quit";
  return "-";
}
} // namespace

Display::Display(std::string display_name, bool initialized)
    : display_initialized(false), display_name(std::move(display_name)),
      width(LCD_2IN_HEIGHT), height(LCD_2IN_WIDTH),
      frame_buffer(static_cast<std::size_t>(LCD_2IN_WIDTH) * LCD_2IN_HEIGHT,
                   WHITE) {
  if (!initialized)
    return;
  display_initialized = initialize_spi_display();
  if (!display_initialized)
    std::cerr << "Display init failed for " << this->display_name
              << "; running without LCD output.\n";
  else
    flush();
}

Display::~Display() { shutdown_spi_display(); }

bool Display::initialize_spi_display() {
  if (DEV_ModuleInit() != 0) {
    std::cerr << "Waveshare DEV_ModuleInit failed.\n";
    return false;
  }
  LCD_2IN_Init();
  LCD_2IN_Clear(WHITE);
  LCD_SetBacklight(1010);
  Paint_NewImage(reinterpret_cast<UWORD *>(frame_buffer.data()), LCD_2IN_WIDTH,
                 LCD_2IN_HEIGHT, ROTATE_270, WHITE, 16);
  Paint_SetRotate(ROTATE_270);
  Paint_SelectImage(reinterpret_cast<UWORD *>(frame_buffer.data()));
  Paint_Clear(WHITE);
  return true;
}

void Display::shutdown_spi_display() {
  if (display_initialized)
    DEV_ModuleExit();
  display_initialized = false;
}

int Display::gpio_handle() const {
#if USE_DEV_LIB
  return display_initialized ? GPIO_Handle : -1;
#else
  return -1;
#endif
}

void Display::set_button_actions(const std::array<std::string, 4> &actions) {
  actions_ = actions;
}

void Display::render_status_screen(const std::string &status_text) {
  if (!display_initialized)
    return;
  const bool failed = status_text.rfind("Error", 0) == 0;
  const bool playing = status_text.rfind("Speaking", 0) == 0;
  int step = -1;
  std::string title = "READY TO READ";
  if (status_text.rfind("Captur", 0) == 0) {
    step = 0;
    title = "CAPTURING PAGE";
  }
  if (status_text.rfind("Recogn", 0) == 0 || status_text.rfind("OCR", 0) == 0) {
    step = 1;
    title = "READING TEXT";
  }
  if (status_text.rfind("Creating", 0) == 0 ||
      status_text.rfind("TTS", 0) == 0) {
    step = 2;
    title = "PREPARING AUDIO";
  }
  if (playing) {
    step = 3;
    title = "READING ALOUD";
  }
  if (failed)
    title = "PLEASE TRY AGAIN";
  if (status_text.rfind("Live preview", 0) == 0)
    title = "CAMERA PREVIEW";
  const UWORD highlight = failed ? errorColor : accent;

  Paint_SelectImage(reinterpret_cast<UWORD *>(frame_buffer.data()));
  // Paint_Clear writes raw words, whereas Paint_SetPixel byte-swaps RGB565.
  Paint_Clear(static_cast<UWORD>((background << 8) | (background >> 8)));
  box(0, 0, width - 1, 39, ink);
  text(16, 10, "JJAM", Font20, WHITE, ink, 90);
  text(182, 15, "ASSISTIVE READER", Font12, WHITE, ink, 124);
  text(16, 52, title, Font12, highlight, background, width - 32);
  box(12, 76, width - 13, 164, WHITE);
  box(12, 76, 16, 164, highlight);
  auto lines = wrapped(status_text, (width - 48) / Font20.Width, 3);
  for (std::size_t i = 0; i < lines.size(); ++i)
    text(24, 85 + int(i) * 24, lines[i], Font20, ink, WHITE, width - 48);

  // Determinate progress only when the loop actually provides a ratio.
  int current = 0, total = 0;
  const auto slash = status_text.find('/');
  if (slash != std::string::npos) {
    const auto space = status_text.rfind(' ', slash);
    std::istringstream ratio(
        status_text.substr(space == std::string::npos ? 0 : space + 1));
    char separator;
    if (!(ratio >> current >> separator >> total) || separator != '/' ||
        total <= 0 || current < 0 || current > total)
      total = 0;
  }
  box(12, 172, width - 13, 175, inactive);
  if (total > 0 && current > 0)
    box(12, 172, 12 + int((width - 25) * (double(current) / total)), 175,
        highlight);

  const std::array<std::string, 4> steps{"CAPTURE", "OCR", "SPEECH", "PLAY"};
  for (int i = 0; i < 4; ++i) {
    const int x = 12 + i * 76;
    const UWORD color = i == step ? highlight : inactive;
    box(x, 184, x + 67, 201, color);
    text(x + 4, 187, steps[i], Font12, i == step ? WHITE : ink, color, 63);
  }
  text(12, 211, "Top " + actionName(actions_[0], playing), Font12, ink,
       background, 148);
  text(164, 211, "Left " + actionName(actions_[1], playing), Font12, ink,
       background, 144);
  text(12, 226, "Right " + actionName(actions_[2], playing), Font12, ink,
       background, 148);
  text(164, 226, "Bottom " + actionName(actions_[3], playing), Font12, ink,
       background, 144);
  flush();
}

void Display::show_status(const std::string &value) {
  std::cout << value << std::endl;
  render_status_screen(value);
}

std::string Display::show_tts_status() {
  render_status_screen("TTS ready");
  return "TTS status displayed";
}

std::string Display::show_ocr_status() {
  render_status_screen("OCR ready");
  return "OCR status displayed";
}

std::string Display::show_preview_feed() {
  render_status_screen("Live preview unavailable. Capture a page to read.");
  return "Live preview unavailable";
}

void Display::flush() {
  if (display_initialized)
    LCD_2IN_Display(reinterpret_cast<UBYTE *>(frame_buffer.data()));
}
} // namespace display
