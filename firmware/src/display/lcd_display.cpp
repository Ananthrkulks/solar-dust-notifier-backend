#include "lcd_display.h"
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include "../../include/pins.h"
#include "../../include/config.h"
#include "../../include/logger.h"

static LiquidCrystal_I2C lcd(ADDR_LCD, LCD_COLS, LCD_ROWS);
static bool g_ready = false;

// Helper: print exactly LCD_COLS characters on one row
// Pads with spaces if shorter, truncates if longer
static void printRow(uint8_t row, const String& text) {
    lcd.setCursor(0, row);
    String s = text;
    while ((int)s.length() < LCD_COLS) s += ' ';
    lcd.print(s.substring(0, LCD_COLS));
}

InitResult initLCD() {
    Wire.begin(PIN_SDA, PIN_SCL);
    lcd.init();
    lcd.backlight();
    lcd.clear();

    // Write test text to verify LCD is responding
    printRow(0, "Solar Dust Notifier ");
    printRow(1, "   Initialising...  ");
    printRow(2, "                    ");
    printRow(3, "   Please wait...   ");

    g_ready = true;
    LOG_INFO("LCD", "Initialised at I2C 0x%02X", ADDR_LCD);
    LOG_INFO("LCD", "If blank: adjust contrast pot on I2C adapter");
    return InitResult::OK;
}

bool isLCDReady() { return g_ready; }

void lcdBacklight(bool on) {
    if (!g_ready) return;
    if (on) lcd.backlight();
    else    lcd.noBacklight();
}

void lcdShowBoot(uint32_t bootCount) {
    if (!g_ready) return;
    lcd.clear();
    printRow(0, "Solar Dust Notifier ");
    printRow(1, " Boot #" + String(bootCount));
    printRow(2, " Warming up...      ");
    printRow(3, "                    ");
}

void lcdShowCalibrating(uint8_t samplesCollected) {
    if (!g_ready) return;
    printRow(0, "  CALIBRATING       ");
    printRow(1, "  Sample " + String(samplesCollected) +
               "/" + String(ROLLING_WINDOW_SIZE));
    printRow(2, "  Keep LDRs in      ");
    printRow(3, "  same light source ");
}

void lcdShowMessage(const String& l0, const String& l1,
                    const String& l2, const String& l3) {
    if (!g_ready) return;
    lcd.clear();
    printRow(0, l0); printRow(1, l1);
    printRow(2, l2); printRow(3, l3);
}

// ══════════════════════════════════════════════════════
// updateLCD — main display, called each reading cycle
//
// Line 0: SOIL: 21.4%   [STATUS]
// Line 1: Ratio: 0.7812  B:42
// Line 2: Rain: DRY      OK
// Line 3: WiFi OK  LoRa OK
// ══════════════════════════════════════════════════════
void updateLCD(const SensorSnapshot& snap, bool alertActive) {
    if (!g_ready) return;

    char buf[21];

    // ── Line 0: Soiling + status ─────────────────────
    if (!snap.ldr.baselineValid) {
        snprintf(buf, sizeof(buf), "SOIL: CALIBRATING   ");
    } else {
        const char* status = "CLEAN ";
        if (alertActive ||
            snap.ldr.soilingCorrectedPct >= THRESHOLD_ALERT_PCT)
            status = "ALERT!";
        else if (snap.ldr.soilingCorrectedPct >= THRESHOLD_WARN_PCT)
            status = "WARN  ";

        snprintf(buf, sizeof(buf), "SOIL:%5.1f%% %s",
                 snap.ldr.soilingCorrectedPct, status);
    }
    printRow(0, buf);

    // ── Line 1: Ratio + boot count ────────────────────
    snprintf(buf, sizeof(buf), "Ratio:%.4f  B:%-4lu",
             snap.ldr.avgRatio, snap.bootIndex);
    printRow(1, buf);

    // ── Line 2: Rain status ───────────────────────────
    snprintf(buf, sizeof(buf), "Rain: %-3s  Amb:%5d",
             snap.rain.isRaining ? "WET" : "DRY",
             snap.ldr.ambientRaw);
    printRow(2, buf);

    // ── Line 3: Night mode or daylight indicator ──────
    if (!snap.ldr.isDaylight) {
        printRow(3, "   NIGHT MODE       ");
    } else {
        snprintf(buf, sizeof(buf), "Ref:%-5d Uptime:%3lum",
                 snap.ldr.referenceRaw,
                 snap.rtcElapsedSec / 60);
        printRow(3, buf);
    }
}