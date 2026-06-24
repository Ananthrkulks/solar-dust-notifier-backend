#pragma once
#include <Arduino.h>

#ifndef __INTELLISENSE__

#define LOG_INFO(mod, fmt, ...) \
    Serial.printf("[INFO]  [%-10s] " fmt "\n", mod, ##__VA_ARGS__)

#define LOG_WARN(mod, fmt, ...) \
    Serial.printf("[WARN]  [%-10s] " fmt "\n", mod, ##__VA_ARGS__)

#define LOG_ERROR(mod, fmt, ...) \
    Serial.printf("[ERROR] [%-10s] " fmt "\n", mod, ##__VA_ARGS__)

#define LOG_DATA(mod, fmt, ...) \
    Serial.printf("[DATA]  [%-10s] " fmt "\n", mod, ##__VA_ARGS__)

#define LOG_DIVIDER() \
    Serial.println(F("══════════════════════════════════════════════════"))

#else

#define LOG_INFO(mod, fmt, ...)
#define LOG_WARN(mod, fmt, ...)
#define LOG_ERROR(mod, fmt, ...)
#define LOG_DATA(mod, fmt, ...)
#define LOG_DIVIDER()

#endif