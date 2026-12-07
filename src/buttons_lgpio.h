/** @file buttons_lgpio.h
 * @brief Raspberry Pi lgpio backend for hardware-loop buttons.
 */
#pragma once
#include "button_input.h"

namespace hardware {
/** @brief Own only the GPIO lines claimed for the four external switches.
 * @details Borrows the initialized LCD gpiochip handle. Without that handle,
 * opens gpiochip0 on Pi 4 by default; JJAM_GPIOCHIP selects a different
 * fallback chip. JJAM_BUTTON_PINS accepts four comma-separated BCM numbers in
 * top, left, right, bottom order (default 5,6,26,16). JJAM_BUTTON_ACTIONS
 * accepts four command letters in the same order (default o,b,n,l). Set
 * JJAM_BUTTONS=0 for keyboard-only operation. Configuration and claim failures
 * are fatal, so wiring errors cannot silently leave the controls unresponsive.
 */
class GpioButtons {
public:
  /** @brief Open the configured chip and claim inputs with pull-ups.
   * @param displayHandle Borrowed Waveshare handle, or -1 to open a private
   * chip.
   * @throws std::exception For invalid configuration or GPIO access failures.
   */
  explicit GpioButtons(int displayHandle = -1);
  /** @brief Release claimed inputs and close this backend's chip handle. */
  ~GpioButtons();
  GpioButtons(const GpioButtons &) = delete;
  GpioButtons &operator=(const GpioButtons &) = delete;
  /** @brief Return the validated BCM assignments in action order. */
  const ButtonPins &pins() const { return pins_; }
  /** @brief Commands in physical top, left, right, bottom order. */
  const std::array<std::string, 4> &commands() const { return commands_; }
  /** @brief Read a claimed input; true means released.
   * @param pin Claimed BCM GPIO number.
   * @throws std::runtime_error When the GPIO read fails.
   */
  bool readHigh(int pin) const;

private:
  ButtonPins pins_{5, 6, 26, 16};
  std::array<std::string, 4> commands_{"o", "b", "n", "l"};
  bool ownsHandle_ = false;
  int handle_ = -1;
  std::size_t claimed_ = 0;
  void close() noexcept;
};
} // namespace hardware
