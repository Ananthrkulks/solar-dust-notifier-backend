#pragma once
#include <Arduino.h>
#include "../../include/types.h"

InitResult initRGB();
void ledBooting();
void ledReading();
void ledClean();
void ledWarning();
void ledAlert();
void ledSending();
void ledRain();
void ledError();
void ledOff();