#include "engine.h"
#include "../../include/config.h"
#include "../../include/logger.h"

RTC_DATA_ATTR uint32_t g_lastAlertRtc = 0;
RTC_DATA_ATTR uint32_t g_totalAlerts  = 0;

InitResult initAlertEngine() {
    LOG_INFO("ENGINE", "Thresholds: warn=%.1f%% alert=%.1f%%",
             THRESHOLD_WARN_PCT, THRESHOLD_ALERT_PCT);
    LOG_INFO("ENGINE", "Cooldown: %lu h | Total alerts: %lu",
             ALERT_COOLDOWN_SEC / 3600, g_totalAlerts);
    return InitResult::OK;
}

AlertDecision evaluateAlert(const SensorSnapshot& snap) {
    AlertDecision d = {};

    if (!snap.ldr.isDaylight)    { d.blockedByNight   = true; return d; }
    if (!snap.ldr.baselineValid) { d.baselineNotReady = true; return d; }
    if (snap.rain.isRaining)     { d.blockedByRain    = true; return d; }

    if (snap.ldr.soilingCorrectedPct < THRESHOLD_ALERT_PCT) {
        d.belowThreshold = true;
        return d;
    }

    uint32_t elapsed = snap.rtcElapsedSec - g_lastAlertRtc;
    if (elapsed < ALERT_COOLDOWN_SEC) {
        d.blockedByCooldown  = true;
        d.cooldownRemainingS = ALERT_COOLDOWN_SEC - elapsed;
        return d;
    }

    d.shouldFire = true;
    LOG_INFO("ENGINE", "ALERT APPROVED — soiling=%.1f%%",
             snap.ldr.soilingCorrectedPct);
    return d;
}

void markAlertDelivered(uint32_t rtcSec) {
    g_lastAlertRtc = rtcSec;
    g_totalAlerts++;
    LOG_INFO("ENGINE", "Alert delivered. Total=%lu", g_totalAlerts);
}

uint32_t getCooldownRemaining(uint32_t rtcSec) {
    uint32_t e = rtcSec - g_lastAlertRtc;
    return e >= ALERT_COOLDOWN_SEC ? 0 : ALERT_COOLDOWN_SEC - e;
}

uint32_t getTotalAlertCount() { return g_totalAlerts; }