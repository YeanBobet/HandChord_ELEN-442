/**
 * @file display.h
 * @brief SSD1306 OLED: splash, header, octave line and notes line.
 */

#pragma once
#include <Arduino.h>


/**
 * @brief Initializes the OLED at 400 kHz and shows the splash and header.
 * @note Blocks during the splash. Call before startMozzi().
 */
void displayInit();


/**
 * @brief Writes an error message immediately on the bottom row.
 * @param msg Message to display, up to 16 characters.
 * @note Blocking operation for setup only.
 */
void displayError(const char *msg);


/**
 * @brief Prepares the octave text for displayUpdate().
 * @param octave Octave to display.
 */
void displaySetOctave(int octave);


/**
 * @brief Prepares the notes text for displayUpdate().
 * @param text Notes to display, up to 16 characters.
 */
void displaySetNotes(const char *text);


/**
 * @brief Draws at most one changed character per call.
 *
 * Octave characters use the 2x2-tile font (4 tiles, about 1.7 ms) and note
 * characters the 1x2-tile font (2 tiles, about 0.9 ms). Drawing a whole line
 * at once would block longer than Mozzi's 7.8 ms audio buffer, so changes are
 * spread over several control ticks.
 */
void displayUpdate();