#include "ui_screens.h"

#include <stdio.h>
#include <string.h>

#include "smooth_fonts.h"
#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_config.h"
#include "ui_icons.h"
#include "ui_themes.h"

static constexpr uint8_t kMaxRows = 8;

struct RowCache {
  char text[28];
  uint16_t col;
  bool valid;
};

static RowCache g_tripCache[kMaxRows] = {};
static RowCache g_diagCache[kMaxRows] = {};
static uint8_t g_lastGearMask = 0xFF;
static bool g_lastTripRec = false;
static bool g_lastTripNight = false;
static uint32_t g_lastTripDrawMs = 0;
static uint32_t g_lastDiagDrawMs = 0;

/* Single reusable 16-bit off-screen sprite for atomic, zero-flicker row values */
static LGFX_Sprite g_valSpr;
static bool g_valSprReady = false;
static constexpr uint16_t kValSprW = 148;
static constexpr uint16_t kValSprH = 22;
static constexpr int16_t kValSprX = 152;

static void ensureValSpr(Tft &tft) {
  if (g_valSprReady) {
    return;
  }
  tft.waitDMA();
  g_valSpr.deletePalette();
  g_valSpr.setColorDepth(16);
  if (g_valSpr.createSprite(kValSprW, kValSprH)) {
    g_valSpr.loadFont(getUiSmoothSmallFont());
    g_valSpr.setTextSize(0.82f);
    g_valSprReady = true;
  }
}

static void clearCaches() {
  for (uint8_t i = 0; i < kMaxRows; i++) {
    g_tripCache[i].valid = false;
    g_tripCache[i].text[0] = 0;
    g_diagCache[i].valid = false;
    g_diagCache[i].text[0] = 0;
  }
  g_lastGearMask = 0xFF;
}

static void drawHeader(Tft &tft, const ThemeStyle &th, const char *title,
                       uint16_t accent, const char *hint) {
  const bool themed = (UI_THEME_ID != THEME_CLASSIC);
  tft.fillScreen(th.bg);

  if (themed) {
    uiThemeDrawBezelDecor(tft, UI_THEME_ID);
    if (!th.bezelTicks && !th.splitBars && UI_THEME_ID != THEME_PIXEL_RETRO &&
        UI_THEME_ID != THEME_NOTHING_GLYPH) {
      tft.drawCircle(UI_CX, UI_CY, UI_RING_R, th.ring);
      arcFillSpanAt(tft, 174, 170, 128.0f, 52.0f, accent);
    }

    if (th.solidHeaderBar) {
      /* Rally Horizon bold orange/accent pill bar */
      tft.fillRoundRect(114, 28, 132, 30, 8, accent);
      tft.loadFont(getUiSmoothSmallFont());
      tft.setTextSize(0.95f);
      tft.setTextColor((uint16_t)th.bg, (uint16_t)accent);
      tft.setTextDatum(middle_center);
      tft.drawString(title, UI_CX, 43);
      tft.unloadFont();
      tft.drawFastHLine(62, 65, 236, th.border);
    } else if (th.headerPill) {
      /* Dark/tinted capsule or sharp pixel header */
      const uint8_t r = (th.cardRadius > 14) ? 14 : th.cardRadius;
      if (r == 0) {
        tft.fillRect(116, 28, 128, 30, th.surface);
        tft.drawRect(116, 28, 128, 30, th.border);
      } else {
        tft.fillRoundRect(116, 28, 128, 30, r, th.surface);
        tft.drawRoundRect(116, 28, 128, 30, r, th.border);
      }
      tft.loadFont(getUiSmoothSmallFont());
      tft.setTextSize(0.95f);
      tft.setTextColor((uint16_t)accent, (uint16_t)th.surface);
      tft.setTextDatum(middle_center);
      tft.drawString(title, UI_CX, 43);
      tft.unloadFont();
    }
  } else {
    tft.drawCircle(UI_CX, UI_CY, UI_RING_R, th.ring);
    tft.loadFont(getUiSmoothSmallFont());
    tft.setTextSize(1.05f);
    tft.setTextColor((uint16_t)accent, (uint16_t)th.bg);
    tft.setTextDatum(middle_center);
    tft.drawString(title, UI_CX, 44);
    tft.unloadFont();
    tft.drawFastHLine(72, 64, 216, th.track);
  }

  tft.setFont(&fonts::Font0);
  tft.setTextSize(1.0f);
  tft.setTextColor((uint16_t)th.dim, (uint16_t)th.bg);
  tft.setTextDatum(middle_center);
  tft.drawString(hint, UI_CX, 330);
}

static void drawRowBackdrop(Tft &tft, const ThemeStyle &th, int y,
                            const char *label) {
  const bool themed = (UI_THEME_ID != THEME_CLASSIC);
  const uint16_t rowBg = themed ? th.surface : th.bg;
  if (themed) {
    const uint8_t r = (th.cardRadius > 12) ? 12 : th.cardRadius;
    if (r == 0) {
      tft.fillRect(52, y - 13, 256, 26, th.surface);
      tft.drawRect(52, y - 13, 256, 26, th.border);
    } else {
      tft.fillRoundRect(52, y - 13, 256, 26, r, th.surface);
      if (UI_THEME_ID == THEME_TACTICAL_PILL || UI_THEME_ID == THEME_NEON_SPLIT ||
          UI_THEME_ID == THEME_NOTHING_GLYPH) {
        tft.drawRoundRect(52, y - 13, 256, 26, r, th.border);
      }
    }
  }
  tft.loadFont(getUiSmoothSmallFont());
  tft.setTextSize(0.74f);
  tft.setTextColor((uint16_t)th.dim, (uint16_t)rowBg);
  tft.setTextDatum(middle_left);
  tft.drawString(label, themed ? 64 : 58, y);
  tft.unloadFont();
}

static void drawRowValue(Tft &tft, const ThemeStyle &th, RowCache &cache, int y,
                         const char *val, uint16_t valCol, bool force) {
  if (!force && cache.valid && cache.col == valCol &&
      strcmp(cache.text, val) == 0) {
    return;
  }
  strncpy(cache.text, val, sizeof(cache.text) - 1);
  cache.text[sizeof(cache.text) - 1] = 0;
  cache.col = valCol;
  cache.valid = true;

  const bool themed = (UI_THEME_ID != THEME_CLASSIC);
  const uint16_t rowBg = themed ? th.surface : th.bg;
  const int16_t sx = themed ? 150 : kValSprX;

  ensureValSpr(tft);
  if (g_valSprReady) {
    tft.waitDMA();
    const uint32_t bg888 = tft.color16to24(rowBg);
    const uint32_t fg888 = tft.color16to24(valCol);
    g_valSpr.fillSprite(bg888);
    g_valSpr.setTextColor(fg888, bg888);
    g_valSpr.setTextDatum(middle_right);
    g_valSpr.drawString(val, kValSprW - 4, kValSprH / 2);
    g_valSpr.pushSprite(&tft, sx, y - (int)(kValSprH / 2));
  } else {
    tft.fillRect(sx, y - 11, kValSprW, 22, rowBg);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextSize(0.78f);
    tft.setTextColor((uint16_t)valCol, (uint16_t)rowBg);
    tft.setTextDatum(middle_right);
    tft.drawString(val, sx + kValSprW - 4, y);
  }
}

void uiScreenTripDraw(Tft &tft, const ClusterSnapshot &s, bool force) {
  const uint32_t now = millis();
  if (!force && (now - g_lastTripDrawMs) < 250) {
    return;
  }
  g_lastTripDrawMs = now;

  const ThemeStyle th = uiThemeStyle(UI_THEME_ID);
  static const char *kLabels[7] = {"HOURS",   "SERVICE", "ODO",     "TRIP A",
                                   "TRIP B",  "MAX S/R", "TIME/AVG"};
  static const int kYs[7] = {86, 116, 146, 176, 206, 236, 266};

  if (force) {
    clearCaches();
    drawHeader(tft, th, "TRIP", th.accent, "B1:SCREEN   B2 HOLD:RESET");
    for (uint8_t i = 0; i < 7; i++) {
      drawRowBackdrop(tft, th, kYs[i], kLabels[i]);
    }
    g_lastTripRec = !s.recActive;
    g_lastTripNight = !s.nightActive;
  }

  char buf[28];
  const StatsView &st = s.stats;

  /* 0. Engine hours */
  const uint32_t hTenths = st.engineSec / 360u;
  snprintf(buf, sizeof(buf), "%lu.%lu h", (unsigned long)(hTenths / 10u),
           (unsigned long)(hTenths % 10u));
  drawRowValue(tft, th, g_tripCache[0], kYs[0], buf,
               st.svcDue ? th.warn : th.text, force);

  /* 1. Service countdown */
  if (st.svcDue) {
    drawRowValue(tft, th, g_tripCache[1], kYs[1], "DUE!", th.err, force);
  } else {
    const uint32_t remT = (uint32_t)st.svcRemSec / 360u;
    snprintf(buf, sizeof(buf), "%lu.%lu h", (unsigned long)(remT / 10u),
             (unsigned long)(remT % 10u));
    drawRowValue(tft, th, g_tripCache[1], kYs[1], buf,
                 (remT <= 20u) ? th.warn : th.ok, force);
  }

  /* 2. ODO */
  snprintf(buf, sizeof(buf), "%lu km", (unsigned long)(st.odoMeters / 1000u));
  drawRowValue(tft, th, g_tripCache[2], kYs[2], buf, th.text, force);

  /* 3. Trip A */
  const uint32_t ta = st.tripAMeters / 100u;
  snprintf(buf, sizeof(buf), "%lu.%lu km", (unsigned long)(ta / 10u),
           (unsigned long)(ta % 10u));
  drawRowValue(tft, th, g_tripCache[3], kYs[3], buf, th.accent, force);

  /* 4. Trip B */
  const uint32_t tb = st.tripBMeters / 100u;
  snprintf(buf, sizeof(buf), "%lu.%lu km", (unsigned long)(tb / 10u),
           (unsigned long)(tb % 10u));
  drawRowValue(tft, th, g_tripCache[4], kYs[4], buf, th.accent, force);

  /* 5. Max speed & Max RPM */
  snprintf(buf, sizeof(buf), "%u / %u", (unsigned)st.maxSpeedKmh,
           (unsigned)st.maxRpm);
  drawRowValue(tft, th, g_tripCache[5], kYs[5], buf, th.warn, force);

  /* 6. Ride time & Avg speed */
  const uint32_t mins = st.rideSec / 60u;
  snprintf(buf, sizeof(buf), "%02lu:%02lu  %u", (unsigned long)(mins / 60u),
           (unsigned long)(mins % 60u), (unsigned)st.avgSpeedKmh);
  drawRowValue(tft, th, g_tripCache[6], kYs[6], buf, th.dim, force);

  /* Status icons — redraw only on change */
  const bool themed = (UI_THEME_ID != THEME_CLASSIC);
  if (force || s.recActive != g_lastTripRec) {
    g_lastTripRec = s.recActive;
    if (themed) {
      const uint16_t pbg = s.recActive ? th.surfaceAlt : th.bg;
      tft.fillCircle(146, 302, 12, pbg);
      uiDrawIconRec(tft, 146, 302, s.recActive, th.err, pbg);
    } else {
      uiDrawIconRec(tft, 146, 302, s.recActive, th.err, th.bg);
    }
  }
  if (force || s.nightActive != g_lastTripNight) {
    g_lastTripNight = s.nightActive;
    if (themed) {
      const uint16_t pbg = s.nightActive ? th.surfaceAlt : th.bg;
      tft.fillCircle(214, 302, 12, pbg);
      uiDrawIconMoon(tft, 214, 302, s.nightActive, th.accent, pbg);
    } else {
      uiDrawIconMoon(tft, 214, 302, s.nightActive, th.accent, th.bg);
    }
  }
}

void uiScreenDiagDraw(Tft &tft, const ClusterSnapshot &s, bool force) {
  const uint32_t now = millis();
  if (!force && (now - g_lastDiagDrawMs) < 120) {
    return;
  }
  g_lastDiagDrawMs = now;

  const ThemeStyle th = uiThemeStyle(UI_THEME_ID);
  static const char *kLabels[6] = {"RPM GP0", "SPD GP1", "PULSES",
                                   "IN GP9-11", "SOURCE", "FLASH"};
  static const int kYs[6] = {86, 116, 146, 224, 254, 284};

  if (force) {
    clearCaches();
    const uint16_t hdrAccent =
        (UI_THEME_ID == THEME_CLASSIC) ? th.warn : th.accent;
    drawHeader(tft, th, "DIAG", hdrAccent, "B1:SCREEN   B2:REC TOGGLE");
    for (uint8_t i = 0; i < 6; i++) {
      drawRowBackdrop(tft, th, kYs[i], kLabels[i]);
    }
  }

  char buf[36];

  /* 0. RPM live Hz */
  snprintf(buf, sizeof(buf), "%d  %.1fHz", s.rpm, s.rpmHz);
  drawRowValue(tft, th, g_diagCache[0], kYs[0], buf,
               (s.rpmPulses > 0) ? th.ok : th.dim, force);

  /* 1. Speed live Hz */
  snprintf(buf, sizeof(buf), "%d  %.1fHz", s.speed, s.spdHz);
  drawRowValue(tft, th, g_diagCache[1], kYs[1], buf,
               (s.spdPulses > 0) ? th.ok : th.dim, force);

  /* 2. Pulse counters */
  snprintf(buf, sizeof(buf), "R:%lu S:%lu",
           (unsigned long)(s.rpmPulses % 100000u),
           (unsigned long)(s.spdPulses % 100000u));
  drawRowValue(tft, th, g_diagCache[2], kYs[2], buf, th.text, force);

  /* Gear GPIO pills: redraw ONLY changed pills */
  if (force || s.gearMask != g_lastGearMask) {
    static const char *kGearLbl[7] = {"N", "1", "2", "3", "4", "5", "6"};
    const int pillW = 32;
    const int pillGap = 4;
    const int startX = UI_CX - (7 * pillW + 6 * pillGap) / 2;
    const int pillY = 171;
    const uint8_t pillR =
        (th.cardRadius == 0) ? 0
                             : ((th.cardRadius > 14) ? 14 : ((th.cardRadius < 5) ? 5 : th.cardRadius));
    const bool themed = (UI_THEME_ID != THEME_CLASSIC);

    tft.loadFont(getUiSmoothSmallFont());
    tft.setTextSize(0.85f);
    tft.setTextDatum(middle_center);
    for (uint8_t i = 0; i < 7; i++) {
      const bool active = ((s.gearMask >> i) & 1u) != 0;
      const bool prevActive = ((g_lastGearMask >> i) & 1u) != 0;
      if (!force && active == prevActive) {
        continue;
      }
      const int px = startX + i * (pillW + pillGap);
      const uint16_t inactiveFill = themed ? th.surface : th.track;
      const uint16_t fill =
          active ? (i == 0 ? th.accent : th.ok) : inactiveFill;
      const uint16_t txt = active ? th.bg : th.dim;
      tft.fillRoundRect(px, pillY, pillW, 28, pillR, fill);
      if (themed && !active) {
        tft.drawRoundRect(px, pillY, pillW, 28, pillR, th.border);
      }
      tft.setTextColor((uint16_t)txt, (uint16_t)fill);
      tft.drawString(kGearLbl[i], px + pillW / 2, pillY + 14);
    }
    tft.unloadFont();
    g_lastGearMask = s.gearMask;
  }

  /* 3. High beam & Buttons */
  snprintf(buf, sizeof(buf), "HB:%d B1:%d B2:%d", s.hb ? 1 : 0,
           (s.btnMask & 1u) ? 1 : 0, (s.btnMask & 2u) ? 1 : 0);
  drawRowValue(tft, th, g_diagCache[3], kYs[3], buf, s.hb ? th.hb : th.text,
               force);

  /* 4. Source mode */
  snprintf(buf, sizeof(buf), "%s %s %s", s.bikeConnected ? "BIKE" : "-",
           s.usbConnected ? "USB" : "-", s.demoMode ? "DEMO" : "PROD");
  drawRowValue(tft, th, g_diagCache[4], kYs[4], buf,
               s.bikeConnected ? th.ok : th.accent, force);

  /* 5. LittleFS & Blackbox */
  snprintf(buf, sizeof(buf), "%s %uF %luK", s.recActive ? "REC" : "IDLE",
           (unsigned)s.logFiles, (unsigned long)s.fsFreeKB);
  drawRowValue(tft, th, g_diagCache[5], kYs[5], buf,
               s.recActive ? th.err : th.dim, force);
}
