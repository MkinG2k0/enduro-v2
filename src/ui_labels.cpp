#include "ui_labels.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "smooth_fonts.h"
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
  bool hasVlw;
  bool ready;
};

static LabelSpr g_spdSpr = {};
static LabelSpr g_rpmSpr = {};
static LabelSpr g_gearSpr = {};
static LabelSpr g_widSpr = {};

static void releaseLabelSpr(LabelSpr &ls) {
  if (ls.hasVlw) {
    ls.spr.unloadFont();
    ls.hasVlw = false;
  }
  if (ls.ready) {
    ls.spr.deleteSprite();
    ls.ready = false;
  }
  /* CRITICAL: LovyanGFX setColorDepth(16) returns early when buffer==nullptr
   * without calling deletePalette(). Always clear stale 1-bit palette so
   * 16-bit sprites never misinterpret RGB565 as RGB888 (cyan/blue shift bug). */
  ls.spr.deletePalette();
  ls.w = 0;
  ls.h = 0;
  ls.depth = 0;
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
    tft.setTextColor((uint16_t)color, (uint16_t)COL_BG);
    tft.setTextDatum(vCenter ? middle_center : top_center);
    tft.drawString(text, anchorX, anchorY);
  }

  slot.x = x;
  slot.y = y;
  slot.w = w;
  slot.h = h;
  slot.valid = (w > 0 && h > 0);
}

/* ---- Smooth 8-bit anti-aliased VLW sprite renderer (16-bit RGB565, no palette) ---- */
static bool ensureSmoothSpr(Tft &tft, LabelSpr &ls, const uint8_t *vlwData,
                            const char *sampleMax, const char *sampleAlt,
                            float effScale) {
  if (ls.ready && ls.depth == 16 && ls.hasVlw) {
    return true;
  }
  releaseLabelSpr(ls);

  const float s = (effScale < 0.30f) ? 0.30f : ((effScale > 3.5f) ? 3.5f : effScale);

  /* Load VLW onto sprite, measure exact bounding box, then allocate 16-bit buffer */
  ls.spr.deletePalette();
  ls.spr.setColorDepth(16);
  if (!ls.spr.loadFont(vlwData)) {
    return false;
  }
  ls.hasVlw = true;
  ls.spr.setTextSize(s);

  uint16_t maxW = (uint16_t)ls.spr.textWidth(sampleMax);
  if (sampleAlt != nullptr) {
    const uint16_t altW = (uint16_t)ls.spr.textWidth(sampleAlt);
    if (altW > maxW) {
      maxW = altW;
    }
  }
  maxW = (uint16_t)(maxW + 8);
  uint16_t maxH = (uint16_t)(ls.spr.fontHeight() + 4);
  if (maxW == 0 || maxH == 0 || maxW > UI_SIZE || maxH > UI_SIZE) {
    releaseLabelSpr(ls);
    return false;
  }

  tft.waitDMA();
  if (!ls.spr.createSprite(maxW, maxH)) {
    releaseLabelSpr(ls);
    return false;
  }
  ls.depth = 16;
  ls.w = maxW;
  ls.h = maxH;
  ls.ready = true;
  return true;
}

static void paintSmoothLabel(Tft &tft, LabelSpr &ls, TextSlot &slot,
                             const uint8_t *vlwData, const char *text,
                             const char *sampleMax, const char *sampleAlt,
                             int anchorX, int anchorY, float effScale,
                             uint16_t color, bool vCenter) {
  if (!ensureSmoothSpr(tft, ls, vlwData, sampleMax, sampleAlt, effScale)) {
    paintCentered(tft, slot, text, anchorX, anchorY, 1.0f, color, vCenter);
    return;
  }

  tft.waitDMA();
  /* Explicit RGB565→RGB888 conversion guarantees exact color (white=white, black=black) */
  const uint32_t bg888 = tft.color16to24((uint16_t)COL_BG);
  const uint32_t fg888 = tft.color16to24((uint16_t)color);
  ls.spr.fillSprite(bg888);
  ls.spr.setTextColor(fg888, bg888);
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

/* ---- Classic 1-bit GFXFF sprite renderer (fontId 1..7) ---- */
static bool ensureBitmapSpr(Tft &tft, LabelSpr &ls, const lgfx::IFont *font,
                            const char *sampleMax, const char *sampleAlt,
                            float size) {
  if (ls.ready && ls.depth == 1 && !ls.hasVlw) {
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
  const uint16_t maxH = (uint16_t)(tft.fontHeight() + 4);
  if (maxW == 0 || maxH == 0 || maxW > UI_SIZE || maxH > UI_SIZE) {
    return false;
  }
  tft.waitDMA();
  ls.spr.setColorDepth(1);
  if (!ls.spr.createSprite(maxW, maxH)) {
    return false;
  }
  ls.spr.setFont(font);
  ls.spr.setTextSize(s);
  ls.depth = 1;
  ls.w = maxW;
  ls.h = maxH;
  ls.ready = true;
  return true;
}

static void paintBitmapLabel(Tft &tft, LabelSpr &ls, TextSlot &slot,
                             const lgfx::IFont *font, const char *text,
                             const char *sampleMax, const char *sampleAlt,
                             int anchorX, int anchorY, float size,
                             uint16_t color, bool vCenter) {
  if (g_ui.fontId == 0) {
    paintCentered(tft, slot, text, anchorX, anchorY, size, color, vCenter);
    return;
  }
  if (!ensureBitmapSpr(tft, ls, font, sampleMax, sampleAlt, size)) {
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
  char raw[8];
  char buf[28];
  if (speedKmh < 0) {
    speedKmh = 0;
  }
  if (speedKmh > 999) {
    speedKmh = 999;
  }
  itoa(speedKmh, raw, 10);
  if (g_ui.fmtSpd[0] != 0) {
    uiFormatTemplate(g_ui.fmtSpd, raw, 0, speedKmh, -1, nullptr, g_lastWidText,
                     buf, sizeof(buf));
  } else {
    strncpy(buf, raw, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
  }
  const char *sample = (g_ui.fmtSpd[0] != 0) ? buf : "888";

  const SmoothFontPair *sp = getSmoothFontPair(g_ui.fontId);
  if (sp != nullptr) {
    /* Native 64px VLW: szSpeed=3.05 → ~1.52× (~97px smooth!), szSpeed=2.0 → 1.0× */
    paintSmoothLabel(tft, g_spdSpr, g_spdSlot, sp->largeVlw, buf, sample,
                     "888", UI_SPD_X, UI_SPD_Y, UI_FONT_SIZE_SPEED * 0.50f,
                     COL_TEXT, true);
  } else {
    paintBitmapLabel(tft, g_spdSpr, g_spdSlot, uiFontFace(), buf, sample,
                     "999", UI_SPD_X, UI_SPD_Y, UI_FONT_SIZE_SPEED, COL_TEXT,
                     true);
  }
}

void uiPaintRpmNum(Tft &tft, int rpm) {
  if (!UI_SHOW_RPM) {
    return;
  }
  char raw[12];
  char buf[28];
  itoa(rpm, raw, 10);
  if (g_ui.fmtRpm[0] != 0) {
    uiFormatTemplate(g_ui.fmtRpm, raw, rpm, 0, -1, nullptr, g_lastWidText, buf,
                     sizeof(buf));
  } else {
    strncpy(buf, raw, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
  }
  const char *sample =
      (g_ui.fmtRpm[0] != 0) ? "88888 RPM"
                            : ((UI_RPM_MAX >= 10000) ? "88888" : "8888");

  const SmoothFontPair *sp = getSmoothFontPair(g_ui.fontId);
  if (sp != nullptr) {
    /* Native 24px VLW: szRpm=0.8 → ~1.07× (1:1 crisp anti-aliased!) */
    paintSmoothLabel(tft, g_rpmSpr, g_rpmSlot, sp->smallVlw, buf, sample,
                     buf, UI_RPM_X, UI_RPM_Y, UI_FONT_SIZE_RPM * 1.33f,
                     COL_DIM, false);
  } else {
    paintBitmapLabel(tft, g_rpmSpr, g_rpmSlot, uiFontFace(), buf, sample,
                     buf, UI_RPM_X, UI_RPM_Y, UI_FONT_SIZE_RPM, COL_DIM,
                     false);
  }
}

void uiPaintGear(Tft &tft, int gear) {
  if (!UI_SHOW_GEAR) {
    return;
  }
  char raw[2];
  char gbuf[24];
  uint16_t gcol = COL_OK;
  if (gear < 0 || gear > 6) {
    raw[0] = '-';
    raw[1] = 0;
    gcol = COL_ERR;
  } else if (gear == 0) {
    raw[0] = 'N';
    raw[1] = 0;
    gcol = COL_ACCENT;
  } else {
    raw[0] = (char)('0' + gear);
    raw[1] = 0;
  }
  if (g_ui.fmtGear[0] != 0) {
    uiFormatTemplate(g_ui.fmtGear, raw, 0, 0, gear, nullptr, g_lastWidText,
                     gbuf, sizeof(gbuf));
  } else {
    strncpy(gbuf, raw, sizeof(gbuf) - 1);
    gbuf[sizeof(gbuf) - 1] = 0;
  }

  const SmoothFontPair *sp = getSmoothFontPair(g_ui.fontId);
  if (sp != nullptr) {
    /* Native 64px VLW: szGear=1.8 → 0.90× (~58px razor-sharp!) */
    paintSmoothLabel(tft, g_gearSpr, g_gearSlot, sp->largeVlw, gbuf,
                     g_ui.fmtGear[0] != 0 ? gbuf : "N", "8",
                     UI_GEAR_X, UI_GEAR_Y, UI_FONT_SIZE_GEAR * 0.50f, gcol,
                     false);
  } else {
    paintBitmapLabel(tft, g_gearSpr, g_gearSlot, uiFontFace(), gbuf,
                     g_ui.fmtGear[0] != 0 ? gbuf : "N", "8",
                     UI_GEAR_X, UI_GEAR_Y, UI_FONT_SIZE_GEAR, gcol, false);
  }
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
  char raw[24];
  char buf[28];
  uint16_t col = COL_DIM;
  formatWidgetText(widgetMode, st, raw, sizeof(raw), col);
  if (g_ui.fmtWid[0] != 0) {
    uiFormatTemplate(g_ui.fmtWid, raw, 0, 0, -1, &st, raw, buf, sizeof(buf));
  } else {
    strncpy(buf, raw, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
  }
  if (g_widSlot.valid && col == g_lastWidCol &&
      strcmp(buf, g_lastWidText) == 0) {
    return;
  }
  strncpy(g_lastWidText, buf, sizeof(g_lastWidText) - 1);
  g_lastWidText[sizeof(g_lastWidText) - 1] = 0;
  g_lastWidCol = col;

  /* Always use crisp 8-bit anti-aliased small VLW for telemetry widget! */
  const SmoothFontPair *sp = getSmoothFontPair(g_ui.fontId);
  const uint8_t *wVlw = (sp != nullptr) ? sp->smallVlw : getUiSmoothSmallFont();
  paintSmoothLabel(tft, g_widSpr, g_widSlot, wVlw, buf,
                   g_ui.fmtWid[0] != 0 ? buf : "ODO 88888", "SVC DUE!",
                   UI_WIDGET_X, UI_WIDGET_Y, UI_FONT_SIZE_WIDGET * 1.15f, col,
                   true);
}

void uiPaintStatusIcons(Tft &tft, bool svcDue, bool recActive, bool nightActive,
                        bool force) {
  /* Placed in clean inner pocket (r ~ 94..109px), well inside spdArc (rIn=132)
   * and clear of RPM, Speed, Gear, Widget, and High-Beam arc.
   * On full redraw (force), skip clearing boxes for inactive icons so custom
   * small-radius arcs are never overwritten. */
  if (svcDue != g_lastSvcIcon || (force && svcDue)) {
    g_lastSvcIcon = svcDue;
    uiDrawIconWrench(tft, 122, 272, svcDue ? COL_WARN : COL_BG, COL_BG);
  }
  if (nightActive != g_lastNightIcon || (force && nightActive)) {
    g_lastNightIcon = nightActive;
    uiDrawIconMoon(tft, 238, 272, nightActive, COL_ACCENT, COL_BG);
  }
  if (recActive != g_lastRecIcon || (force && recActive)) {
    g_lastRecIcon = recActive;
    uiDrawIconRec(tft, 238, 106, recActive, COL_ERR, COL_BG);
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
