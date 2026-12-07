#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "display/display.h"
extern "C" {
#include "DEV_Config.h"
#include "GUI_Paint.h"
#include "LCD_2inch.h"
}

namespace {
std::vector<UWORD> pixels;
UWORD pixel(int x, int y) {
  const auto raw = pixels.at(y + (319 - x) * 240);
  return UWORD((raw << 8) | (raw >> 8));
}
TEST(DisplayRendering, RealPainterUsesReadableGlyphColorsAndLandscapeCoordinates) {
  display::Display screen("render", true);
  screen.show_status("Speaking 2/5");
  ASSERT_EQ(pixels.size(), 240 * 320);
  EXPECT_EQ(Paint.Width, 320);
  EXPECT_EQ(Paint.Height, 240);
  EXPECT_EQ(pixel(310, 50), 0xEF7D); // Background also uses correct byte order.
  EXPECT_EQ(pixel(20, 80), WHITE); // Status card.
  EXPECT_EQ(pixel(8, 20), 0x1084); // Header outside the glyph stroke.
  EXPECT_EQ(pixel(14, 90), 0x0473); // Accent rail.
  EXPECT_EQ(pixel(30, 173), 0x0473); // Filled portion of 2/5 progress.
  EXPECT_EQ(pixel(300, 173), 0xD69A); // Remaining progress.
  // Real Font20 glyphs must contain dark strokes on the white status card.
  int dark = 0, light = 0;
  for (int y = 85; y < 105; ++y)
    for (int x = 24; x < 24 + 12 * Font20.Width; ++x) {
      dark += pixel(x,y) == 0x1084;
      light += pixel(x,y) == WHITE;
    }
  EXPECT_GT(dark, 0); EXPECT_GT(light, dark);
  // Optional local preview from the exact framebuffer (no GPIO required).
  if (const char *path = std::getenv("JJAM_RENDER_PPM")) {
    std::ofstream image(path, std::ios::binary);
    image << "P6\n320 240\n255\n";
    for (int y = 0; y < 240; ++y) for (int x = 0; x < 320; ++x) {
      const auto color = pixel(x, y);
      const char rgb[]{char(((color >> 11) & 31) * 255 / 31),
                       char(((color >> 5) & 63) * 255 / 63),
                       char((color & 31) * 255 / 31)};
      image.write(rgb, 3);
    }
    ASSERT_TRUE(image.good());
  }
}
TEST(DisplayRendering, RealPainterHandlesLongLinesNewlinesAndUnsupportedGlyphs) {
  display::Display screen("render", true);
  for (const auto &status : {std::string(500, 'W'), std::string("\n\n\n\n"),
                            std::string("Error: No camera found"), std::string("é\t☃\x01")})
    screen.show_status(status);
  EXPECT_EQ(pixels.size(), 240 * 320);
}
} // namespace
extern "C" {
UBYTE DEV_ModuleInit(void) { return 0; }
void DEV_ModuleExit(void) {}
void DEV_SetBacklight(UWORD) {}
void LCD_2IN_Init(void) {}
void LCD_2IN_Clear(UWORD) {}
void LCD_2IN_Display(UBYTE *image) {
  const auto *words = reinterpret_cast<const UWORD *>(image);
  pixels.assign(words, words + 240 * 320);
}
}
