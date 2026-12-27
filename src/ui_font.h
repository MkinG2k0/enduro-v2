/**
 * Runtime font selection from g_ui.fontId (LovyanGFX).
 * 0..7: Classic bitmap & GFXFF fonts.
 * 8..15: True 8-bit anti-aliased VLW smooth fonts (Roboto, Exo 2, Chakra Petch,
 *        Orbitron, DIN/Bahnschrift, Russo One, Montserrat).
 */
#pragma once

#include "lgfx_enduro.h"
#include "smooth_fonts.h"
#include "ui_colors.h"
#include "ui_config.h"

inline bool uiFontIsSmooth(uint8_t fontId) {
  return fontId >= SMOOTH_FONT_BASE_ID;
}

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
  const SmoothFontPair *sp = getSmoothFontPair(g_ui.fontId);
  float s = (size < 0.25f) ? 0.25f : size;
  bool loadedVlw = false;
  if (sp != nullptr) {
    tft.loadFont(sp->smallVlw);
    loadedVlw = true;
    /* Normalize against ~24px VLW small face so szBoot=1.0 looks natural */
    s = s * 1.15f;
  } else {
    tft.setFont(uiFontFace());
  }
  tft.setTextSize(s);
  tft.setTextColor((uint16_t)color, (uint16_t)COL_BG);
  tft.setTextDatum(vCenter ? middle_center : top_center);

  const int32_t w = tft.textWidth(text);
  const int32_t h = tft.fontHeight();
  tft.drawString(text, anchorX, anchorY);

  if (loadedVlw) {
    tft.unloadFont();
  }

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
