/** @file button_input.cpp
 * @brief Debounced, active-low input for the hardware loop.
 */
#include "button_input.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace hardware {

void validateButtonPins(const ButtonPins &pins) {
  // Exclude SPI0, LCD controls/backlight, I2C, UART and power pins.
  constexpr std::array<int, 14> available{4,  5,  6,  12, 13, 16, 17,
                                          19, 20, 21, 22, 23, 24, 26};
  for (std::size_t i = 0; i < pins.size(); ++i) {
    if (std::find(available.begin(), available.end(), pins[i]) ==
        available.end())
      throw std::invalid_argument("Button GPIO " + std::to_string(pins[i]) +
                                  " is reserved or unavailable");
    if (std::find(pins.begin(), pins.begin() + i, pins[i]) != pins.begin() + i)
      throw std::invalid_argument("Button GPIO pins must be unique");
  }
}

ButtonInput::ButtonInput(ButtonPins pins, ReadLevel readLevel,
                         std::array<std::string, 4> commands,
                         Clock::time_point now)
    : pins_(pins), commands_(std::move(commands)),
      readLevel_(std::move(readLevel)) {
  validateButtonPins(pins_);
  for (std::size_t i = 0; i < pins_.size(); ++i) {
    const bool high = readLevel_(pins_[i]);
    states_[i] = {high, high, now};
  }
}

std::optional<std::string> ButtonInput::poll(Clock::time_point now) {
  constexpr auto debounce = std::chrono::milliseconds(30);
  std::optional<std::string> command;
  for (std::size_t i = 0; i < states_.size(); ++i) {
    auto &state = states_[i];
    const bool high = readLevel_(pins_[i]);
    if (high != state.rawHigh) {
      state.rawHigh = high;
      state.changed = now;
    }
    if (state.rawHigh != state.stableHigh && now - state.changed >= debounce) {
      state.stableHigh = state.rawHigh;
      if (!state.stableHigh && !command)
        command = commands_[i];
    }
  }
  return command;
}
} // namespace hardware
