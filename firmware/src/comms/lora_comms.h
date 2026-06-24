#pragma once
#include <Arduino.h>
#include "../../include/types.h"

InitResult initLoRa();
bool       loraSendSnapshot(const SensorSnapshot& snap,
                             bool alertFired);
bool       isLoRaReady();
uint32_t   getLoRaTxCount();
uint32_t   getLoRaFailCount();