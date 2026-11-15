/**
 * Font binding from UI_FONT_ID — LovyanGFX built-in fonts.
 */
#pragma once

#include "lgfx_enduro.h"
#include "ui_colors.h"
#include "ui_config.h"

inline void uiDrawTextCentered(Tft &tft, const char *text, int anchorY,
                               uint8_t size, uint16_t color, bool vCenter,
                               int16_t *outX = nullptr, int16_t *outY = nullptr,
                               uint16_t *outW = nullptr,
                               uint16_t *outH = nullptr) {
  tft.setFont(&fonts::Font0);
  tft.setTextSize(size);
  tft.setTextColor(color, COL_BG);
  tft.setTextDatum(vCenter ? middle_center : top_center);

  const int32_t w = tft.textWidth(text);
  const int32_t h = tft.fontHeight();
  const int x = UI_CX;
  const int y = anchorY;
  tft.drawString(text, x, y);

  if (outX != nullptr) {
    *outX = (int16_t)(UI_CX - w / 2);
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
