#include "ui_labels.h"

#include <math.h>

#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_font.h"

static TextSlot g_spdSlot = {};
static TextSlot g_rpmSlot = {};
static TextSlot g_gearSlot = {};

/* 1-bit palette off-screen buffers — ~16× smaller than 16-bit RGB565 and
 * single SPI blit instead of clearRect + Free-font drawString on the panel. */
struct LabelSpr {
  LGFX_Sprite spr;
  uint16_t w;
  uint16_t h;
  bool ready;
};

static LabelSpr g_spdSpr = {};
static LabelSpr g_rpmSpr = {};
static LabelSpr g_gearSpr = {};

static void releaseLabelSpr(LabelSpr &ls) {
  if (ls.ready) {
    ls.spr.deleteSprite();
    ls.ready = false;
    ls.w = 0;
    ls.h = 0;
  }
}

static void clearOutside(Tft &tft, const TextSlot &old, int16_t x, int16_t y,
                         uint16_t w, uint16_t h) {
  if (!old.valid) {
    return;
  }
  const int16_t ox2 = (int16_t)(old.x + (int16_t)old.w);
  const int16_t oy2 = (int16_t)(old.y + (int16_t)old.h);
  const int16_t nx2 = (int16_t)(x + (int16_t)w);
  const int16_t ny2 = (int16_t)(y + (int16_t)h);

  if (old.y < y) {
    tft.fillRect(old.x, old.y, (int16_t)old.w, (int16_t)(y - old.y), COL_BG);
  }
  if (oy2 > ny2) {
    tft.fillRect(old.x, ny2, (int16_t)old.w, (int16_t)(oy2 - ny2), COL_BG);
  }
  if (old.x < x) {
    const int16_t top = (old.y > y) ? old.y : y;
    const int16_t bot = (oy2 < ny2) ? oy2 : ny2;
    if (bot > top) {
      tft.fillRect(old.x, top, (int16_t)(x - old.x), (int16_t)(bot - top),
                   COL_BG);
    }
  }
  if (ox2 > nx2) {
    const int16_t top = (old.y > y) ? old.y : y;
    const int16_t bot = (oy2 < ny2) ? oy2 : ny2;
    if (bot > top) {
      tft.fillRect(nx2, top, (int16_t)(ox2 - nx2), (int16_t)(bot - top),
                   COL_BG);
    }
  }
}

static void trimSides(Tft &tft, const TextSlot &old, int16_t x, int16_t y,
                      uint16_t w, uint16_t h) {
  (void)y;
  (void)h;
  if (!old.valid) {
    return;
  }
  const int16_t ox2 = (int16_t)(old.x + (int16_t)old.w);
  const int16_t nx2 = (int16_t)(x + (int16_t)w);
  if (old.x < x) {
    tft.fillRect(old.x, old.y, (int16_t)(x - old.x), (int16_t)old.h, COL_BG);
  }
  if (ox2 > nx2) {
    tft.fillRect(nx2, old.y, (int16_t)(ox2 - nx2), (int16_t)old.h, COL_BG);
  }
}

static void paintCentered(Tft &tft, TextSlot &slot, const char *text,
                          int anchorX, int anchorY, float size, uint16_t color,
                          bool vCenter) {
  int16_t x = 0;
  int16_t y = 0;
  uint16_t w = 0;
  uint16_t h = 0;

  if (g_ui.fontId == 0) {
    /* GLCD opaque cells — trim only width leftovers (9↔10). */
    uiDrawTextCentered(tft, text, anchorX, anchorY, size, color, vCenter, &x,
                       &y, &w, &h);
    trimSides(tft, slot, x, y, w, h);
  } else {
    /* Measure → clear only overhang → opaque redraw (no full-slot flash). */
    tft.setFont(uiFontFace());
    const float s = (size < 0.25f) ? 0.25f : size;
    tft.setTextSize(s);
    w = (uint16_t)tft.textWidth(text);
    h = (uint16_t)tft.fontHeight();
    x = (int16_t)(anchorX - (int16_t)w / 2);
    y = vCenter ? (int16_t)(anchorY - (int16_t)h / 2) : (int16_t)anchorY;
    clearOutside(tft, slot, x, y, w, h);
    tft.setTextColor(color, COL_BG);
    tft.setTextDatum(vCenter ? middle_center : top_center);
    tft.drawString(text, anchorX, anchorY);
  }

  slot.x = x;
  slot.y = y;
  slot.w = w;
  slot.h = h;
  slot.valid = (w > 0 && h > 0);
}

static bool ensureLabelSpr(Tft &tft, LabelSpr &ls, const char *sampleMax,
                           const char *sampleAlt, float size) {
  if (ls.ready) {
    return true;
  }
  tft.setFont(uiFontFace());
  const float s = (size < 0.25f) ? 0.25f : size;
  tft.setTextSize(s);
  uint16_t maxW = (uint16_t)tft.textWidth(sampleMax);
  if (sampleAlt != nullptr) {
    const uint16_t altW = (uint16_t)tft.textWidth(sampleAlt);
    if (altW > maxW) {
      maxW = altW;
    }
  }
  const uint16_t maxH = (uint16_t)tft.fontHeight();
  if (maxW == 0 || maxH == 0) {
    return false;
  }
  tft.waitDMA();
  ls.spr.setColorDepth(1);
  if (!ls.spr.createSprite(maxW, maxH)) {
    return false;
  }
  ls.spr.setFont(uiFontFace());
  ls.spr.setTextSize(s);
  ls.w = maxW;
  ls.h = maxH;
  ls.ready = true;
  return true;
}

static void paintSpriteLabel(Tft &tft, LabelSpr &ls, TextSlot &slot,
                             const char *text, const char *sampleMax,
                             const char *sampleAlt, int anchorX, int anchorY,
                             float size, uint16_t color, bool vCenter) {
  /* Fast path: Font0 stays on-panel (cheap opaque cells). */
  if (g_ui.fontId == 0) {
    paintCentered(tft, slot, text, anchorX, anchorY, size, color, vCenter);
    return;
  }

  if (!ensureLabelSpr(tft, ls, sampleMax, sampleAlt, size)) {
    paintCentered(tft, slot, text, anchorX, anchorY, size, color, vCenter);
    return;
  }

  tft.waitDMA();
  ls.spr.setPaletteColor(0, (uint16_t)COL_BG);
  ls.spr.setPaletteColor(1, (uint16_t)color);
  ls.spr.fillSprite(0);
  ls.spr.setTextColor(1, 0);
  ls.spr.setTextDatum(vCenter ? middle_center : top_center);
  ls.spr.drawString(text, (int32_t)(ls.w / 2),
                    vCenter ? (int32_t)(ls.h / 2) : 0);

  const int16_t x = (int16_t)(anchorX - (int16_t)ls.w / 2);
  const int16_t y =
      vCenter ? (int16_t)(anchorY - (int16_t)ls.h / 2) : (int16_t)anchorY;
  clearOutside(tft, slot, x, y, ls.w, ls.h);
  ls.spr.pushSprite(&tft, x, y);

  slot.x = x;
  slot.y = y;
  slot.w = ls.w;
  slot.h = ls.h;
  slot.valid = true;
}

static bool hbContainsDeg(float degStart, float degEnd, float target) {
  float d = fmodf(target - degEnd, 360.0f);
  if (d < 0.0f) {
    d += 360.0f;
  }
  return d <= (degStart - degEnd);
}

void uiLabelsReset() {
  g_spdSlot.valid = false;
  g_rpmSlot.valid = false;
  g_gearSlot.valid = false;
  releaseLabelSpr(g_spdSpr);
  releaseLabelSpr(g_rpmSpr);
  releaseLabelSpr(g_gearSpr);
}

void uiPaintSpeed(Tft &tft, int speedKmh) {
  if (!UI_SHOW_SPEED) {
    return;
  }
  char buf[8];
  if (speedKmh < 0) {
    speedKmh = 0;
  }
  if (speedKmh > 999) {
    speedKmh = 999;
  }
  itoa(speedKmh, buf, 10);
  paintSpriteLabel(tft, g_spdSpr, g_spdSlot, buf, "999", nullptr, UI_SPD_X,
                   UI_SPD_Y, UI_FONT_SIZE_SPEED, COL_TEXT, true);
}

void uiPaintRpmNum(Tft &tft, int rpm) {
  if (!UI_SHOW_RPM) {
    return;
  }
  char buf[8];
  itoa(rpm, buf, 10);
  const char *sample = (UI_RPM_MAX >= 10000) ? "99999" : "9999";
  paintSpriteLabel(tft, g_rpmSpr, g_rpmSlot, buf, sample, nullptr, UI_RPM_X,
                   UI_RPM_Y, UI_FONT_SIZE_RPM, COL_DIM, false);
}

void uiPaintGear(Tft &tft, int gear) {
  if (!UI_SHOW_GEAR) {
    return;
  }
  char gbuf[2];
  uint16_t gcol = COL_OK;
  if (gear < 0 || gear > 6) {
    gbuf[0] = '-';
    gbuf[1] = 0;
    gcol = COL_ERR;
  } else if (gear == 0) {
    gbuf[0] = 'N';
    gbuf[1] = 0;
    gcol = COL_ACCENT;
  } else {
    gbuf[0] = (char)('0' + gear);
    gbuf[1] = 0;
  }
  paintSpriteLabel(tft, g_gearSpr, g_gearSlot, gbuf, "N", "8", UI_GEAR_X,
                   UI_GEAR_Y, UI_FONT_SIZE_GEAR, gcol, false);
}

bool uiGearOverlapsHb() {
  if (!UI_SHOW_HB || !g_gearSlot.valid) {
    return false;
  }
  const float half = UI_HB_SWEEP_DEG * 0.5f;
  const float deg0 = UI_HB_CENTER_DEG + half;
  const float deg1 = UI_HB_CENTER_DEG - half;
  const int rOut = UI_HB_R_OUT;
  const int rIn = (UI_HB_R_OUT > UI_HB_THICKNESS) ? (UI_HB_R_OUT - UI_HB_THICKNESS) : 0;

  int16_t xs[8];
  int16_t ys[8];
  uint8_t n = 0;
  arcPolar(rOut, deg0, xs[n], ys[n]);
  n++;
  arcPolar(rOut, deg1, xs[n], ys[n]);
  n++;
  arcPolar(rIn, deg0, xs[n], ys[n]);
  n++;
  arcPolar(rIn, deg1, xs[n], ys[n]);
  n++;

  static constexpr float kCards[4] = {0.0f, 90.0f, 180.0f, 270.0f};
  for (uint8_t i = 0; i < 4; i++) {
    if (hbContainsDeg(deg0, deg1, kCards[i])) {
      arcPolar(rOut, kCards[i], xs[n], ys[n]);
      n++;
    }
  }

  int32_t hx0 = xs[0];
  int32_t hx1 = xs[0];
  int32_t hy0 = ys[0];
  int32_t hy1 = ys[0];
  for (uint8_t i = 1; i < n; i++) {
    if (xs[i] < hx0) {
      hx0 = xs[i];
    }
    if (xs[i] > hx1) {
      hx1 = xs[i];
    }
    if (ys[i] < hy0) {
      hy0 = ys[i];
    }
    if (ys[i] > hy1) {
      hy1 = ys[i];
    }
  }
  hx0 -= 2;
  hy0 -= 2;
  hx1 += 2;
  hy1 += 2;

  const int32_t gx0 = g_gearSlot.x;
  const int32_t gy0 = g_gearSlot.y;
  const int32_t gx1 = gx0 + (int32_t)g_gearSlot.w;
  const int32_t gy1 = gy0 + (int32_t)g_gearSlot.h;
  return hx0 < gx1 && hx1 > gx0 && hy0 < gy1 && hy1 > gy0;
}

void uiPaintHb(Tft &tft, bool hb) {
  if (!UI_SHOW_HB) {
    return;
  }
  const float half = UI_HB_SWEEP_DEG * 0.5f;
  arcFillSpanAt(tft, UI_HB_R_OUT, UI_HB_R_IN, UI_HB_CENTER_DEG + half,
                UI_HB_CENTER_DEG - half, hb ? COL_HB : COL_TRACK);
}

void uiPaintLabels(Tft &tft, int speedKmh, int rpmShown, int gear, bool hb) {
  uiPaintRpmNum(tft, rpmShown);
  uiPaintSpeed(tft, speedKmh);
  uiPaintGear(tft, gear);
  uiPaintHb(tft, hb);
}
