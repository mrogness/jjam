/** @file hardware_loop.h
 * @brief Injectable device operations and the reader hardware-loop contract.
 */
#pragma once

#include <functional>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

#include "tts/tts_pipeline.h"

namespace hardware {

/** @brief Sentence audio for the most recently recognized page. */
using Audio = std::vector<tts::SentenceAudio>;

/** @brief Device adapters supplied by main.cpp or hardware-free tests.
 * @details All callback functions must be supplied. Capture, recognition and
 * synthesis run synchronously. This meanst that inputs are serviced while idle
 * and during playback.
 */
struct LoopServices {
  /// A command or nullopt; negative timeout waits indefinitely. EOF policy
  /// belongs to the adapter.
  std::function<std::optional<std::string>(int timeoutMs)> readCommand;
  std::function<bool()> capture;   ///< Capture a new page; false means failure.
  std::function<bool()> recognize; ///< Recognize the captured page.
  std::function<Audio(const tts::SentenceReadyCallback &)>
      synthesize; ///< Produce sentence audio.
  std::function<void(const std::filesystem::path &)>
      startPlayback;                      ///< Start one sentence.
  std::function<bool()> playbackFinished; ///< Query the current player.
  /// Must not throw; called once for every successfully started player.
  std::function<void()> stopPlayback;
  std::function<void(const std::string &)>
      showStatus;                    ///< Log/render loop state.
  std::function<void()> showPreview; ///< Show live-preview availability.
};

/** @brief Run capture/OCR/TTS and sentence navigation until q.
 * @param services Device callbacks, borrowed for the duration of this call.
 * @param out User-facing command and sentence output.
 * @param errors Recoverable pipeline/player diagnostics.
 * @details Idle: o captures, l replays, p shows preview availability. Playback:
 * o/s stops, b goes back, n advances, l/r restarts the sentence, q quits.
 * Failed new captures invalidate old audio. Player cleanup runs on every exit.
 * @par Button configuration (BCM numbering)
 * Defaults in physical top/left/right/bottom order: GPIO 5/6/26/16,
 * header pins 29/31/37/36. Each switch closes to ground.
 * Set JJAM_BUTTON_PINS=5,6,26,16 to change pins, or
 * JJAM_BUTTON_ACTIONS=o,b,n,l to swap actions without moving wires.
 * Set JJAM_BUTTONS=0 for keyboard-only operation. Pin pull-ups and button
 * debounce are supplied by the HAL. The issue of the LCD's third party code
 * claiming these pins for keypad input claims are handled before use.
 * @throws std::exception For idle input or display adapter failures.
 */
void runHardwareLoop(LoopServices &services, std::ostream &out,
                     std::ostream &errors);

} // namespace hardware
