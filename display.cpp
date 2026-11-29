/**
 * @file display.cpp
 * @brief OLED layout, splash screen and incremental text updates.
 */

#include "display.h"
#include "logo_bitmaps.h"
#include <U8x8lib.h>
#include <string.h>

const uint8_t OctaveLen = 8;  ///< Maximum characters on the octave line.
const uint8_t NoteLen = 16;   ///< Maximum characters on the notes line.
const uint8_t LineLen[2] = {OctaveLen, NoteLen}; ///< Character capacity per line.

const uint8_t RowOctave = 2; ///< First tile row of the octave line (rows 2-3).
const uint8_t RowNote = 5;   ///< First tile row of the notes line (rows 5-6).

static const unsigned long SplashMs = 2500; ///< Splash duration in milliseconds.

static U8X8_SSD1306_128X64_NONAME_HW_I2C oled{U8X8_PIN_NONE}; ///< OLED driver using hardware I2C without a reset pin.

static char wanted[2][NoteLen + 1] = {}; ///< Pending text: [0] octave, [1] notes.
static char shown[2][NoteLen + 1] = {};  ///< Text tracked as already displayed.


/**
 * @brief Draws a bitmap stored in SSD1306 page order.
 * @param x Left tile column (0-15).
 * @param y Top tile row (0-7).
 * @param wTiles Bitmap width in 8-pixel tiles (1-16).
 * @param hTiles Bitmap height in 8-pixel tiles (1-8).
 * @param bitmap Bitmap bytes, with each byte storing 8 vertical pixels.
 * @note The bitmap must fit within the display at the given position.
 */
static void drawBitmap(uint8_t x, uint8_t y, uint8_t wTiles,
                       uint8_t hTiles, const uint8_t *bitmap) {

  static uint8_t page[128]; // Writable buffer for one 8-pixel-high bitmap page.
  const uint16_t pageBytes = uint16_t(wTiles) * 8; // Bytes per bitmap page.

  for (uint8_t row = 0; row < hTiles; ++row) { // Current bitmap page.
    // Copy each page because drawTile() requires a writable buffer.
    memcpy(page, bitmap + row * pageBytes, pageBytes);
    oled.drawTile(x, y + row, wTiles, page);
  }
}


/**
 * @brief Copies text into a pending line and pads it with spaces.
 * @param line Text line: 0 for octave, 1 for notes.
 * @param text Text to copy, truncated to the line capacity.
 */
static void setLine(uint8_t line, const char *text) {
  const uint8_t len = LineLen[line]; // Character capacity of the selected line.

  // Spaces erase characters left from longer text.
  memset(wanted[line], ' ', len);
  wanted[line][len] = '\0';

  for (uint8_t i = 0; i < len && text[i] != '\0'; ++i) { // Character index.
    wanted[line][i] = text[i];
  }
}


// Public functions: documented in display.h.

void displayInit() {

  oled.setBusClock(400000);
  oled.begin();
  oled.setFont(u8x8_font_chroma48medium8_r);

  // The splash fills the entire 16x8-tile display.
  drawBitmap(0, 0, 16, 8, SplashBitmap);
  delay(SplashMs);

  // Replace the splash with the header in tile rows 0-1.
  oled.clearDisplay();
  drawBitmap(0, 0, 16, 2, HeaderBitmap);

  for (uint8_t line = 0; line < 2; ++line) { // Text line index.
    setLine(line, "");

    // Both text areas are blank after clearing the display.
    memcpy(shown[line], wanted[line], sizeof(shown[line]));
  }
}


void displayError(const char *msg) {

  oled.drawString(0, 7, msg);
}


void displaySetOctave(int octave) {
  char text[OctaveLen + 1]; // Octave label and null terminator.

  snprintf(text, sizeof(text), "OCTAVA %d", octave);
  setLine(0, text);
}


void displaySetNotes(const char *text) {
  setLine(1, text);
}



// The octave line is checked first, so an octave change shows before the notes.
void displayUpdate() {
  for (uint8_t line = 0; line < 2; ++line) { // Text line index.
    for (uint8_t c = 0; c < LineLen[line]; ++c) { // Character index.
      if (shown[line][c] == wanted[line][c]) {
        continue;
      }

      if (line == 0) {
        // Octave characters occupy two tile columns.
        oled.draw2x2Glyph(2 * c, RowOctave, wanted[line][c]);
      } else {
        // Note characters occupy one tile column and two tile rows.
        oled.draw1x2Glyph(c, RowNote, wanted[line][c]);
      }

      shown[line][c] = wanted[line][c];

      // Keep each display write short.
      return;
    }
  }
}