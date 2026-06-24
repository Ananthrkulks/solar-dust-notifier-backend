#pragma once
#include <Arduino.h>
#include "../../include/types.h"

// Initialise ADS1115 over I2C at ADDR_ADS1115 (0x48).
// Must be called after Wire.begin().
// Returns FAILED if device does not acknowledge at address.
InitResult initADS1115();

// Read one channel using 32-sample trim mean to eliminate noise.
// channel: 0–3 (A0–A3)
// Returns ADCReading with raw count and voltage.
// With GAIN_ONE (±4.096V): 1 LSB = 0.125 mV
ADCReading readChannel(uint8_t channel);

// Returns true if ADS1115 successfully initialised.
bool isADSReady();

// Run a diagnostic: read all 4 channels and log to Serial.
// Call this during hardware verification steps.
void adsDiagnostic();