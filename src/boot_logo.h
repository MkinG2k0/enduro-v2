/**
 * Custom Boot Splash Logo stored in LittleFS (/logo.bin) and cached in RAM.
 * Supports two formats:
 *   - LOGO_FMT_JPG  (2): Full-color compressed JPEG up to 360×360 (max 48 KB)
 *   - LOGO_FMT_MONO (1): Optional 1-bit monochrome/vector bitmap up to 160×160
 * Core 0 performs all LittleFS I/O; Core 1 reads purely from RAM buffer.
 */
#pragma once

#include <Arduino.h>

static constexpr uint16_t LOGO_MONO_MAX_DIM = 160;
static constexpr uint16_t LOGO_JPG_MAX_DIM = 360;
static constexpr size_t LOGO_MAX_BYTES = 49152; /* 48 KB max compressed JPEG */

enum LogoFormat : uint8_t {
  LOGO_FMT_NONE = 0,
  LOGO_FMT_MONO = 1,
  LOGO_FMT_JPG = 2,
};

struct BootLogoRam {
  bool valid;
  uint8_t fmt;
  uint16_t w;
  uint16_t h;
  uint16_t color565;
  uint32_t len;
  uint8_t data[LOGO_MAX_BYTES];
};

/** Load /logo.bin from LittleFS into RAM cache (Core 0 setup). */
bool bootLogoLoad();
/** Read-only RAM cache for Core 1 drawing. */
const BootLogoRam &bootLogoGet();

/** Serial upload protocol handlers (Core 0, streams to /logo.tmp in LittleFS). */
bool bootLogoUploadBeginMono(uint16_t w, uint16_t h, uint16_t color565);
bool bootLogoUploadBeginJpg(uint32_t byteLen, uint16_t w, uint16_t h);
bool bootLogoUploadHex(const char *hex);
bool bootLogoUploadBase64(const char *b64);
bool bootLogoUploadEnd();
bool bootLogoClear();
void bootLogoPrintInfo();
