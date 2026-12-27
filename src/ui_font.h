/**
 * Runtime font face from g_ui.fontId (LovyanGFX).
 * 0..7: Classic bitmap & GFXFF fonts.
 * 8..11: Smooth anti-aliased fonts (Orbitron & DejaVu).
 */
#pragma once

#include "lgfx_enduro.h"
#include "ui_colors.h"
#include "ui_config.h"

inline bool uiFontIsSmooth(uint8_t fontId) { return fontId >= 8; }

inline const lgfx::IFont *uiFontFace(void) {
  switch (g_ui.fontId) {
  case 0:
    return &fonts::Font0;
  case 1:
    return &fonts::TomThumb;
  case 2:
    return &fonts::FreeMono12pt7b;
  case 3:
    return &fonts::FreeMonoBold12pt7b;
  case 5:
    return &fonts::FreeSansBold12pt7b;
  case 6:
    return &fonts::FreeSans18pt7b;
  case 7:
    return &fonts::FreeSansBold18pt7b;
  case 8:
    return &fonts::Orbitron_Light_24;
  case 9:
    return &fonts::Orbitron_Light_32;
  case 10:
    return &fonts::DejaVu24;
  case 11:
    return &fonts::DejaVu40;
  case 4:
  default:
    return &fonts::FreeSans12pt7b;
  }
}

inline void uiDrawTextCentered(Tft &tft, const char *text, int anchorX,
                               int anchorY, float size, uint16_t color,
                               bool vCenter, int16_t *outX = nullptr,
                               int16_t *outY = nullptr,
                               uint16_t *outW = nullptr,
                               uint16_t *outH = nullptr) {
  tft.setFont(uiFontFace());
  const float s = (size < 0.25f) ? 0.25f : size;
  tft.setTextSize(s);
  tft.setTextColor(color, COL_BG);
  tft.setTextDatum(vCenter ? middle_center : top_center);

  const int32_t w = tft.textWidth(text);
  const int32_t h = tft.fontHeight();
  tft.drawString(text, anchorX, anchorY);

  if (outX != nullptr) {
    *outX = (int16_t)(anchorX - w / 2);
  }
  if (outY != nullptr) {
    *outY = vCenter ? (int16_t)(anchorY - h / 2) : (int16_t)anchorY;
  }
  if (outW != nullptr) {
    *outW = (uint16_t)w;
  }
  if (outH != nullptr) {
    *outH = (uint16_t)h;
  }
}
