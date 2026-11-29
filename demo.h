/**
 * @file demo.h
 * @brief Demo song: Pachelbel's Canon in C major on three voices,
 *        started and stopped with a push button.
 */

#pragma once
#include <Arduino.h>

const uint8_t DemoPin = 2;  ///< Push button between this pin and GND (internal pull-up).


/**
 * @brief Configures the button pin, the tempo and the envelope.
 * @param controlRate Calls per second of demoUpdate() (pass MOZZI_CONTROL_RATE).
 * @note The rate is passed in because MOZZI_CONTROL_RATE is set in the .ino;
 *       in other files Mozzi's default of 64 Hz would apply.
 */
void demoInit(uint16_t controlRate);


/**
 * @brief Reads the button and advances the song by one control tick.
 *
 * A press starts the song; another press stops it. The button is debounced:
 * it must read pressed for at least 20 ms (3 control ticks at 128 Hz).
 * Call once per updateControl().
 * @param vibrato Frequency multiplier applied to all demo notes.
 */
void demoUpdate(float vibrato);


/**
 * @brief Tells whether the demo is playing or its last notes are still fading.
 * @return true while the demo makes sound; the keyboard should be ignored.
 */
bool demoActive();


/**
 * @brief Mixes the three demo voices for the next audio sample.
 * @return Sum of the voices scaled by their gains (same scale as the keyboard voices).
 */
int32_t demoNext();
