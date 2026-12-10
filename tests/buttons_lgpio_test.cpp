#include <cstdlib>
#include <stdexcept>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "buttons_lgpio.h"
#include <lgpio.h>

namespace {
using namespace testing;
class MockGpio {
public:
  MOCK_METHOD(int, open, (int));
  MOCK_METHOD(int, close, (int));
  MOCK_METHOD(int, claim, (int, int, int));
  MOCK_METHOD(int, free, (int, int));
  MOCK_METHOD(int, read, (int, int));
};
MockGpio *gpio = nullptr;
class GpioTest : public Test {
protected:
  StrictMock<MockGpio> mock;
  const hardware::ButtonPins pins{5, 6, 26, 16};
  void SetUp() override {
    gpio = &mock;
    // Keep the mock wiring independent of the physical case's default pins.
    setenv("JJAM_BUTTON_PINS", "5,6,26,16", 1);
    unsetenv("JJAM_BUTTON_ACTIONS"); unsetenv("JJAM_GPIOCHIP");
  }
  void TearDown() override {
    gpio = nullptr;
    unsetenv("JJAM_BUTTON_PINS"); unsetenv("JJAM_BUTTON_ACTIONS"); unsetenv("JJAM_GPIOCHIP");
  }
};
TEST_F(GpioTest, BorrowedLcdKeypadInputsAreFreedThenReclaimedWithPullups) {
  {
    InSequence sequence;
    for (int pin : pins) {
      EXPECT_CALL(mock, free(42, pin)).WillOnce(Return(0));
      EXPECT_CALL(mock, claim(42, LG_SET_PULL_UP, pin)).WillOnce(Return(0));
    }
    for (int pin : pins) EXPECT_CALL(mock, free(42, pin)).WillOnce(Return(0));
  }
  hardware::GpioButtons buttons(42);
  EXPECT_EQ(buttons.pins(), pins);
  EXPECT_CALL(mock, read(42, 5)).WillOnce(Return(0)).WillOnce(Return(1));
  EXPECT_FALSE(buttons.readHigh(5)); EXPECT_TRUE(buttons.readHigh(5));
  // No open/close calls: the display owns the borrowed chip handle.
}
TEST_F(GpioTest, PrivateHandleIsClosedAndSelectedPinsAreNotFreedBeforeClaiming) {
  setenv("JJAM_BUTTON_PINS", "17,22,23,24", 1);
  setenv("JJAM_BUTTON_ACTIONS", "l,n,b,o", 1);
  setenv("JJAM_GPIOCHIP", "3", 1);
  InSequence sequence;
  EXPECT_CALL(mock, open(3)).WillOnce(Return(7));
  for (int pin : {17,22,23,24}) EXPECT_CALL(mock, claim(7, LG_SET_PULL_UP, pin)).WillOnce(Return(0));
  for (int pin : {17,22,23,24}) EXPECT_CALL(mock, free(7, pin)).WillOnce(Return(0));
  EXPECT_CALL(mock, close(7)).WillOnce(Return(0));
  hardware::GpioButtons buttons;
  EXPECT_EQ(buttons.commands(), (std::array<std::string,4>{"l","n","b","o"}));
}
TEST_F(GpioTest, FailedPrivateClaimReleasesOnlyTheSuccessfullyClaimedPins) {
  InSequence sequence;
  EXPECT_CALL(mock, open(0)).WillOnce(Return(7));
  EXPECT_CALL(mock, claim(7, LG_SET_PULL_UP, 5)).WillOnce(Return(0));
  EXPECT_CALL(mock, claim(7, LG_SET_PULL_UP, 6)).WillOnce(Return(-1));
  EXPECT_CALL(mock, free(7, 5)).WillOnce(Return(0));
  EXPECT_CALL(mock, close(7)).WillOnce(Return(0));
  EXPECT_THROW(hardware::GpioButtons{}, std::runtime_error);
}
TEST_F(GpioTest, FailedBorrowedReclaimNeverClosesTheLcdHandle) {
  InSequence sequence;
  EXPECT_CALL(mock, free(42, 5)).WillOnce(Return(0));
  EXPECT_CALL(mock, claim(42, LG_SET_PULL_UP, 5)).WillOnce(Return(0));
  EXPECT_CALL(mock, free(42, 6)).WillOnce(Return(0));
  EXPECT_CALL(mock, claim(42, LG_SET_PULL_UP, 6)).WillOnce(Return(-1));
  EXPECT_CALL(mock, free(42, 5)).WillOnce(Return(0));
  EXPECT_THROW(hardware::GpioButtons{42}, std::runtime_error);
}
TEST_F(GpioTest, ReservedPinsAndMalformedConfigurationFailBeforeTouchingGpio) {
  for (const auto *value : {"5,6,26,18", "5,6,26,25", "5,5,26,16", "", "5,6,26", "5,6,26,16,", "5,6,26,16,17", "five,6,26,16"}) {
    setenv("JJAM_BUTTON_PINS", value, 1);
    EXPECT_THROW(hardware::GpioButtons{42}, std::invalid_argument);
  }
  unsetenv("JJAM_BUTTON_PINS");
  for (const auto *value : {"", "o,b,n", "o,b,n,l,", "o,b,n,x", "o,b,n,loop"}) {
    setenv("JJAM_BUTTON_ACTIONS", value, 1);
    EXPECT_THROW(hardware::GpioButtons{42}, std::invalid_argument);
  }
}
TEST_F(GpioTest, OpenAndReadErrorsAreReported) {
  EXPECT_CALL(mock, open(0)).WillOnce(Return(-1));
  EXPECT_THROW(hardware::GpioButtons{}, std::runtime_error);
  for (int pin : pins) {
    EXPECT_CALL(mock, free(42, pin)).Times(2).WillRepeatedly(Return(0));
    EXPECT_CALL(mock, claim(42, LG_SET_PULL_UP, pin)).WillOnce(Return(0));
  }
  hardware::GpioButtons buttons(42);
  EXPECT_CALL(mock, read(42, 5)).WillOnce(Return(-1));
  EXPECT_THROW(buttons.readHigh(5), std::runtime_error);
}
} // namespace
extern "C" {
int lgGpiochipOpen(int chip) { return gpio->open(chip); }
int lgGpiochipClose(int handle) { return gpio->close(handle); }
int lgGpioClaimInput(int handle, int flags, int pin) { return gpio->claim(handle, flags, pin); }
int lgGpioFree(int handle, int pin) { return gpio->free(handle, pin); }
int lgGpioRead(int handle, int pin) { return gpio->read(handle, pin); }
}
