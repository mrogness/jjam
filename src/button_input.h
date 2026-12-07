/** @file button_input.h
 * @brief Hardware-loop button HAL and debounce state, independent of GPIO APIs.
 */
#pragma once

#include <array>
#include <chrono>
#include <functional>
#include <optional>
#include <string>

namespace hardware {

/** @brief BCM pins in capture/stop, previous, next, replay/restart order.
 * @details Defaults match physical header pins 29, 31, 37 and 36.
 * Connect each normally-open switch between its GPIO and ground. The backend
 * enables a 3.3 V pull-up, apparantly we should never connect a button input to
 * 5 V.
 */
using ButtonPins = std::array<int, 4>;

/** @brief Translate active-low switch levels into one command per stable press.
 * @details Poll every 10 ms while idle or playing. Both edges require 30 ms of
 * stability. Held switches never repeat. A switch held at startup must first be
 * released. Capture/OCR/TTS are synchronous, so presses during those operations
 * are not queued. Simultaneous presses use capture, previous, next, replay
 * priority (physical top, left, right, bottom) and consume the other presses to
 * avoid delayed actions.
 */
class ButtonInput {
public:
  using Clock = std::chrono::steady_clock; ///< Monotonic debounce clock.
  using ReadLevel =
      std::function<bool(int)>; ///< true = high/released; may throw.
  /** @brief Initialize debounce state from the current physical levels.
   * @param pins BCM GPIO assignments in action order.
   * @param readLevel HAL callback that reads one GPIO level.
   * @param commands Commands in physical top, left, right, bottom order.
   * @param now Initial monotonic timestamp (injectable for tests).
   */
  ButtonInput(ButtonPins pins, ReadLevel readLevel,
              std::array<std::string, 4> commands = {"o", "b", "n", "l"},
              Clock::time_point now = Clock::now());
  /** @brief Sample all switches and consume any newly debounced presses.
   * @param now Current monotonic time.
   * @return The configured command for one press; nullopt if none became
   * stable.
   */
  std::optional<std::string> poll(Clock::time_point now = Clock::now());

private:
  struct State {
    bool rawHigh;
    bool stableHigh;
    Clock::time_point changed;
  };
  ButtonPins pins_;
  std::array<std::string, 4> commands_;
  ReadLevel readLevel_;
  std::array<State, 4> states_{};
};

/** @brief Validate unique pins against the Pi 4 header and LCD reservations.
 * @param pins BCM GPIO assignments.
 * @throws std::invalid_argument For duplicates or reserved/non-header GPIOs.
 */
void validateButtonPins(const ButtonPins &pins);

} // namespace hardware
