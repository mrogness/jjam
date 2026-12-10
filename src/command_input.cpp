/** @file command_input.cpp
 * @brief Ten-millisecond GPIO sampling alongside line-based keyboard input.
 */
#include "command_input.h"
#include <algorithm>
#include <cerrno>
#include <poll.h>
#include <stdexcept>
#include <unistd.h>

namespace hardware {
CommandInput::CommandInput(ButtonInput *buttons, int keyboardFd)
    : buttons_(buttons), keyboardFd_(keyboardFd) {}

std::optional<std::string> CommandInput::read(int timeoutMs) {
  const auto start = ButtonInput::Clock::now();
  for (;;) {
    if (buttons_) {
      if (auto command = buttons_->poll())
        return command;
    } else if (keyboardFd_ < 0)
      return "q";
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                             ButtonInput::Clock::now() - start)
                             .count();
    const int remaining =
        timeoutMs < 0 ? -1 : std::max(0, timeoutMs - int(elapsed));
    const int wait =
        buttons_ ? (remaining < 0 ? 10 : std::min(10, remaining)) : remaining;
    pollfd keyboard{keyboardFd_, POLLIN, 0};
    const int result = ::poll(&keyboard, 1, wait);
    if (result < 0) {
      if (errno == EINTR)
        continue;
      throw std::runtime_error("Cannot poll keyboard input");
    }
    if (keyboard.revents & POLLNVAL)
      keyboardFd_ = -1;
    else if (keyboard.revents & (POLLIN | POLLHUP | POLLERR)) {
      char ch;
      const auto count = ::read(keyboardFd_, &ch, 1);
      if (count < 0) {
        if (errno == EINTR)
          continue;
        throw std::runtime_error("Cannot read keyboard input");
      }
      if (count == 0)
        keyboardFd_ = -1;
      else if (ch == '\n') {
        auto command = overflow_ ? std::string{} : pending_;
        pending_.clear();
        overflow_ = false;
        return command;
      } else if (ch != '\r') {
        if (pending_.size() < 64)
          pending_ += ch;
        else
          overflow_ = true;
      }
    }
    if (!buttons_ && keyboardFd_ < 0)
      return "q";
    if (timeoutMs >= 0 && ButtonInput::Clock::now() - start >=
                              std::chrono::milliseconds(timeoutMs))
      return std::nullopt;
  }
}
} // namespace hardware
