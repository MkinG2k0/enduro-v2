/**
 * Custom Boot Splash Logo stored in LittleFS (/logo.bin) and cached in RAM.
 * Supports up to 160×160 1-bit packed bitmap (max 3200 bytes) with RGB565 tint.
 * Core 0 performs all LittleFS I/O; Core 1 reads purely from RAM buffer.
 */
#pragma once

#include <Arduino.h>

static constexpr uint16_t LOGO_MAX_DIM = 160;
static constexpr size_t LOGO_MAX_BYTES = (LOGO_MAX_DIM * LOGO_MAX_DIM) / 8;

struct BootLogoRam {
  bool valid;
  uint16_t w;
  uint16_t h;
  uint16_t color565;
  uint8_t bits[LOGO_MAX_BYTES];
};

/** Load /logo.bin from LittleFS into RAM cache (Core 0 setup). */
bool bootLogoLoad();
/** Copy current RAM logo safely for Core 1 drawing. */
const BootLogoRam &bootLogoGet();

/** Serial upload protocol handlers (Core 0). */
bool bootLogoUploadBegin(uint16_t w, uint16_t h, uint16_t color565);
bool bootLogoUploadHex(const char *hex);
bool bootLogoUploadEnd();
bool bootLogoClear();
void bootLogoPrintInfo();
