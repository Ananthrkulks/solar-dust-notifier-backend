#pragma once
#include <Arduino.h>
#include "../../include/types.h"

InitResult initWiFi();
bool       connectWiFi();
void       disconnectWiFi();
bool       isWiFiConnected();
int8_t     getWiFiRSSI();
String     getLocalIP();