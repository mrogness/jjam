/** @file display.h
 * @brief Landscape LCD screens for hardware-loop status and button guidance.
 */
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace display {
/** @brief Single-owner Waveshare 2-inch LCD with bounded, wrapped status cards.
 * @details Uses a 320 by 240 logical canvas at ROTATE_270 on the 240 by 320
 * panel. Calls must run on the hardware-loop thread: the vendor painter has
 * global state. Disabled/failed displays retain console output and skip
 * drawing.
 */
class Display {
private:
  bool display_initialized; ///< Whether vendor initialization succeeded.
  std::string display_name; ///< Diagnostic name.
  int width;                ///< Logical width after rotation.
  int height;               ///< Logical height after rotation.
  std::vector<std::uint16_t> frame_buffer; ///< Panel-sized RGB565 storage.
  std::array<std::string, 4> actions_{"o", "b", "n",
                                      "l"}; ///< Physical button mapping.

  /** @brief Initialize SPI, backlight and the rotated painter. */
  bool initialize_spi_display();
  /** @brief Release display resources after successful initialization. */
  void shutdown_spi_display();
  /** @brief Transfer the complete framebuffer to the panel. */
  void flush();
  /** @brief Render a title, wrapped card, pipeline steps and control hints.
   * @param status_text Loop status; ratios such as Speaking 2/5 show progress.
   */
  void render_status_screen(const std::string &status_text);

public:
  /** @brief Construct a display, optionally initializing its hardware.
   * @param display_name Label for diagnostics.
   * @param initialized Whether hardware initialization should be attempted.
   */
  Display(std::string display_name, bool initialized);
  /** @brief Shut down the initialized display. */
  ~Display();
  Display(const Display &) = delete;
  Display &operator=(const Display &) = delete;

  /** @brief Borrow the vendor GPIO handle for the external-button HAL.
   * @return Initialized lgpio handle, or -1 when unavailable.
   * @details The caller must not close this handle. The button HAL may reclaim
   * keypad input lines on it, but must never change the LCD/SPI output pins.
   */
  int gpio_handle() const;
  /** @brief Set footer hints in top, left, right, bottom order.
   * @param actions Command letters configured for the physical switches.
   */
  void set_button_actions(const std::array<std::string, 4> &actions);
  /** @brief Log and draw one status; unsupported glyphs are replaced safely.
   * @param text Status text, wrapped and ellipsized to fit the card.
   */
  void show_status(const std::string &text);
  /** @brief Show the speech-ready card; return a diagnostic description. */
  std::string show_tts_status();
  /** @brief Show the OCR-ready card; return a diagnostic description. */
  std::string show_ocr_status();
  /** @brief Explain that the existing camera API has no live preview feed.
   * @return An availability message. No capture or camera stream is started.
   * Later will be used for the preview / viewfinder function.
   */
  std::string show_preview_feed();
};
} // namespace display
