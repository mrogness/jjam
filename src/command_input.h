/** @file command_input.h
 * @brief Merge keyboard commands and physical button presses for the loop.
 */
#pragma once
#include "button_input.h"

namespace hardware {
/** @brief Poll stdin and the button HAL without blocking button sampling.
 * @details Keyboard commands require Enter; physical presses do not. With
 * buttons enabled, stdin EOF disables keyboard input instead of quitting the
 * reader, allowing operation without an attached terminal.
 */
class CommandInput {
public:
  /** @brief Borrow the optional button HAL and keyboard descriptor.
   * @param buttons Button sampler, or pass nullptr for keyboard-only mode (such as for remote testing).
   * @param keyboardFd Readable descriptor; -1 disables keyboard input.
   */
  explicit CommandInput(ButtonInput *buttons, int keyboardFd = 0);
  /** @brief Wait for the next complete keyboard command or button action.
   * @param timeoutMs Maximum wait in milliseconds; negative waits indefinitely.
   * @return A command, nullopt on timeout, or q on keyboard-only EOF.
   * @throws std::runtime_error On keyboard or GPIO read failure.
   */
  std::optional<std::string> read(int timeoutMs);
private:
  ButtonInput *buttons_;
  int keyboardFd_;
  std::string pending_;
  bool overflow_ = false;
};
} // namespace hardware
