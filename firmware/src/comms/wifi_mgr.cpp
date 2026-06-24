#include "wifi_mgr.h"
#include <WiFi.h>
#include "../../include/config.h"
#include "../../include/logger.h"

InitResult initWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.persistent(false);
    LOG_INFO("WIFI", "Radio ready. Target SSID: %s", WIFI_SSID);
    return InitResult::OK;
}

bool connectWiFi() {
    if (WiFi.isConnected()) return true;

    LOG_INFO("WIFI", "Connecting to %s ...", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    const uint32_t deadline = millis() + WIFI_TIMEOUT_MS;
    while (!WiFi.isConnected()) {
        if (millis() > deadline) {
            LOG_WARN("WIFI", "Connection timeout after %lu ms",
                     WIFI_TIMEOUT_MS);
            WiFi.disconnect(true);
            return false;
        }
        delay(300);
        Serial.print('.');
    }
    Serial.println();
    LOG_INFO("WIFI", "Connected. IP=%s RSSI=%ddBm",
             WiFi.localIP().toString().c_str(),
             WiFi.RSSI());
    return true;
}

void disconnectWiFi() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(100);
    LOG_INFO("WIFI", "Disconnected. Radio off.");
}

bool   isWiFiConnected() { return WiFi.isConnected(); }
int8_t getWiFiRSSI()     { return (int8_t)WiFi.RSSI(); }
String getLocalIP()      { return WiFi.localIP().toString(); }