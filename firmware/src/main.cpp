#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "esp_task_wdt.h"
#include "display/rgb_led.h"
#include "sensor/ads1115.h"
#include "sensor/ldr.h"
#include "sensor/rain.h"
#include "comms/wifi_mgr.h"
#include "comms/http_client.h"
#include "comms/lora_comms.h"
#include "alert/engine.h"
#include "logger.h"
#include "types.h"
#include "config.h"

LiquidCrystal_I2C lcd(0x27, 20, 4);

RTC_DATA_ATTR uint32_t g_bootCount  = 0;
RTC_DATA_ATTR uint32_t g_rtcSeconds = 0;
RTC_DATA_ATTR uint32_t g_lastLoraTx = 0;
RTC_DATA_ATTR uint32_t g_totalTx    = 0;

static void lcdRow(uint8_t row, const String& text) {
    lcd.setCursor(0, row);
    String s = text;
    while ((int)s.length() < 20) s += ' ';
    lcd.print(s.substring(0, 20));
}

static float powerLossPct(float soiling) {
    return soiling * 0.5f;
}

static void initAllHardware();
static void doLoRaTx(const LDRData& ldr,
                     const RainData& rain,
                     bool& sentOut);
static TxResult doWiFiPost(const SensorSnapshot& snap,
                            bool alertFired);
static void printSerial(const LDRData& ldr,
                         const RainData& rain,
                         bool loraSent,
                         const TxResult& tx,
                         uint32_t reading,
                         uint32_t nextTxSec);
static void updateLCD(const LDRData& ldr,
                       const RainData& rain,
                       bool loraOK,
                       bool loraSent,
                       bool wifiOK);

// ═════════════════════════════════════════════════════
void setup() {
    g_bootCount++;
    g_rtcSeconds += 10;

    Serial.begin(115200);
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0) < 3000) delay(10);
    delay(600);

    esp_task_wdt_deinit();
    initAllHardware();
}

// ═════════════════════════════════════════════════════
void loop() {
    static uint32_t readingIndex = 0;
    readingIndex++;
    g_rtcSeconds += 2;

    ledReading();

    // Read all sensors
    LDRData  ldr  = readLDRs();
    RainData rain = readRain();

    // Build snapshot
    SensorSnapshot snap = {};
    snap.ldr           = ldr;
    snap.rain          = rain;
    snap.bootIndex     = g_bootCount;
    snap.rtcElapsedSec = g_rtcSeconds;
    snap.uptimeMs      = millis();

    // Alert decision
    AlertDecision decision = evaluateAlert(snap);

    // WiFi POST every reading cycle
    // Post all data regardless of alert status
    // Backend stores everything — AI needs full history
    TxResult tx = doWiFiPost(snap, decision.shouldFire);

    if (decision.shouldFire && tx.wifiPosted) {
        markAlertDelivered(g_rtcSeconds);
    }

    // LoRa every 60 seconds as backup
    bool loraSent = false;
    bool loraOK   = isLoRaReady();
    uint32_t elapsed  = g_rtcSeconds - g_lastLoraTx;
    uint32_t nextTxSec = (elapsed >= 60) ? 0 : (60 - elapsed);

    if (loraOK && elapsed >= 60) {
        doLoRaTx(ldr, rain, loraSent);
        g_lastLoraTx = g_rtcSeconds;
        nextTxSec    = 60;
    }

    // Serial output
    printSerial(ldr, rain, loraSent, tx,
                readingIndex, nextTxSec);

    // LCD update
    updateLCD(ldr, rain, loraOK, loraSent, tx.wifiPosted);

    // RGB LED
    if (!ldr.isDaylight)                                      ledOff();
    else if (!ldr.baselineValid)                              ledReading();
    else if (rain.isRaining)                                  ledRain();
    else if (ldr.soilingCorrectedPct >= THRESHOLD_ALERT_PCT)  ledAlert();
    else if (ldr.soilingCorrectedPct >= THRESHOLD_WARN_PCT)   ledWarning();
    else                                                      ledClean();

    delay(2000);
}

// ─────────────────────────────────────────────────────
static void initAllHardware() {
    initRGB(); ledBooting();

    Wire.begin(8, 9);
    delay(100);
    lcd.init();
    lcd.backlight();
    lcdRow(0, "Solar Dust Notifier ");
    lcdRow(1, "  v1.0  Starting... ");
    lcdRow(2, "                    ");
    lcdRow(3, "  Boot #" + String(g_bootCount));
    delay(800);

    LOG_DIVIDER();
    LOG_INFO("SOLAR", "Solar Dust Notifier v1.0");
    LOG_INFO("SOLAR", "Boot #%lu | Heap: %lu B",
             g_bootCount, ESP.getFreeHeap());
    LOG_DIVIDER();

    lcdRow(2, "ADS1115 check...    ");
    if (initADS1115() != InitResult::OK) {
        LOG_ERROR("SOLAR", "ADS1115 FAILED — halted");
        lcdRow(1, "  ADS1115 FAILED!   ");
        ledError();
        while (true) delay(500);
    }
    LOG_INFO("SOLAR", "ADS1115 OK");
    lcdRow(2, "ADS1115 OK          ");

    initLDRs();
    initRain();
    initAlertEngine();
    LOG_INFO("SOLAR", "Sensors ready");

    lcdRow(2, "LoRa check...       ");
    if (initLoRa() == InitResult::OK) {
        lcdRow(2, "LoRa OK  433MHz     ");
    } else {
        lcdRow(2, "LoRa FAIL           ");
    }
    delay(500);

    initWiFi();
    LOG_INFO("SOLAR", "WiFi radio ready");

    lcdRow(2, "System ready        ");
    lcdRow(3, "Place LDRs in light ");
    ledClean();

    LOG_INFO("SOLAR", "All hardware ready");
    LOG_INFO("SOLAR", "Backend URL: %s", BACKEND_BASE_URL);
    LOG_DIVIDER();
    delay(500);
}

// ─────────────────────────────────────────────────────
static TxResult doWiFiPost(const SensorSnapshot& snap,
                             bool alertFired) {
    TxResult r = {};
    if (connectWiFi()) {
        ledSending();
        r = postReading(snap, alertFired);
        disconnectWiFi();
    } else {
        LOG_WARN("SOLAR", "WiFi unavailable — data not posted");
    }
    return r;
}

// ─────────────────────────────────────────────────────
static void doLoRaTx(const LDRData& ldr,
                      const RainData& rain,
                      bool& sentOut) {
    SensorSnapshot snap = {};
    snap.ldr           = ldr;
    snap.rain          = rain;
    snap.bootIndex     = g_bootCount;
    snap.rtcElapsedSec = g_rtcSeconds;
    sentOut = loraSendSnapshot(snap, false);
    if (sentOut) g_totalTx++;
}

// ─────────────────────────────────────────────────────
static void printSerial(const LDRData& ldr,
                          const RainData& rain,
                          bool loraSent,
                          const TxResult& tx,
                          uint32_t reading,
                          uint32_t nextTxSec) {
    LOG_DIVIDER();
    Serial.printf("[SOLAR] Reading #%-4lu  Boot #%lu  RTC:%lu s\n",
                  reading, g_bootCount, g_rtcSeconds);
    Serial.println(F("[SOLAR] ──────────────────────────────────────"));

    if (!ldr.baselineValid) {
        Serial.println(F("[SOLAR] Dust      : CALIBRATING"));
        Serial.println(F("        → Keep both LDRs in same light"));
    } else {
        Serial.printf("[SOLAR] Dust      : %.1f %%\n",
                      ldr.soilingCorrectedPct);
        Serial.printf("[SOLAR] Power loss: ~%.1f %%\n",
                      powerLossPct(ldr.soilingCorrectedPct));
        Serial.printf("[SOLAR] Ratio     : %.4f  (baseline %.4f)\n",
                      ldr.avgRatio, ldr.baseline);
    }

    Serial.printf("[SOLAR] Rain      : %s  (ADC: %d)\n",
                  rain.isRaining ? "WET" : "DRY", rain.rawADC);

    Serial.print(F("[SOLAR] Status    : "));
    if (!ldr.isDaylight)         Serial.println(F("NIGHT"));
    else if (!ldr.baselineValid) Serial.println(F("CALIBRATING"));
    else if (rain.isRaining)     Serial.println(F("RAIN — alert blocked"));
    else if (ldr.soilingCorrectedPct >= THRESHOLD_ALERT_PCT)
        Serial.printf("*** ALERT %.1f%% ***\n",
                      ldr.soilingCorrectedPct);
    else if (ldr.soilingCorrectedPct >= THRESHOLD_WARN_PCT)
        Serial.printf("WARNING %.1f%%\n",
                      ldr.soilingCorrectedPct);
    else
        Serial.println(F("CLEAN — panels OK"));

    // WiFi POST result
    if (tx.wifiPosted) {
        Serial.printf("[SOLAR] Backend   : ✓ Posted (HTTP %d)\n",
                      tx.httpCode);
    } else {
        Serial.printf("[SOLAR] Backend   : ✗ Failed (HTTP %d)\n",
                      tx.httpCode);
        Serial.println(F("        → Check WiFi credentials in config.h"));
        Serial.printf( "        → Check BACKEND_BASE_URL = %s\n",
                       BACKEND_BASE_URL);
    }

    // LoRa result
    if (loraSent) {
        Serial.printf("[SOLAR] LoRa      : ✓ SENT #%lu\n", g_totalTx);
    } else {
        Serial.printf("[SOLAR] LoRa      : Ready — TX in %lu s\n",
                      nextTxSec);
    }

    LOG_DIVIDER();
}

// ─────────────────────────────────────────────────────
static void updateLCD(const LDRData& ldr,
                        const RainData& rain,
                        bool loraOK,
                        bool loraSent,
                        bool wifiOK) {
    char buf[21];

    // Line 0: Dust + status
    if (!ldr.baselineValid) {
        lcdRow(0, "Calibrating...      ");
    } else {
        const char* st =
            ldr.soilingCorrectedPct >= THRESHOLD_ALERT_PCT ? "ALERT" :
            ldr.soilingCorrectedPct >= THRESHOLD_WARN_PCT  ? "WARN " :
                                                              "CLEAN";
        snprintf(buf, sizeof(buf), "Dust:%5.1f%%  %s",
                 ldr.soilingCorrectedPct, st);
        lcdRow(0, buf);
    }

    // Line 1: Power loss
    if (!ldr.baselineValid) {
        lcdRow(1, "Power: unknown      ");
    } else {
        snprintf(buf, sizeof(buf), "Power loss: ~%.1f%%  ",
                 powerLossPct(ldr.soilingCorrectedPct));
        lcdRow(1, buf);
    }

    // Line 2: Rain
    lcdRow(2, rain.isRaining
              ? "Rain: WET           "
              : "Rain: DRY           ");

    // Line 3: Comms status
    if (!ldr.isDaylight) {
        lcdRow(3, "Night mode          ");
    } else if (!ldr.baselineValid) {
        lcdRow(3, "Place LDRs in light ");
    } else if (ldr.soilingCorrectedPct >= THRESHOLD_ALERT_PCT
               && !rain.isRaining) {
        lcdRow(3, "!! Clean panels now!");
    } else if (ldr.soilingCorrectedPct >= THRESHOLD_WARN_PCT) {
        lcdRow(3, "Schedule cleaning   ");
    } else {
        snprintf(buf, sizeof(buf), "W:%s L:%s B:#%-4lu",
                 wifiOK ? "OK " : "ERR",
                 loraOK ? "OK " : "ERR",
                 g_bootCount);
        lcdRow(3, buf);
    }
}