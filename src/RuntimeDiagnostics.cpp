#include "RuntimeDiagnostics.h"

#include <Arduino.h>
#include "BoardConfig.h"

#if defined(ESP8266)
#include <umm_malloc/umm_heap_select.h>
#else
#include <esp_flash.h>
#if CONFIG_SPIRAM_SUPPORT || CONFIG_SPIRAM
#if CONFIG_IDF_TARGET_ESP32S3
#include <esp32s3/spiram.h>
#else
#include <esp32/spiram.h>
#endif
#endif
#endif

namespace {

unsigned detectedFlashSize() {
#if defined(ESP8266)
  return ESP.getFlashChipRealSize();
#else
  uint32_t size = 0;
  return esp_flash_get_physical_size(esp_flash_default_chip, &size) == ESP_OK
             ? size : 0;
#endif
}

const char *sizeOrNull(char (&buffer)[11], unsigned bytes, bool available) {
  if (!available)
    return "null";
  snprintf(buffer, sizeof(buffer), "%u", bytes);
  return buffer;
}

} // namespace

int formatRuntimeMemoryPrefix(char *buffer, size_t size) {
  static const unsigned flashSize = detectedFlashSize();
  unsigned heap, maxBlock;
  unsigned psramSize = 0;
  unsigned freePsram = 0;
#if defined(ESP8266)
  const char *chipModel = WLED_PLATFORM_NAME;
  {
    HeapSelectDram dram;
    heap = ESP.getFreeHeap();
    maxBlock = ESP.getMaxFreeBlockSize();
  }
#else
  const char *chipModel = ESP.getChipModel();
  heap = ESP.getFreeHeap();
  maxBlock = ESP.getMaxAllocHeap();
#if CONFIG_SPIRAM_SUPPORT || CONFIG_SPIRAM
  if (psramFound()) {
    psramSize = esp_spiram_get_size();
    freePsram = ESP.getFreePsram();
  }
#endif
#endif

  char flash[11], psram[11], psramFree[11];
  return snprintf_P(buffer, size, PSTR(
      "{\"chip\":\"%s\",\"chipModel\":\"%s\",\"flashSize\":%s,"
      "\"heap\":%u,\"maxBlock\":%u,\"psramSize\":%s,\"freePsram\":%s"),
      WLED_PLATFORM_NAME, chipModel,
      sizeOrNull(flash, flashSize, flashSize != 0), heap, maxBlock,
      sizeOrNull(psram, psramSize, psramSize != 0),
      sizeOrNull(psramFree, freePsram, psramSize != 0));
}
