#include <array>
#include <chrono>
#include <stdexcept>
#include <gtest/gtest.h>
#include <unistd.h>
#include "button_input.h"
#include "command_input.h"

namespace hardware::test {
namespace {
using namespace std::chrono_literals;
class ButtonTest : public testing::Test {
protected:
  ButtonPins pins{5, 6, 26, 16};
  std::array<bool, 28> levels;
  ButtonInput::Clock::time_point start{};
  void SetUp() override { levels.fill(true); }
  ButtonInput input(std::array<std::string, 4> commands = {"o", "b", "n", "l"}) {
    return ButtonInput(pins, [&](int pin) { return levels.at(pin); }, commands, start);
  }
};

TEST_F(ButtonTest, AllFourPinsUseTheirConfiguredAction) {
  const std::array<std::string, 4> commands{"l", "n", "b", "o"};
  for (std::size_t i = 0; i < pins.size(); ++i) {
    levels.fill(true);
    auto buttons = input(commands);
    levels[pins[i]] = false;
    EXPECT_FALSE(buttons.poll(start));
    EXPECT_FALSE(buttons.poll(start + 29ms));
    EXPECT_EQ(buttons.poll(start + 30ms), commands[i]);
    EXPECT_FALSE(buttons.poll(start + 1s));
  }
}
TEST_F(ButtonTest, BounceOnBothEdgesCannotRepeatAPress) {
  auto buttons = input();
  levels[5] = false; buttons.poll(start);
  levels[5] = true; buttons.poll(start + 10ms);
  levels[5] = false; buttons.poll(start + 20ms);
  EXPECT_FALSE(buttons.poll(start + 49ms));
  EXPECT_EQ(buttons.poll(start + 50ms), "o");
  levels[5] = true; buttons.poll(start + 60ms);
  levels[5] = false; buttons.poll(start + 70ms);
  EXPECT_FALSE(buttons.poll(start + 120ms));
  levels[5] = true; buttons.poll(start + 130ms);
  EXPECT_FALSE(buttons.poll(start + 160ms));
  levels[5] = false; buttons.poll(start + 170ms);
  EXPECT_EQ(buttons.poll(start + 200ms), "o");
}
TEST_F(ButtonTest, HeldAtStartupMustBeReleasedBeforeItCanAct) {
  levels[16] = false;
  auto buttons = input();
  EXPECT_FALSE(buttons.poll(start + 1s));
  levels[16] = true; buttons.poll(start + 2s);
  buttons.poll(start + 2030ms);
  levels[16] = false; buttons.poll(start + 3s);
  EXPECT_EQ(buttons.poll(start + 3030ms), "l");
}
TEST_F(ButtonTest, SimultaneousPressesConsumeTheLowerPriorityPress) {
  auto buttons = input();
  levels[5] = levels[6] = false;
  buttons.poll(start);
  EXPECT_EQ(buttons.poll(start + 30ms), "o");
  EXPECT_FALSE(buttons.poll(start + 60ms));
}
TEST_F(ButtonTest, ReadFailurePropagates) {
  bool fail = false;
  ButtonInput failing(pins, [&](int pin) {
    if (fail) throw std::runtime_error("read failed");
    return levels[pin];
  });
  fail = true;
  EXPECT_THROW(failing.poll(), std::runtime_error);
}
TEST(ButtonConfiguration, RejectsDuplicatesPowerAndDisplayPins) {
  EXPECT_THROW(validateButtonPins({5, 5, 26, 16}), std::invalid_argument);
  for (int reserved : {0, 1, 2, 3, 7, 8, 9, 10, 11, 14, 15, 18, 25, 27, 29, -1})
    EXPECT_THROW(validateButtonPins({5, 6, 26, reserved}), std::invalid_argument);
  EXPECT_NO_THROW(validateButtonPins({5, 6, 26, 16}));
}
class CommandInputTest : public ButtonTest {
protected:
  int descriptors[2]{};
  void SetUp() override { ButtonTest::SetUp(); ASSERT_EQ(pipe(descriptors), 0); }
  void TearDown() override {
    close(descriptors[0]);
    if (descriptors[1] >= 0) close(descriptors[1]);
  }
  void send(const std::string &value) {
    ASSERT_EQ(write(descriptors[1], value.data(), value.size()), value.size());
  }
};
TEST_F(CommandInputTest, KeyboardRetainsPartialLinesAndRequiresEnter) {
  CommandInput commands(nullptr, descriptors[0]);
  send("o"); EXPECT_FALSE(commands.read(0));
  send("\r\n"); EXPECT_EQ(commands.read(50), "o");
  send("n\nb\n");
  EXPECT_EQ(commands.read(50), "n");
  EXPECT_EQ(commands.read(50), "b");
}
TEST_F(CommandInputTest, KeyboardOnlyEofQuits) {
  CommandInput commands(nullptr, descriptors[0]);
  close(descriptors[1]); descriptors[1] = -1;
  EXPECT_EQ(commands.read(50), "q");
}
TEST_F(CommandInputTest, ButtonsKeepWorkingAfterStdinEofAndHonorTimeout) {
  auto buttons = input();
  CommandInput commands(&buttons, descriptors[0]);
  close(descriptors[1]); descriptors[1] = -1;
  EXPECT_FALSE(commands.read(15));
  levels[5] = false;
  EXPECT_EQ(commands.read(100), "o");
  EXPECT_FALSE(commands.read(0));
}
TEST_F(CommandInputTest, PressDoesNotNeedKeyboardNewline) {
  auto buttons = input();
  CommandInput commands(&buttons, descriptors[0]);
  levels[26] = false;
  EXPECT_EQ(commands.read(-1), "n");
}
TEST_F(CommandInputTest, OversizedKeyboardCommandIsDiscarded) {
  CommandInput commands(nullptr, descriptors[0]);
  send(std::string(80, 'o') + "\nl\n");
  EXPECT_EQ(commands.read(100), "");
  EXPECT_EQ(commands.read(100), "l");
}
} // namespace
} // namespace hardware::test
