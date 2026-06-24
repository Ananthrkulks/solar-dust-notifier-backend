#pragma once

// ═══════════════════════════════════════════════════════
// PIN ASSIGNMENTS — Solar Dust Notifier v1.0
// Board: ESP32-S3 DevKitC-1
// Last updated: production v1.0
// ═══════════════════════════════════════════════════════

// ── I2C Bus ─────────────────────────────────────────────
// Devices sharing this bus:
//   ADS1115  at 0x48  (ADDR pin → GND)
//   LCD 20x4 at 0x27  (or 0x3F — check with I2C scanner)
#define PIN_SDA                 8
#define PIN_SCL                 9

// ── SPI Bus ─────────────────────────────────────────────
// Devices sharing this bus:
//   LoRa Ra-02 SX1278 (CS on PIN_LORA_CS)
// SD card removed from this version — LoRa only on SPI
#define PIN_MOSI               11
#define PIN_MISO               13
#define PIN_SCK                12

// ── LoRa SX1278 / Ra-02 ─────────────────────────────────
// CRITICAL: Ra-02 is 3.3V ONLY. Connecting to 5V destroys it.
#define PIN_LORA_CS             5    // NSS / chip select
#define PIN_LORA_RST            6    // reset
#define PIN_LORA_DIO0           7    // interrupt: TX done / RX ready

// ── Onboard RGB LED ──────────────────────────────────────
// ESP32-S3 DevKitC-1: try GPIO48 first.
// If LED does not respond, change to GPIO38.
#define PIN_RGB                48

// ── I2C device addresses ─────────────────────────────────
#define ADDR_ADS1115          0x48
#define ADDR_LCD              0x27   // Change to 0x3F if scanner shows 0x3F

// ── LCD dimensions ───────────────────────────────────────
#define LCD_COLS               20
#define LCD_ROWS                4

// ── ADS1115 channel assignments ──────────────────────────
// These map physical sensor wires to ADS1115 input channels.
// Do not change after wiring is finalised.
#define ADS_CH_LDR_AMBIENT      0    // A0 — open-air LDR voltage divider
#define ADS_CH_LDR_REFERENCE    1    // A1 — reference glass LDR divider
#define ADS_CH_RAIN             2    // A2 — rain/water sensor AO pin
// A3 — reserved for future use

// ── LoRa frequency ───────────────────────────────────────
// India ISM band: 433 MHz
// Change to 868E6 for Europe or 915E6 for US
#define LORA_FREQUENCY        433E6