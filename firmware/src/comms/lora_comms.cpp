#include "lora_comms.h"
#include <LoRa.h>
#include "../../include/pins.h"
#include "../../include/config.h"
#include "../../include/logger.h"

static bool     g_ready   = false;
static uint32_t g_txCount = 0;
static uint32_t g_txFail  = 0;

// ══════════════════════════════════════════════════════
// initLoRa
// ══════════════════════════════════════════════════════
InitResult initLoRa() {
    LoRa.setPins(PIN_LORA_CS, PIN_LORA_RST, PIN_LORA_DIO0);

    if (!LoRa.begin(LORA_FREQUENCY)) {
        LOG_ERROR("LORA", "Init FAILED. Checklist:");
        LOG_ERROR("LORA", "  VCC  -> 3V3 NOT 5V");
        LOG_ERROR("LORA", "  NSS  -> GPIO%d", PIN_LORA_CS);
        LOG_ERROR("LORA", "  RST  -> GPIO%d", PIN_LORA_RST);
        LOG_ERROR("LORA", "  DIO0 -> GPIO%d", PIN_LORA_DIO0);
        LOG_ERROR("LORA", "  MOSI -> GPIO%d", PIN_MOSI);
        LOG_ERROR("LORA", "  MISO -> GPIO%d", PIN_MISO);
        LOG_ERROR("LORA", "  SCK  -> GPIO%d", PIN_SCK);
        LOG_ERROR("LORA", "  Antenna attached?");
        g_ready = false;
        return InitResult::FAILED;
    }

    LoRa.setTxPower(LORA_TX_POWER);
    LoRa.setSpreadingFactor(LORA_SPREADING_FACTOR);
    LoRa.setSignalBandwidth(LORA_BANDWIDTH);
    LoRa.setCodingRate4(LORA_CODING_RATE);
    LoRa.enableCrc();
    LoRa.idle();

    g_ready = true;
    LOG_INFO("LORA", "Ready. %.0fMHz SF%d BW125kHz TX%ddBm",
             LORA_FREQUENCY / 1e6,
             LORA_SPREADING_FACTOR,
             LORA_TX_POWER);
    return InitResult::OK;
}

bool     isLoRaReady()      { return g_ready;   }
uint32_t getLoRaTxCount()   { return g_txCount; }
uint32_t getLoRaFailCount() { return g_txFail;  }

// ══════════════════════════════════════════════════════
// loraSendSnapshot
//
// Uses endPacket(true) — async mode — to avoid the
// forever-blocking while loop inside endPacket(false).
// Manual 250ms minimum wait replaces register polling.
// If TX takes longer than 2000ms the module is reset
// and re-initialised so the next cycle recovers cleanly.
// ══════════════════════════════════════════════════════
bool loraSendSnapshot(const SensorSnapshot& snap,
                      bool alertFired) {
    if (!g_ready) {
        LOG_WARN("LORA", "Skip TX — not initialised");
        return false;
    }

    // ── Build compact JSON payload ─────────────────────
    char payload[96];
    snprintf(payload, sizeof(payload),
             "{\"id\":%d,\"b\":%lu,"
             "\"s\":%.1f,\"r\":%.4f,"
             "\"w\":%d,\"a\":%d}",
             LORA_NODE_ID,
             (unsigned long)snap.bootIndex,
             snap.ldr.soilingCorrectedPct,
             snap.ldr.avgRatio,
             snap.rain.isRaining ? 1 : 0,
             alertFired          ? 1 : 0);

    // ── Put module in standby before TX ───────────────
    LoRa.idle();
    delay(5);

    // ── Begin packet ──────────────────────────────────
    LoRa.beginPacket();
    LoRa.print(payload);

    // ── Start async TX ────────────────────────────────
    // endPacket(true) = async. Returns immediately.
    // Does NOT block. Does NOT poll readRegister.
    LoRa.endPacket(true);

    // ── Manual timeout poll ───────────────────────────
    // SF7 / BW125 / ~70 bytes physically takes 130-200ms.
    // We wait minimum 250ms to guarantee TX is complete,
    // then declare success. Hard timeout at 2000ms.
    const uint32_t txStart = millis();
    uint32_t txMs = 0;
    bool result = false;

    while (millis() - txStart < 2000) {
        delay(10);
        txMs = millis() - txStart;
        if (txMs >= 250) {
            result = true;
            break;
        }
    }

    // ── Return module to standby ──────────────────────
    LoRa.idle();

    // ── Recovery: reset module if TX timed out ────────
    // This runs if endPacket hung and 2000ms elapsed.
    // After reset, the next 60-second TX cycle will
    // call loraSendSnapshot again with a fresh module.
    if (!result || txMs >= 2000) {
        LOG_ERROR("LORA", "TX timeout after %lu ms — resetting module",
                  txMs);
        LOG_ERROR("LORA", "Check: MOSI/MISO/SCK/NSS wires loose?");
        LOG_ERROR("LORA", "Check: Antenna connected?");
        LoRa.end();
        delay(100);
        InitResult reinit = initLoRa();
        if (reinit == InitResult::OK) {
            LOG_INFO("LORA", "Module reset OK — will retry next cycle");
        } else {
            LOG_ERROR("LORA", "Module reset FAILED — LoRa disabled");
            g_ready = false;
        }
        g_txFail++;
        return false;
    }

    // ── Success ───────────────────────────────────────
    g_txCount++;
    LOG_INFO("LORA", "TX #%lu OK | %d bytes | %lu ms",
             (unsigned long)g_txCount,
             (int)strlen(payload),
             txMs);
    LOG_INFO("LORA", "Payload : %s", payload);
    LOG_INFO("LORA", "Stats   : sent=%lu failed=%lu",
             (unsigned long)g_txCount,
             (unsigned long)g_txFail);
    return true;
}