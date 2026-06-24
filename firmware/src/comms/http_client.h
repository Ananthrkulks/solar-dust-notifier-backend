#pragma once
#include <Arduino.h>
#include "../../include/types.h"

// Post one complete sensor reading to the backend.
// WiFi must be connected before calling.
// Returns HTTP response code. 201 = success.
// Returns -1 if connection failed.
TxResult postReading(const SensorSnapshot& snap,
                     bool alertFired);