#pragma once

#include <cstdint>

// This board definition is supplied by PlatformIO's seeed_xiao_esp32s3 target.
#if defined(ARDUINO_XIAO_ESP32S3)
#define WLED_XIAO_SAFE_DISPLAY 1
#define WLED_DEFAULT_DIN 9
#define WLED_DEFAULT_CLK 7
#define WLED_DEFAULT_CS 44
#define WLED_DEFAULT_ONEWIRE 4
#elif defined(ESP8266)
#define WLED_DEFAULT_DIN 13
#define WLED_DEFAULT_CLK 14
#define WLED_DEFAULT_CS 12
#define WLED_DEFAULT_ONEWIRE 2
#else
#define WLED_DEFAULT_DIN 23
#define WLED_DEFAULT_CLK 18
#define WLED_DEFAULT_CS 5
#define WLED_DEFAULT_ONEWIRE 4
#endif

#ifndef WLED_DISPLAY_DIN
#define WLED_DISPLAY_DIN WLED_DEFAULT_DIN
#endif
#ifndef WLED_DISPLAY_CLK
#define WLED_DISPLAY_CLK WLED_DEFAULT_CLK
#endif
#ifndef WLED_DISPLAY_CS
#define WLED_DISPLAY_CS WLED_DEFAULT_CS
#endif
#ifndef WLED_ONEWIRE_PIN
#define WLED_ONEWIRE_PIN WLED_DEFAULT_ONEWIRE
#endif

#if defined(ESP8266)
#define WLED_PLATFORM_NAME "ESP8266"
#elif defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARDUINO_XIAO_ESP32S3)
#define WLED_PLATFORM_NAME "ESP32-S3"
#define WLED_OTA_DISABLED 1
#else
#define WLED_PLATFORM_NAME "ESP32"
#endif

namespace boardDisplay {

#if defined(WLED_XIAO_SAFE_DISPLAY)
constexpr uint8_t bootIntensity = 0;
constexpr uint8_t defaultIntensity = 2;
constexpr uint8_t maxIntensity = 5;

constexpr uint8_t limitIntensity(long value) {
  return value < 0 ? 0 : value > maxIntensity ? maxIntensity : value;
}
#else
constexpr uint8_t bootIntensity = 7;
constexpr uint8_t defaultIntensity = 7;

constexpr uint8_t limitIntensity(long value) {
  return static_cast<uint8_t>(value);
}
#endif

} // namespace boardDisplay
