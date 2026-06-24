#pragma once

// ═══════════════════════════════════════════════════════
// SYSTEM CONFIGURATION — Solar Dust Notifier v1.0
// ═══════════════════════════════════════════════════════

// ── Device identity ──────────────────────────────────
#define DEVICE_ID               "solar_01"
#define DEVICE_LOCATION         "Moodbidri_Karnataka"

// ── WiFi ─────────────────────────────────────────────
#define WIFI_SSID          "ogbish"
#define WIFI_PASSWORD      "1234567899"
#define WIFI_TIMEOUT_MS         12000U

// ── Backend API ───────────────────────────────────────
#define BACKEND_BASE_URL   "http://10.222.225.120:3001"
#define API_ENDPOINT_READING    "/api/readings"
#define API_ENDPOINT_ALERT      "/api/alerts"
#define BACKEND_API_KEY         "solar_notifier_secret_key_2026"

// ── Soiling thresholds ────────────────────────────────
#define THRESHOLD_WARN_PCT      15.0f
#define THRESHOLD_ALERT_PCT     25.0f
#define THRESHOLD_CRITICAL_PCT  40.0f

// ── ADS1115 sampling ──────────────────────────────────
#define ADS_SAMPLES             32U

// ── Daylight detection ────────────────────────────────
// ADS1115 raw count below this = night, skip reading
#define DAYLIGHT_RAW_MIN        4000

// ── Rain / water level sensor ─────────────────────────
// Water level sensor: HIGH ADC = wet, LOW ADC = dry
// Set threshold ~2000 above your observed dry reading
// From your data: dry = 0-5000, wet = 10558
#define RAIN_RAW_WET            9000

// ── Temperature compensation ─────────────────────────
#define TEMP_COMP_COEFF         0.0f
#define TEMP_REF_CELSIUS        25.0f

// ── Timing ───────────────────────────────────────────
#define READING_INTERVAL_SEC    300U
#define NIGHT_INTERVAL_SEC      1800U
#define ALERT_COOLDOWN_SEC      28800U
#define ROLLING_WINDOW_SIZE     3U

// ── LoRa ─────────────────────────────────────────────
#define LORA_TX_POWER           17
#define LORA_SPREADING_FACTOR    7
#define LORA_BANDWIDTH          125000UL
#define LORA_CODING_RATE         5
#define LORA_NODE_ID             1