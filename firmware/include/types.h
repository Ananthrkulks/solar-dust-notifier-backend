#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════
// SHARED DATA STRUCTURES — Solar Dust Notifier v1.0
// All structs defined here.
// Every source file imports this header.
// ═══════════════════════════════════════════════════════

enum class InitResult : uint8_t {
    OK       = 0,
    FAILED   = 1,
    DEGRADED = 2
};

// Raw reading from one ADS1115 channel
struct ADCReading {
    int16_t  raw;        // Raw signed 16-bit value (0–26214 for 0–3.3V)
    float    volts;      // Converted voltage
    bool     valid;      // False if ADS1115 read timed out
};

// Soiling analysis from both LDR channels
struct LDRData {
    int16_t  ambientRaw;             // A0 raw — open air LDR
    int16_t  referenceRaw;           // A1 raw — reference glass LDR
    float    ambientVolts;
    float    referenceVolts;
    float    rawRatio;               // referenceRaw / ambientRaw
    float    avgRatio;               // Rolling average
    float    baseline;               // Clean-panel calibrated ratio
    float    soilingRawPct;          // Loss % before compensation
    float    soilingCorrectedPct;    // Loss % after compensation
    bool     isDaylight;             // ambientRaw > DAYLIGHT_RAW_MIN
    bool     baselineValid;          // Calibration complete
};

// Rain/water sensor reading
struct RainData {
    int16_t  rawADC;
    float    volts;
    bool     isRaining;              // rawADC < RAIN_RAW_WET
    uint8_t  moisturePct;            // 0 = bone dry, 100 = fully saturated
};

// Complete sensor snapshot — one per reading cycle
struct SensorSnapshot {
    LDRData  ldr;
    RainData rain;
    uint32_t bootIndex;
    uint32_t rtcElapsedSec;
    uint32_t uptimeMs;
};

// Alert engine decision with reason tracking
struct AlertDecision {
    bool     shouldFire;
    bool     blockedByNight;
    bool     blockedByRain;
    bool     blockedByCooldown;
    bool     belowThreshold;
    bool     baselineNotReady;
    uint32_t cooldownRemainingS;
};

// Transmission result for this cycle
struct TxResult {
    bool     wifiPosted;
    bool     loraSent;
    uint16_t httpCode;
};