#pragma once
#include <Arduino.h>
#include "../../include/types.h"

InitResult    initAlertEngine();
AlertDecision evaluateAlert(const SensorSnapshot& snap);
void          markAlertDelivered(uint32_t rtcSec);
uint32_t      getCooldownRemaining(uint32_t rtcSec);
uint32_t      getTotalAlertCount();