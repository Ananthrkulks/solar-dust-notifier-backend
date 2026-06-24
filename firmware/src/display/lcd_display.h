#pragma once
#include <Arduino.h>
#include "../../include/types.h"

InitResult initLCD();
void updateLCD(const SensorSnapshot& snap, bool alertActive);
void lcdShowBoot(uint32_t bootCount);
void lcdShowCalibrating(uint8_t samplesCollected);
void lcdShowMessage(const String& l0, const String& l1,
                    const String& l2, const String& l3);
void lcdBacklight(bool on);
bool isLCDReady();