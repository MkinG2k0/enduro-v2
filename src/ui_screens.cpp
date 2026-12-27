#include "ui_screens.h"

#include <stdio.h>
#include <string.h>

#include "smooth_fonts.h"
#include "ui_colors.h"
#include "ui_icons.h"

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
static constexpr uint16_t kValSprW = 156;
static constexpr uint16_t kValSprH = 26;
static constexpr int16_t kValSprX = 148;

static void ensureValSpr(Tft &tft) {
  if (g_valSprReady) {
    return;
  }
  tft.waitDMA();
  g_valSpr.deletePalette();
  g_valSpr.setColorDepth(16);
  if (g_valSpr.createSprite(kValSprW, kValSprH)) {
    g_valSpr.loadFont(getUiSmoothSmallFont());
    g_valSpr.setTextSize(0.85f);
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

static void drawHeader(Tft &tft, const char *title, uint16_t accent,
                       const char *hint) {
  tft.fillScreen(COL_BG);
  tft.drawCircle(UI_CX, UI_CY, UI_RING_R, COL_RING);

  tft.loadFont(getUiSmoothSmallFont());
  tft.setTextSize(1.05f);
  tft.setTextColor((uint16_t)accent, (uint16_t)COL_BG);
  tft.setTextDatum(middle_center);
  tft.drawString(title, UI_CX, 44);
  tft.unloadFont();

  tft.drawFastHLine(72, 64, 216, COL_TRACK);

  tft.setFont(&fonts::Font0);
  tft.setTextSize(1.0f);
  tft.setTextColor((uint16_t)COL_DIM, (uint16_t)COL_BG);
  tft.setTextDatum(middle_center);
  tft.drawString(hint, UI_CX, 326);
}

static void drawStaticLabel(Tft &tft, int y, const char *label) {
  tft.loadFont(getUiSmoothSmallFont());
  tft.setTextSize(0.76f);
  tft.setTextColor((uint16_t)COL_DIM, (uint16_t)COL_BG);
  tft.setTextDatum(middle_left);
  tft.drawString(label, 58, y);
  tft.unloadFont();
}

static void drawRowValue(Tft &tft, RowCache &cache, int y, const char *val,
                         uint16_t valCol, bool force) {
  if (!force && cache.valid && cache.col == valCol &&
      strcmp(cache.text, val) == 0) {
    return;
  }
  strncpy(cache.text, val, sizeof(cache.text) - 1);
  cache.text[sizeof(cache.text) - 1] = 0;
  cache.col = valCol;
  cache.valid = true;

  ensureValSpr(tft);
  if (g_valSprReady) {
    tft.waitDMA();
    const uint32_t bg888 = tft.color16to24((uint16_t)COL_BG);
    const uint32_t fg888 = tft.color16to24((uint16_t)valCol);
    g_valSpr.fillSprite(bg888);
    g_valSpr.setTextColor(fg888, bg888);
    g_valSpr.setTextDatum(middle_right);
    g_valSpr.drawString(val, kValSprW - 4, kValSprH / 2);
    g_valSpr.pushSprite(&tft, kValSprX, y - (int)(kValSprH / 2));
  } else {
    tft.fillRect(kValSprX, y - 13, kValSprW, 26, COL_BG);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextSize(0.8f);
    tft.setTextColor((uint16_t)valCol, (uint16_t)COL_BG);
    tft.setTextDatum(middle_right);
    tft.drawString(val, kValSprX + kValSprW - 4, y);
  }
}

void uiScreenTripDraw(Tft &tft, const ClusterSnapshot &s, bool force) {
  const uint32_t now = millis();
  if (!force && (now - g_lastTripDrawMs) < 250) {
    return;
  }
  g_lastTripDrawMs = now;

  static const char *kLabels[7] = {"HOURS",   "SERVICE", "ODO",     "TRIP A",
                                   "TRIP B",  "MAX S/R", "TIME/AVG"};
  static const int kYs[7] = {88, 118, 148, 178, 208, 238, 268};

  if (force) {
    clearCaches();
    drawHeader(tft, "TRIP", COL_ACCENT, "B1:SCREEN   B2 HOLD:RESET");
    for (uint8_t i = 0; i < 7; i++) {
      drawStaticLabel(tft, kYs[i], kLabels[i]);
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
  drawRowValue(tft, g_tripCache[0], kYs[0], buf,
               st.svcDue ? COL_WARN : COL_TEXT, force);

  /* 1. Service countdown */
  if (st.svcDue) {
    drawRowValue(tft, g_tripCache[1], kYs[1], "DUE!", COL_ERR, force);
  } else {
    const uint32_t remT = (uint32_t)st.svcRemSec / 360u;
    snprintf(buf, sizeof(buf), "%lu.%lu h", (unsigned long)(remT / 10u),
             (unsigned long)(remT % 10u));
    drawRowValue(tft, g_tripCache[1], kYs[1], buf,
                 (remT <= 20u) ? COL_WARN : COL_OK, force);
  }

  /* 2. ODO */
  snprintf(buf, sizeof(buf), "%lu km", (unsigned long)(st.odoMeters / 1000u));
  drawRowValue(tft, g_tripCache[2], kYs[2], buf, COL_TEXT, force);

  /* 3. Trip A */
  const uint32_t ta = st.tripAMeters / 100u;
  snprintf(buf, sizeof(buf), "%lu.%lu km", (unsigned long)(ta / 10u),
           (unsigned long)(ta % 10u));
  drawRowValue(tft, g_tripCache[3], kYs[3], buf, COL_ACCENT, force);

  /* 4. Trip B */
  const uint32_t tb = st.tripBMeters / 100u;
  snprintf(buf, sizeof(buf), "%lu.%lu km", (unsigned long)(tb / 10u),
           (unsigned long)(tb % 10u));
  drawRowValue(tft, g_tripCache[4], kYs[4], buf, COL_ACCENT, force);

  /* 5. Max speed & Max RPM */
  snprintf(buf, sizeof(buf), "%u / %u", (unsigned)st.maxSpeedKmh,
           (unsigned)st.maxRpm);
  drawRowValue(tft, g_tripCache[5], kYs[5], buf, COL_WARN, force);

  /* 6. Ride time & Avg speed */
  const uint32_t mins = st.rideSec / 60u;
  snprintf(buf, sizeof(buf), "%02lu:%02lu  %u", (unsigned long)(mins / 60u),
           (unsigned long)(mins % 60u), (unsigned)st.avgSpeedKmh);
  drawRowValue(tft, g_tripCache[6], kYs[6], buf, COL_DIM, force);

  /* Status icons — redraw only on change */
  if (force || s.recActive != g_lastTripRec) {
    g_lastTripRec = s.recActive;
    uiDrawIconRec(tft, 146, 300, s.recActive, COL_ERR, COL_BG);
  }
  if (force || s.nightActive != g_lastTripNight) {
    g_lastTripNight = s.nightActive;
    uiDrawIconMoon(tft, 214, 300, s.nightActive, COL_ACCENT, COL_BG);
  }
}

void uiScreenDiagDraw(Tft &tft, const ClusterSnapshot &s, bool force) {
  const uint32_t now = millis();
  if (!force && (now - g_lastDiagDrawMs) < 120) {
    return;
  }
  g_lastDiagDrawMs = now;

  static const char *kLabels[6] = {"RPM GP0", "SPD GP1", "PULSES",
                                   "IN GP9-11", "SOURCE", "FLASH"};
  static const int kYs[6] = {88, 118, 148, 224, 254, 284};

  if (force) {
    clearCaches();
    drawHeader(tft, "DIAG", COL_WARN, "B1:SCREEN   B2:REC TOGGLE");
    for (uint8_t i = 0; i < 6; i++) {
      drawStaticLabel(tft, kYs[i], kLabels[i]);
    }
  }

  char buf[36];

  /* 0. RPM live Hz */
  snprintf(buf, sizeof(buf), "%d  %.1fHz", s.rpm, s.rpmHz);
  drawRowValue(tft, g_diagCache[0], kYs[0], buf,
               (s.rpmPulses > 0) ? COL_OK : COL_DIM, force);

  /* 1. Speed live Hz */
  snprintf(buf, sizeof(buf), "%d  %.1fHz", s.speed, s.spdHz);
  drawRowValue(tft, g_diagCache[1], kYs[1], buf,
               (s.spdPulses > 0) ? COL_OK : COL_DIM, force);

  /* 2. Pulse counters */
  snprintf(buf, sizeof(buf), "R:%lu S:%lu",
           (unsigned long)(s.rpmPulses % 100000u),
           (unsigned long)(s.spdPulses % 100000u));
  drawRowValue(tft, g_diagCache[2], kYs[2], buf, COL_TEXT, force);

  /* Gear GPIO pills: redraw ONLY changed pills */
  if (force || s.gearMask != g_lastGearMask) {
    static const char *kGearLbl[7] = {"N", "1", "2", "3", "4", "5", "6"};
    const int pillW = 32;
    const int pillGap = 4;
    const int startX = UI_CX - (7 * pillW + 6 * pillGap) / 2;
    const int pillY = 172;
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
      const uint16_t fill = active ? (i == 0 ? COL_ACCENT : COL_OK) : COL_TRACK;
      const uint16_t txt = active ? COL_BG : COL_DIM;
      tft.fillRoundRect(px, pillY, pillW, 28, 5, fill);
      tft.setTextColor((uint16_t)txt, (uint16_t)fill);
      tft.drawString(kGearLbl[i], px + pillW / 2, pillY + 14);
    }
    tft.unloadFont();
    g_lastGearMask = s.gearMask;
  }

  /* 3. High beam & Buttons */
  snprintf(buf, sizeof(buf), "HB:%d B1:%d B2:%d", s.hb ? 1 : 0,
           (s.btnMask & 1u) ? 1 : 0, (s.btnMask & 2u) ? 1 : 0);
  drawRowValue(tft, g_diagCache[3], kYs[3], buf, s.hb ? COL_HB : COL_TEXT,
               force);

  /* 4. Source mode */
  snprintf(buf, sizeof(buf), "%s %s %s", s.bikeConnected ? "BIKE" : "-",
           s.usbConnected ? "USB" : "-", s.demoMode ? "DEMO" : "PROD");
  drawRowValue(tft, g_diagCache[4], kYs[4], buf,
               s.bikeConnected ? COL_OK : COL_ACCENT, force);

  /* 5. LittleFS & Blackbox */
  snprintf(buf, sizeof(buf), "%s %uF %luK", s.recActive ? "REC" : "IDLE",
           (unsigned)s.logFiles, (unsigned long)s.fsFreeKB);
  drawRowValue(tft, g_diagCache[5], kYs[5], buf, s.recActive ? COL_ERR : COL_DIM,
               force);
}
