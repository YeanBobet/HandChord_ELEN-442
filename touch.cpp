/**
 * @file touch.cpp
 * @brief MPR121 setup and touch reading using the Adafruit library.
 */

#include "touch.h"
#include <Wire.h>
#include <Adafruit_MPR121.h>

const uint8_t Addr_MPR121 = 0x5A; ///< MPR121 I2C address.
const uint8_t Touch_TH = 12;      ///< Touch detection threshold.
const uint8_t Release_TH = 6;     ///< Touch release threshold.

const uint8_t RegECR = 0x5E;         ///< Electrode configuration register.
const uint8_t RegChargeFirst = 0x5F; ///< First electrode charge current register.
const uint8_t RegChargeLast = 0x72;  ///< Last electrode charge time register.
const uint8_t RegAutoConfig0 = 0x7B; ///< Automatic configuration control register.

const uint16_t UsedMask = (1 << NumElectrodes) - 1; ///< Mask for active electrodes E0-E9.
const uint16_t UnusedMask = 0x0FFF & ~UsedMask;     ///< Mask for disabled electrodes E10-E11.

static Adafruit_MPR121 mpr;  ///< MPR121 driver instance.
static uint16_t status = 0;  ///< Last valid touch bitmask.


// Public functions: documented in touch.h.

bool touchInit() {

  if (!mpr.begin(Addr_MPR121, &Wire, Touch_TH, Release_TH, false)) {
    return false;
  }

  // Stop electrode scanning before changing the configuration.
  mpr.writeRegister(RegECR, 0x00);

  // Disable automatic configuration and reconfiguration (ACE and ARE).
  mpr.writeRegister(RegAutoConfig0, 0x00);

  // Use the global charge settings from CONFIG1 and CONFIG2.
  for (uint8_t r = RegChargeFirst; r <= RegChargeLast; r++) { // Charge register address.
    mpr.writeRegister(r, 0x00);
  }

  // Start scanning electrodes E0-E9.
  mpr.writeRegister(RegECR, 0x80 | NumElectrodes);

  // Set the clock after begin(), which may reset the I2C speed.
  Wire.setClock(400000);

  return true;
}

uint16_t touchRead() {
  
  uint16_t t = mpr.touched(); // Raw electrode touch bitmask.

  // Disabled electrodes should stay clear; keep the previous status otherwise.
  if (t & UnusedMask) {
    return status;
  }

  status = t & UsedMask;
  return status;
}