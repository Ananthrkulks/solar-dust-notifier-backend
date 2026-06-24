#include "http_client.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "../../include/config.h"
#include "../../include/logger.h"

TxResult postReading(const SensorSnapshot& snap,
                     bool alertFired) {
    TxResult r = {};

    // Build JSON payload
    // StaticJsonDocument size: count all fields × ~20 bytes each
    StaticJsonDocument<512> doc;

    doc["deviceId"]  = DEVICE_ID;
    doc["location"]  = DEVICE_LOCATION;
    doc["bootIndex"] = snap.bootIndex;
    doc["timestamp"] = snap.rtcElapsedSec;

    JsonObject ldr = doc.createNestedObject("ldr");
    ldr["ambientRaw"]          = snap.ldr.ambientRaw;
    ldr["referenceRaw"]        = snap.ldr.referenceRaw;
    ldr["rawRatio"]            = serialized(
                                   String(snap.ldr.rawRatio, 4));
    ldr["avgRatio"]            = serialized(
                                   String(snap.ldr.avgRatio, 4));
    ldr["baseline"]            = serialized(
                                   String(snap.ldr.baseline, 4));
    ldr["soilingRawPct"]       = serialized(
                                   String(snap.ldr.soilingRawPct, 2));
    ldr["soilingCorrectedPct"] = serialized(
                                   String(snap.ldr.soilingCorrectedPct, 2));
    ldr["isDaylight"]          = snap.ldr.isDaylight;
    ldr["baselineValid"]       = snap.ldr.baselineValid;

    JsonObject rain = doc.createNestedObject("rain");
    rain["rawADC"]     = snap.rain.rawADC;
    rain["isRaining"]  = snap.rain.isRaining;
    rain["moisturePct"]= snap.rain.moisturePct;

    JsonObject alert = doc.createNestedObject("alert");
    alert["fired"] = alertFired;

    String body;
    serializeJson(doc, body);

    // HTTP POST
    String url = String(BACKEND_BASE_URL) + API_ENDPOINT_READING;

    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-API-Key",    BACKEND_API_KEY);
    http.setTimeout(8000);

    int code = http.POST(body);
    r.httpCode  = (uint16_t)(code > 0 ? code : 0);
    r.wifiPosted = (code == 200 || code == 201);

    if (r.wifiPosted) {
        LOG_INFO("HTTP", "POST OK %d — %d bytes sent",
                 code, body.length());
    } else {
        LOG_WARN("HTTP", "POST failed. Code=%d URL=%s",
                 code, url.c_str());
        LOG_WARN("HTTP", "Check BACKEND_BASE_URL in config.h");
        LOG_WARN("HTTP", "Is backend running? Is IP correct?");
    }

    http.end();
    return r;
}