// Lightweight logging macros. Wraps Arduino's Serial when compiled for the
// device; on the `native` test env (no Arduino.h) falls back to stdio so
// pure-logic modules (ride/, bluetooth/codecs/, settings/) can be unit
// tested without pulling in the whole framework.
#pragma once

#if defined(ARDUINO)
#include <Arduino.h>
#define RD_LOG_PORT Serial
#define RD_LOGI(tag, fmt, ...) RD_LOG_PORT.printf("[I][%s] " fmt "\n", tag, ##__VA_ARGS__)
#define RD_LOGW(tag, fmt, ...) RD_LOG_PORT.printf("[W][%s] " fmt "\n", tag, ##__VA_ARGS__)
#define RD_LOGE(tag, fmt, ...) RD_LOG_PORT.printf("[E][%s] " fmt "\n", tag, ##__VA_ARGS__)
#else
#include <cstdio>
#define RD_LOGI(tag, fmt, ...) std::printf("[I][%s] " fmt "\n", tag, ##__VA_ARGS__)
#define RD_LOGW(tag, fmt, ...) std::printf("[W][%s] " fmt "\n", tag, ##__VA_ARGS__)
#define RD_LOGE(tag, fmt, ...) std::printf("[E][%s] " fmt "\n", tag, ##__VA_ARGS__)
#endif
