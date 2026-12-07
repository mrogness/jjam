/** @file buttons_lgpio.cpp
 * @brief Pull-up GPIO backend; shares no line ownership with the LCD driver.
 */
#include "buttons_lgpio.h"
#include <lgpio.h>

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <string>

namespace hardware {
namespace {
int number(const std::string &value) {
  std::size_t end = 0;
  const int result = std::stoi(value, &end);
  if (end != value.size() || result < 0)
    throw std::invalid_argument("Expected a nonnegative GPIO number: " + value);
  return result;
}
} // namespace

GpioButtons::GpioButtons(int displayHandle) {
  if (const char *value = std::getenv("JJAM_BUTTON_PINS")) {
    std::istringstream input(value);
    std::string part;
    for (auto &pin : pins_) {
      if (!std::getline(input, part, ',') || part.empty())
        throw std::invalid_argument(
            "JJAM_BUTTON_PINS needs four comma-separated BCM pins");
      pin = number(part);
    }
    if (input.peek() != std::char_traits<char>::eof() ||
        std::string(value).back() == ',')
      throw std::invalid_argument("JJAM_BUTTON_PINS needs exactly four pins");
  }
  validateButtonPins(pins_);
  if (const char *value = std::getenv("JJAM_BUTTON_ACTIONS")) {
    std::istringstream input(value);
    std::string part;
    for (auto &command : commands_) {
      if (!std::getline(input, part, ',') || part.size() != 1 ||
          std::string("obnlspqr").find(part) == std::string::npos)
        throw std::invalid_argument(
            "JJAM_BUTTON_ACTIONS needs four letters from o,b,n,l,s,p,q,r");
      command = part;
    }
    if (input.peek() != std::char_traits<char>::eof() ||
        std::string(value).back() == ',')
      throw std::invalid_argument(
          "JJAM_BUTTON_ACTIONS needs exactly four actions");
  }
  ownsHandle_ = displayHandle < 0;
  const char *chip = std::getenv("JJAM_GPIOCHIP");
  handle_ =
      ownsHandle_ ? lgGpiochipOpen(chip ? number(chip) : 0) : displayHandle;
  if (handle_ < 0)
    throw std::runtime_error("Cannot open button gpiochip (lgpio " +
                             std::to_string(handle_) + ")");
  try {
    for (int pin : pins_) {
      // DEV_ModuleInit claims these as keypad inputs with no bias. Reclaim
      // only the selected lines on the same borrowed handle with pull-ups.
      constexpr std::array<int, 8> keypad{5, 6, 13, 16, 19, 20, 21, 26};
      if (!ownsHandle_ &&
          std::find(keypad.begin(), keypad.end(), pin) != keypad.end()) {
        const int freed = lgGpioFree(handle_, pin);
        if (freed < 0)
          throw std::runtime_error("Cannot release LCD keypad GPIO " +
                                   std::to_string(pin));
      }
      const int result = lgGpioClaimInput(handle_, LG_SET_PULL_UP, pin);
      if (result < 0)
        throw std::runtime_error("Cannot claim button GPIO " +
                                 std::to_string(pin) + " (lgpio " +
                                 std::to_string(result) + ")");
      ++claimed_;
    }
  } catch (...) {
    close();
    throw;
  }
}

GpioButtons::~GpioButtons() { close(); }

void GpioButtons::close() noexcept {
  if (handle_ < 0)
    return;
  for (std::size_t i = 0; i < claimed_; ++i)
    lgGpioFree(handle_, pins_[i]);
  if (ownsHandle_)
    lgGpiochipClose(handle_);
  handle_ = -1;
  claimed_ = 0;
}

bool GpioButtons::readHigh(int pin) const {
  const int result = lgGpioRead(handle_, pin);
  if (result < 0)
    throw std::runtime_error("Cannot read button GPIO " + std::to_string(pin) +
                             " (lgpio " + std::to_string(result) + ")");
  return result != 0;
}
} // namespace hardware
