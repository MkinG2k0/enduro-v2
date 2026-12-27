#include "ui_labels.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_font.h"
#include "ui_icons.h"

static TextSlot g_spdSlot = {};
static TextSlot g_rpmSlot = {};
static TextSlot g_gearSlot = {};
static TextSlot g_widSlot = {};
static char g_lastWidText[24] = {0};
static uint16_t g_lastWidCol = 0;

static bool g_lastSvcIcon = false;
static bool g_lastRecIcon = false;
static bool g_lastNightIcon = false;

struct LabelSpr {
  LGFX_Sprite spr;
  uint16_t w;
  uint16_t h;
  uint8_t depth;
  bool ready;
};

static LabelSpr g_spdSpr = {};
static LabelSpr g_rpmSpr = {};
static LabelSpr g_gearSpr = {};
static LabelSpr g_widSpr = {};

static void releaseLabelSpr(LabelSpr &ls) {
  if (ls.ready) {
    ls.spr.deleteSprite();
    ls.ready = false;
    ls.w = 0;
    ls.h = 0;
    ls.depth = 0;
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
    uiDrawTextCentered(tft, text, anchorX, anchorY, size, color, vCenter, &x,
                       &y, &w, &h);
    trimSides(tft, slot, x, y, w, h);
  } else {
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

static bool ensureLabelSpr(Tft &tft, LabelSpr &ls, const lgfx::IFont *font,
                           const char *sampleMax, const char *sampleAlt,
                           float size, bool smooth) {
  const uint8_t wantDepth = smooth ? 16 : 1;
  if (ls.ready && ls.depth == wantDepth) {
    return true;
  }
  releaseLabelSpr(ls);

  tft.setFont(font);
  const float s = (size < 0.25f) ? 0.25f : size;
  tft.setTextSize(s);
  uint16_t maxW = (uint16_t)tft.textWidth(sampleMax);
  if (sampleAlt != nullptr) {
    const uint16_t altW = (uint16_t)tft.textWidth(sampleAlt);
    if (altW > maxW) {
      maxW = altW;
    }
  }
  maxW = (uint16_t)(maxW + 6);
  uint16_t maxH = (uint16_t)(tft.fontHeight() + 4);
  if (maxW == 0 || maxH == 0 || maxW > UI_SIZE || maxH > UI_SIZE) {
    return false;
  }
  tft.waitDMA();
  ls.spr.setColorDepth(wantDepth);
  if (!ls.spr.createSprite(maxW, maxH)) {
    /* Fallback to 1-bit if 16-bit allocation fails for huge scaled text */
    if (wantDepth == 16) {
      ls.spr.setColorDepth(1);
      if (!ls.spr.createSprite(maxW, maxH)) {
        return false;
      }
      ls.depth = 1;
    } else {
      return false;
    }
  } else {
    ls.depth = wantDepth;
  }
  ls.spr.setFont(font);
  ls.spr.setTextSize(s);
  ls.w = maxW;
  ls.h = maxH;
  ls.ready = true;
  return true;
}

static void paintSpriteLabelWithFont(Tft &tft, LabelSpr &ls, TextSlot &slot,
                                     const lgfx::IFont *font, bool smooth,
                                     const char *text, const char *sampleMax,
                                     const char *sampleAlt, int anchorX,
                                     int anchorY, float size, uint16_t color,
                                     bool vCenter) {
  if (g_ui.fontId == 0 && !smooth) {
    paintCentered(tft, slot, text, anchorX, anchorY, size, color, vCenter);
    return;
  }

  if (!ensureLabelSpr(tft, ls, font, sampleMax, sampleAlt, size, smooth)) {
    paintCentered(tft, slot, text, anchorX, anchorY, size, color, vCenter);
    return;
  }

  tft.waitDMA();
  if (ls.depth == 1) {
    ls.spr.setPaletteColor(0, (uint16_t)COL_BG);
    ls.spr.setPaletteColor(1, (uint16_t)color);
    ls.spr.fillSprite(0);
    ls.spr.setTextColor(1, 0);
  } else {
    ls.spr.fillSprite((uint16_t)COL_BG);
    ls.spr.setTextColor((uint16_t)color, (uint16_t)COL_BG);
  }
  ls.spr.setTextDatum(vCenter ? middle_center : top_center);
  ls.spr.drawString(text, (int32_t)(ls.w / 2),
                    vCenter ? (int32_t)(ls.h / 2) : 2);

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

static void paintSpriteLabel(Tft &tft, LabelSpr &ls, TextSlot &slot,
                             const char *text, const char *sampleMax,
                             const char *sampleAlt, int anchorX, int anchorY,
                             float size, uint16_t color, bool vCenter) {
  paintSpriteLabelWithFont(tft, ls, slot, uiFontFace(),
                           uiFontIsSmooth(g_ui.fontId), text, sampleMax,
                           sampleAlt, anchorX, anchorY, size, color, vCenter);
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
  g_widSlot.valid = false;
  g_lastWidText[0] = 0;
  g_lastWidCol = 0;
  g_lastSvcIcon = false;
  g_lastRecIcon = false;
  g_lastNightIcon = false;
  releaseLabelSpr(g_spdSpr);
  releaseLabelSpr(g_rpmSpr);
  releaseLabelSpr(g_gearSpr);
  releaseLabelSpr(g_widSpr);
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

static void formatWidgetText(uint8_t mode, const StatsView &st, char *out,
                             size_t cap, uint16_t &col) {
  col = COL_DIM;
  switch (mode) {
  case WIDGET_HOURS: {
    const uint32_t tenths = st.engineSec / 360u;
    snprintf(out, cap, "%lu.%lu H", (unsigned long)(tenths / 10u),
             (unsigned long)(tenths % 10u));
    col = st.svcDue ? COL_WARN : COL_DIM;
    break;
  }
  case WIDGET_TRIP_A: {
    const uint32_t hm = st.tripAMeters / 100u;
    snprintf(out, cap, "A %lu.%lu", (unsigned long)(hm / 10u),
             (unsigned long)(hm % 10u));
    col = COL_ACCENT;
    break;
  }
  case WIDGET_TRIP_B: {
    const uint32_t hm = st.tripBMeters / 100u;
    snprintf(out, cap, "B %lu.%lu", (unsigned long)(hm / 10u),
             (unsigned long)(hm % 10u));
    col = COL_ACCENT;
    break;
  }
  case WIDGET_ODO: {
    const uint32_t km = st.odoMeters / 1000u;
    snprintf(out, cap, "ODO %lu", (unsigned long)km);
    col = COL_DIM;
    break;
  }
  case WIDGET_MAX_SPD: {
    snprintf(out, cap, "MAX %u", (unsigned)st.maxSpeedKmh);
    col = COL_WARN;
    break;
  }
  case WIDGET_RIDE_TIME: {
    const uint32_t mins = st.rideSec / 60u;
    const uint32_t hrs = mins / 60u;
    const uint32_t remMin = mins % 60u;
    snprintf(out, cap, "%02lu:%02lu", (unsigned long)hrs,
             (unsigned long)remMin);
    col = COL_DIM;
    break;
  }
  case WIDGET_SERVICE:
  default: {
    if (st.svcDue) {
      snprintf(out, cap, "SVC DUE!");
      col = COL_ERR;
    } else {
      const uint32_t remTenths = (uint32_t)st.svcRemSec / 360u;
      snprintf(out, cap, "SVC %lu.%lh", (unsigned long)(remTenths / 10u),
               (unsigned long)(remTenths % 10u));
      col = (remTenths <= 20u) ? COL_WARN : COL_OK;
    }
    break;
  }
  }
}

void uiPaintWidget(Tft &tft, uint8_t widgetMode, const StatsView &st) {
  if (!UI_SHOW_WIDGET) {
    return;
  }
  char buf[24];
  uint16_t col = COL_DIM;
  formatWidgetText(widgetMode, st, buf, sizeof(buf), col);
  if (g_widSlot.valid && col == g_lastWidCol &&
      strcmp(buf, g_lastWidText) == 0) {
    return;
  }
  strncpy(g_lastWidText, buf, sizeof(g_lastWidText) - 1);
  g_lastWidText[sizeof(g_lastWidText) - 1] = 0;
  g_lastWidCol = col;

  /* Smooth DejaVu24 looks super crisp for compact telemetry badges */
  const lgfx::IFont *wFont =
      uiFontIsSmooth(g_ui.fontId) ? &fonts::DejaVu24 : &fonts::FreeSansBold12pt7b;
  paintSpriteLabelWithFont(tft, g_widSpr, g_widSlot, wFont,
                           uiFontIsSmooth(g_ui.fontId), buf, "ODO 99999",
                           "SVC DUE!", UI_WIDGET_X, UI_WIDGET_Y,
                           UI_FONT_SIZE_WIDGET, col, true);
}

void uiPaintStatusIcons(Tft &tft, bool svcDue, bool recActive, bool nightActive,
                        bool force) {
  if (force || svcDue != g_lastSvcIcon) {
    g_lastSvcIcon = svcDue;
    uiDrawIconWrench(tft, 118, 294, svcDue ? COL_WARN : COL_BG, COL_BG);
  }
  if (force || recActive != g_lastRecIcon) {
    g_lastRecIcon = recActive;
    uiDrawIconRec(tft, 242, 294, recActive, COL_ERR, COL_BG);
  }
  if (force || nightActive != g_lastNightIcon) {
    g_lastNightIcon = nightActive;
    uiDrawIconMoon(tft, 180, 48, nightActive, COL_ACCENT, COL_BG);
  }
}

bool uiGearOverlapsHb() {
  if (!UI_SHOW_HB || !g_gearSlot.valid) {
    return false;
  }
  const float half = UI_HB_SWEEP_DEG * 0.5f;
  const float deg0 = UI_HB_CENTER_DEG + half;
  const float deg1 = UI_HB_CENTER_DEG - half;
  const int rOut = UI_HB_R_OUT;
  const int rIn =
      (UI_HB_R_OUT > UI_HB_THICKNESS) ? (UI_HB_R_OUT - UI_HB_THICKNESS) : 0;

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
