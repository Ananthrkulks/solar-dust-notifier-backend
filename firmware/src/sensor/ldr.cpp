#include "ldr.h"
#include "ads1115.h"
#include "../../include/pins.h"
#include "../../include/config.h"
#include "../../include/logger.h"

RTC_DATA_ATTR float   g_ratioHistory[ROLLING_WINDOW_SIZE];
RTC_DATA_ATTR uint8_t g_histIdx         = 0;
RTC_DATA_ATTR bool    g_baselineValid   = false;
RTC_DATA_ATTR float   g_baseline        = 1.0f;
RTC_DATA_ATTR uint8_t g_baselineSamples = 0;

static constexpr float RATIO_MIN = 0.15f;
static constexpr float RATIO_MAX = 1.35f;

InitResult initLDRs() {
    for (uint8_t i = 0; i < ROLLING_WINDOW_SIZE; i++) {
        g_ratioHistory[i] = 1.0f;
    }
    LOG_INFO("LDR", "Initialised. A0=ambient A1=ref-glass");
    LOG_INFO("LDR", "Pull-down: 100kΩ each. 32-sample trim mean.");
    LOG_INFO("LDR", "Baseline: %s",
             g_baselineValid
             ? "RESTORED from RTC"
             : "PENDING first daylight");
    return InitResult::OK;
}

void resetLDRBaseline() {
    g_baselineValid   = false;
    g_baseline        = 1.0f;
    g_baselineSamples = 0;
    g_histIdx         = 0;
    for (uint8_t i = 0; i < ROLLING_WINDOW_SIZE; i++) {
        g_ratioHistory[i] = 1.0f;
    }
    LOG_WARN("LDR", "Baseline cleared — recalibrates on next daylight");
}

bool isBaselineValid() { return g_baselineValid; }

LDRData readLDRs() {
    LDRData d = {};

    ADCReading amb = readChannel(ADS_CH_LDR_AMBIENT);
    ADCReading ref = readChannel(ADS_CH_LDR_REFERENCE);

    d.ambientRaw     = amb.raw;
    d.referenceRaw   = ref.raw;
    d.ambientVolts   = amb.volts;
    d.referenceVolts = ref.volts;
    d.isDaylight     = (amb.raw > DAYLIGHT_RAW_MIN);

    // Guard against division by zero or disconnected sensor
    if (amb.raw < 100) {
        LOG_WARN("LDR", "Ambient too low (%d) — "
                        "LDR1 disconnected or night",
                 amb.raw);
        d.rawRatio = 1.0f;
    } else {
        d.rawRatio = (float)ref.raw / (float)amb.raw;
    }
    d.rawRatio = constrain(d.rawRatio, RATIO_MIN, RATIO_MAX);

    // Baseline calibration
    if (!g_baselineValid && d.isDaylight) {
        g_baselineSamples++;
        g_baseline =
            ((g_baseline * (g_baselineSamples - 1)) + d.rawRatio)
            / (float)g_baselineSamples;

        if (g_baselineSamples >= ROLLING_WINDOW_SIZE) {
            g_baselineValid = true;
            LOG_INFO("LDR", "Baseline CALIBRATED: %.4f (%d samples)",
                     g_baseline, g_baselineSamples);
        } else {
            LOG_INFO("LDR", "Calibrating: %d/%d  avg=%.4f",
                     g_baselineSamples,
                     ROLLING_WINDOW_SIZE,
                     g_baseline);
        }
    }

    d.baseline      = g_baseline;
    d.baselineValid = g_baselineValid;

    // Rolling average
    g_ratioHistory[g_histIdx % ROLLING_WINDOW_SIZE] = d.rawRatio;
    g_histIdx++;
    float sum = 0.0f;
    for (uint8_t i = 0; i < ROLLING_WINDOW_SIZE; i++) {
        sum += g_ratioHistory[i];
    }
    d.avgRatio = sum / (float)ROLLING_WINDOW_SIZE;

    // Soiling percentage
    d.soilingRawPct = (g_baselineValid && g_baseline > 0.01f)
        ? max(0.0f, (1.0f - d.avgRatio / g_baseline) * 100.0f)
        : 0.0f;

    // Temperature compensation — 0.0 coefficient in this build
    // (no DHT22). Add DHT22 later and change TEMP_COMP_COEFF.
    d.soilingCorrectedPct = d.soilingRawPct;

    return d;
}