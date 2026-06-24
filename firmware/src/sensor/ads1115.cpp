#include "ads1115.h"
#include <Adafruit_ADS1X15.h>
#include <Wire.h>
#include "../../include/pins.h"
#include "../../include/config.h"
#include "../../include/logger.h"

static Adafruit_ADS1115 ads;
static bool g_ready = false;

// GAIN_ONE: ±4.096V range, 1 LSB = 0.125 mV
// Best gain for reading 0–3.3V signals from sensors
static constexpr adsGain_t ADS_GAIN       = GAIN_ONE;
static constexpr float     VOLTS_PER_COUNT = 0.000125f;

InitResult initADS1115() {
    Wire.begin(PIN_SDA, PIN_SCL);
    ads.setGain(ADS_GAIN);

    if (!ads.begin(ADDR_ADS1115, &Wire)) {
        LOG_ERROR("ADS1115", "No device at I2C 0x%02X",
                  ADDR_ADS1115);
        LOG_ERROR("ADS1115", "Check:");
        LOG_ERROR("ADS1115", "  VDD  -> ESP32 3V3 pin");
        LOG_ERROR("ADS1115", "  GND  -> GND rail");
        LOG_ERROR("ADS1115", "  SDA  -> GPIO%d", PIN_SDA);
        LOG_ERROR("ADS1115", "  SCL  -> GPIO%d", PIN_SCL);
        LOG_ERROR("ADS1115", "  ADDR -> GND (sets addr 0x48)");
        return InitResult::FAILED;
    }

    g_ready = true;
    LOG_INFO("ADS1115", "Initialised at 0x%02X  "
                         "Gain: ONE  1LSB=0.125mV",
             ADDR_ADS1115);
    return InitResult::OK;
}

bool isADSReady() { return g_ready; }

// 32-sample trimmed mean
// Sorts all samples, discards lowest 4 and highest 4,
// averages the central 24.
// This eliminates ADC spikes from 100kΩ source impedance.
ADCReading readChannel(uint8_t channel) {
    ADCReading r = {};
    if (!g_ready) return r;

    const uint8_t N = 32;
    int16_t raw[N];

    for (uint8_t i = 0; i < N; i++) {
        raw[i] = ads.readADC_SingleEnded(channel);
        delayMicroseconds(600);
    }

    // Insertion sort — N=32, fast enough here
    for (uint8_t i = 1; i < N; i++) {
        int16_t key = raw[i];
        int8_t  j   = (int8_t)(i - 1);
        while (j >= 0 && raw[j] > key) {
            raw[j + 1] = raw[j];
            j--;
        }
        raw[j + 1] = key;
    }

    // Trim mean: discard 4 lowest, 4 highest
    long sum = 0;
    for (uint8_t i = 4; i < N - 4; i++) sum += raw[i];
    int16_t result = (int16_t)(sum / (N - 8));

    // Single-ended reads should never be negative.
    // Floating inputs can produce small negative noise — clamp.
    if (result < 0) result = 0;

    r.raw   = result;
    r.volts = result * VOLTS_PER_COUNT;
    r.valid = true;
    return r;
}

void adsDiagnostic() {
    LOG_DIVIDER();
    LOG_INFO("ADS1115", "Channel diagnostic:");
    const char* labels[] = {
        "A0 LDR ambient",
        "A1 LDR ref glass",
        "A2 Rain/water",
        "A3 spare"
    };
    for (uint8_t ch = 0; ch < 4; ch++) {
        ADCReading r = readChannel(ch);
        LOG_DATA("ADS1115", "  %s -> raw=%-6d  V=%.4f",
                 labels[ch], r.raw, r.volts);
    }
    LOG_DIVIDER();
}