#include "ui_icons.h"

void uiDrawIconWrench(Tft &tft, int16_t cx, int16_t cy, uint16_t color,
                      uint16_t bg) {
  tft.fillRect(cx - 10, cy - 10, 20, 20, bg);
  if (color == bg) {
    return;
  }
  /* Diagonal wrench shaft */
  tft.drawWideLine(cx - 5, cy + 5, cx + 3, cy - 3, 3.0f, color);
  /* Open C-jaw at upper-right */
  tft.fillCircle(cx + 4, cy - 4, 5, color);
  tft.fillCircle(cx + 6, cy - 6, 2, bg);
  /* Tail ring at lower-left */
  tft.fillCircle(cx - 5, cy + 5, 3, color);
  tft.fillCircle(cx - 5, cy + 5, 1, bg);
}

void uiDrawIconRec(Tft &tft, int16_t cx, int16_t cy, bool visible,
                   uint16_t color, uint16_t bg) {
  tft.fillRect(cx - 8, cy - 8, 16, 16, bg);
  if (!visible) {
    return;
  }
  tft.drawCircle(cx, cy, 6, color);
  tft.fillCircle(cx, cy, 3, color);
}

void uiDrawIconMoon(Tft &tft, int16_t cx, int16_t cy, bool visible,
                    uint16_t color, uint16_t bg) {
  tft.fillRect(cx - 8, cy - 8, 16, 16, bg);
  if (!visible) {
    return;
  }
  tft.fillCircle(cx, cy, 6, color);
  tft.fillCircle(cx + 3, cy - 2, 5, bg);
}

void uiDrawIconHighBeam(Tft &tft, int16_t cx, int16_t cy, uint16_t color,
                        uint16_t bg) {
  tft.fillRect(cx - 13, cy - 8, 26, 16, bg);
  /* Lamp dome on right */
  tft.fillCircle(cx + 3, cy, 6, color);
  tft.fillRect(cx - 3, cy - 6, 5, 13, bg);
  tft.fillRect(cx + 1, cy - 6, 2, 13, color);
  /* 4 parallel light beams on left */
  for (int8_t dy = -5; dy <= 5; dy += 3) {
    tft.drawFastHLine(cx - 11, cy + dy, 9, color);
  }
}

void uiDrawDefaultBootLogo(Tft &tft, int16_t cx, int16_t cy, uint16_t colMain,
                           uint16_t colAccent, uint16_t bg) {
  /* Sleek geometric Enduro mountain & wheel crest */
  tft.drawCircle(cx, cy, 42, colAccent);
  tft.drawCircle(cx, cy, 41, colAccent);
  tft.drawCircle(cx, cy, 35, colMain);
  /* Stylized mountain peaks inside the ring */
  tft.fillTriangle(cx - 26, cy + 16, cx - 6, cy - 18, cx + 10, cy + 16, colMain);
  tft.fillTriangle(cx - 4, cy + 16, cx + 12, cy - 10, cx + 26, cy + 16,
                   colAccent);
  /* Clean snow/cutout line */
  tft.fillTriangle(cx - 6, cy - 12, cx - 12, cy - 2, cx, cy - 2, bg);
  tft.fillRect(cx - 28, cy + 16, 56, 3, colAccent);
}
