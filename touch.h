/**
 * @file touch.h
 * @brief MPR121 keyboard layout and touch interface.
 */

#pragma once
#include <Arduino.h>

const uint8_t NumKeys = 8;        ///< Note keys on E0-E7.
const uint8_t E_OctDown = 8;      ///< Octave down electrode.
const uint8_t E_OctUp = 9;        ///< Octave up electrode.
const uint8_t NumElectrodes = 10; ///< Active electrodes on E0-E9.

/**
 * @brief Initializes the MPR121 and sets I2C to 400 kHz.
 *
 * Touch / release thresholds 12 / 6, automatic configuration off, global
 * charge settings for every electrode, and scanning of E0-E9 only.
 * @return True on success, false if initialization fails.
 */
bool touchInit();

/**
 * @brief Reads the active electrodes.
 *
 * A failed I2C read returns all bits set, including the disabled electrodes
 * E10-E11, so any reading with those bits set is rejected.
 * @return Touch bitmask: bit e is 1 when electrode e is touched.
 *         Returns the last valid status if unused electrode bits are set.
 */
uint16_t touchRead();
