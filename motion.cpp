/**
 * @file motion.cpp
 * @brief Tilt from the MPU-6050 accelerometer, using Adafruit_MPU6050.
 */

#include "motion.h"
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <math.h>

const float RadToDeg = 57.29578f;   ///< 180 / pi as float (double math is done in software on the RA4M1)
const float MinG = 0.5f * SENSORS_GRAVITY_STANDARD;  ///< Below this the reading is not gravity alone
const float MaxG = 1.5f * SENSORS_GRAVITY_STANDARD;  ///< Above this the reading is not gravity alone

static Adafruit_MPU6050 mpu;          ///< MPU-6050 at 0x68 on Wire
static Adafruit_Sensor *accel = nullptr;  ///< Accelerometer part of the MPU (set by motionInit)
static float tilt = 0;                ///< Last valid tilt in degrees


// Public functions: documented in motion.h.

// - begin(): checks WHO_AM_I, resets the chip and wakes it up.
// - 10 Hz filter: removes hand tremor and key taps, 13.8 ms delay.
// - ±2 g: best resolution; already the library default.
// - Wire.setClock(): begin() calls Wire.begin(), which on the UNO R4 puts
//   the bus back to 100 kHz.
bool motionInit() {

  if (!mpu.begin(0x68, &Wire)) {
    return false;
  }

  mpu.setFilterBandwidth(MPU6050_BAND_10_HZ);
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  Wire.setClock(400000);

  accel = mpu.getAccelerometerSensor();

  return true;
}


// Angle between the measured gravity vector and the Z axis:
// tilt = atan2(sqrt(ax² + ay²), az).
//
// The library does not report failed reads, so a reading that is not
// close to 1 g (bad read, or the instrument being shaken) is ignored.
float motionReadTilt() {

  if (accel == nullptr) {
    return tilt;
  }

  sensors_event_t a;
  accel->getEvent(&a);

  float ax = a.acceleration.x;
  float ay = a.acceleration.y;
  float az = a.acceleration.z;

  float horizontal = sqrtf(ax * ax + ay * ay);
  float total = sqrtf(horizontal * horizontal + az * az);

  if (total < MinG || total > MaxG) {
    return tilt;
  }

  tilt = atan2f(horizontal, az) * RadToDeg;

  return tilt;
}
