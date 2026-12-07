#include <string>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "display/display.h"
#include "mocks/mock_waveshare.h"

namespace display::test {
namespace {
using namespace testing;
class DisplayTest : public Test {
protected:
  StrictMock<MockWaveshare> mock;
  void SetUp() override { waveshare = &mock; }
  void TearDown() override { waveshare = nullptr; }
  void expectInitialization() {
    InSequence sequence;
    EXPECT_CALL(mock, moduleInit()).WillOnce(Return(0));
    EXPECT_CALL(mock, lcdInit());
    EXPECT_CALL(mock, lcdClear(WHITE));
    EXPECT_CALL(mock, backlight(_));
    EXPECT_CALL(mock, newImage(NotNull(), 240, 320, ROTATE_270, WHITE, 16));
    EXPECT_CALL(mock, rotate(ROTATE_270));
    EXPECT_CALL(mock, selectImage(NotNull()));
    EXPECT_CALL(mock, clear(WHITE));
    EXPECT_CALL(mock, display(NotNull()));
    EXPECT_CALL(mock, moduleExit()).Times(AnyNumber());
  }
  void expectLayout() {
    EXPECT_CALL(mock, selectImage(NotNull()));
    EXPECT_CALL(mock, clear(_));
    EXPECT_CALL(mock, drawRectangle(_, _, _, _, _, _, _)).Times(AtLeast(7))
        .WillRepeatedly([](UWORD x, UWORD y, UWORD right, UWORD bottom,
                           UWORD, DOT_PIXEL, DRAW_FILL) {
          EXPECT_LE(x, right); EXPECT_LE(y, bottom);
          EXPECT_LT(right, 320); EXPECT_LT(bottom, 240);
        });
    EXPECT_CALL(mock, drawText(_, _, _, _, _, _)).Times(AtLeast(8))
        .WillRepeatedly([](UWORD x, UWORD y, const char *text, sFONT *font, UWORD, UWORD) {
          EXPECT_LE(x + std::string(text).size() * font->Width, 320);
          EXPECT_LE(y + font->Height, 240);
          for (unsigned char ch : std::string(text)) { EXPECT_GE(ch, 32); EXPECT_LE(ch, 126); }
        });
    EXPECT_CALL(mock, display(NotNull()));
  }
};
TEST_F(DisplayTest, DisabledDisplayNeverTouchesHardware) {
  Display screen("test", false);
  EXPECT_EQ(screen.gpio_handle(), -1);
  screen.show_status("Ready"); screen.show_tts_status();
  screen.show_ocr_status(); screen.show_preview_feed();
}
TEST_F(DisplayTest, FailedInitializationSkipsRenderingAndShutdown) {
  EXPECT_CALL(mock, moduleInit()).WillOnce(Return(1));
  Display screen("test", true);
  screen.show_status("Ready"); screen.show_preview_feed();
}
TEST_F(DisplayTest, SuccessfulInitializationFlushesAndShutsDownOnce) {
  expectInitialization(); Display screen("test", true);
  EXPECT_CALL(mock, moduleExit()).Times(1);
}
TEST_F(DisplayTest, StatusUsesWrappedCardAndLandscapeBounds) {
  expectInitialization(); Display screen("test", true);
  expectLayout();
  EXPECT_CALL(mock, drawText(_, _, StrEq("READING TEXT"), &Font12, _, _));
  EXPECT_CALL(mock, drawText(_, _, StrEq("Recognizing..."), &Font20, _, _));
  screen.show_status("Recognizing...");
}
TEST_F(DisplayTest, LongAndUnsupportedTextIsBoundedAndEllipsized) {
  expectInitialization(); Display screen("test", true);
  expectLayout();
  EXPECT_CALL(mock, drawText(_, _, EndsWith("..."), &Font20, _, _));
  screen.show_status("\n" + std::string(400, 'A') + " é\t");
}
TEST_F(DisplayTest, UnsupportedGlyphsAreNotPassedToVendorFontLookup) {
  expectInitialization(); Display screen("test", true);
  expectLayout();
  EXPECT_CALL(mock, drawText(_, _, StrEq("??"), &Font20, _, _));
  screen.show_status("é\t");
}
TEST_F(DisplayTest, SpeechAndOcrCardsFit) {
  expectInitialization(); Display screen("test", true);
  expectLayout(); EXPECT_EQ(screen.show_tts_status(), "TTS status displayed");
  Mock::VerifyAndClearExpectations(&mock);
  expectLayout(); EXPECT_EQ(screen.show_ocr_status(), "OCR status displayed");
  EXPECT_CALL(mock, moduleExit());
}
TEST_F(DisplayTest, PreviewReportsUnavailableWithoutClaimingAFeed) {
  expectInitialization(); Display screen("test", true);
  expectLayout();
  EXPECT_CALL(mock, drawText(_, _, StrEq("CAMERA PREVIEW"), &Font12, _, _));
  EXPECT_EQ(screen.show_preview_feed(), "Live preview unavailable");
}
TEST_F(DisplayTest, PlaybackShowsConfiguredContextualControls) {
  expectInitialization(); Display screen("test", true);
  screen.set_button_actions({"l", "n", "b", "o"});
  expectLayout();
  EXPECT_CALL(mock, drawText(_, _, StrEq("Top Restart"), &Font12, _, _));
  EXPECT_CALL(mock, drawText(_, _, StrEq("Bottom Stop"), &Font12, _, _));
  screen.show_status("Speaking 2/5");
}
TEST_F(DisplayTest, MalformedAndOversizedRatiosNeverOverflowTheScreen) {
  expectInitialization(); Display screen("test", true);
  for (const auto *status : {"TTS 1/0", "Speaking 10/2", "TTS -1/5", "TTS 999999999999999999999/5"}) {
    expectLayout(); screen.show_status(status);
    Mock::VerifyAndClearExpectations(&mock);
  }
  EXPECT_CALL(mock, moduleExit());
}
} // namespace
} // namespace display::test
