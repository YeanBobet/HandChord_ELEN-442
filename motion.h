/**
 * @file motion.h
 * @brief MPU-6050 accelerometer (GY-521): tilt of the instrument.
 */

#pragma once
#include <Arduino.h>


/**
 * @brief Starts the MPU-6050 with Adafruit_MPU6050: ±2 g, 10 Hz low-pass filter.
 *
 * Takes ≈ 300 ms (the library resets the chip with delays), so call it
 * before startMozzi(). Leaves the I2C bus at 400 kHz.
 * @return false if the chip does not respond or its WHO_AM_I is not 0x68.
 */
bool motionInit();


/**
 * @brief Reads the accelerometer and returns the tilt from horizontal.
 *
 * Uses gravity only: tilt = atan2(sqrt(ax² + ay²), az), which gives 0° with
 * the module flat (Z up), 90° on its side and 180° upside down. The direction
 * of the tilt does not matter.
 * @return Tilt in degrees. Keeps the last value if the reading is not ≈ 1 g.
 */
float motionReadTilt();
