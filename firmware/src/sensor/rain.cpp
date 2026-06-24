#include "rain.h"
#include "ads1115.h"
#include "../../include/pins.h"
#include "../../include/config.h"
#include "../../include/logger.h"

InitResult initRain() {
    LOG_INFO("RAIN", "Water level sensor on ADS1115 A%d",
             ADS_CH_RAIN);
    LOG_INFO("RAIN", "Wiring: (+)=3V3  (-)=GND  (S)=A2");
    LOG_INFO("RAIN", "Logic : DRY=low ADC  WET=high ADC");
    LOG_INFO("RAIN", "Threshold: wet when ADC > %d",
             RAIN_RAW_WET);
    return InitResult::OK;
}

RainData readRain() {
    RainData d     = {};
    ADCReading r   = readChannel(ADS_CH_RAIN);

    // Clamp — single-ended should never be negative
    int16_t raw    = (r.raw < 0) ? 0 : r.raw;
    d.rawADC       = raw;
    d.volts        = raw * 0.000125f;

    // Water level sensor — OPPOSITE to rain module
    // Dry: no conduction → low ADC
    // Wet: water bridges traces → high ADC
    d.isRaining    = (raw > RAIN_RAW_WET);

    // Moisture as % of expected wet maximum (~18000)
    int pct        = (int)((float)raw / 18000.0f * 100.0f);
    d.moisturePct  = (uint8_t)constrain(pct, 0, 100);

    return d;
}