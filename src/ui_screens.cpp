#include "ui_screens.h"

#include <stdio.h>

#include "ui_colors.h"
#include "ui_icons.h"

static uint32_t g_lastTripDrawMs = 0;
static uint32_t g_lastDiagDrawMs = 0;

static void drawHeader(Tft &tft, const char *title, uint16_t accent) {
  tft.fillScreen(COL_BG);
  tft.drawCircle(UI_CX, UI_CY, UI_RING_R, COL_RING);
  tft.setFont(&fonts::DejaVu24);
  tft.setTextSize(0.85f);
  tft.setTextColor(accent, COL_BG);
  tft.setTextDatum(middle_center);
  tft.drawString(title, UI_CX, 44);
  tft.drawFastHLine(72, 64, 216, COL_TRACK);
}

static void drawRow(Tft &tft, int y, const char *label, const char *val,
                    uint16_t valCol) {
  tft.fillRect(54, y - 13, 252, 26, COL_BG);
  tft.setFont(&fonts::FreeSans12pt7b);
  tft.setTextSize(0.75f);
  tft.setTextColor(COL_DIM, COL_BG);
  tft.setTextDatum(middle_left);
  tft.drawString(label, 60, y);

  tft.setFont(&fonts::DejaVu24);
  tft.setTextSize(0.82f);
  tft.setTextColor(valCol, COL_BG);
  tft.setTextDatum(middle_right);
  tft.drawString(val, 300, y);
}

void uiScreenTripDraw(Tft &tft, const ClusterSnapshot &s, bool force) {
  const uint32_t now = millis();
  if (!force && (now - g_lastTripDrawMs) < 250) {
    return;
  }
  g_lastTripDrawMs = now;

  if (force) {
    drawHeader(tft, "TRIP", COL_ACCENT);
    tft.setFont(&fonts::Font0);
    tft.setTextSize(1.0f);
    tft.setTextColor(COL_DIM, COL_BG);
    tft.setTextDatum(middle_center);
    tft.drawString("B1:SCREEN   B2 HOLD:RESET", UI_CX, 326);
  }

  char buf[28];
  const StatsView &st = s.stats;

  /* 1. Engine hours */
  const uint32_t hTenths = st.engineSec / 360u;
  snprintf(buf, sizeof(buf), "%lu.%lu h", (unsigned long)(hTenths / 10u),
           (unsigned long)(hTenths % 10u));
  drawRow(tft, 88, "HOURS", buf, st.svcDue ? COL_WARN : COL_TEXT);

  /* 2. Service countdown */
  if (st.svcDue) {
    snprintf(buf, sizeof(buf), "DUE!");
    drawRow(tft, 118, "SERVICE", buf, COL_ERR);
  } else {
    const uint32_t remT = (uint32_t)st.svcRemSec / 360u;
    snprintf(buf, sizeof(buf), "%lu.%lu h", (unsigned long)(remT / 10u),
             (unsigned long)(remT % 10u));
    drawRow(tft, 118, "SERVICE", buf, (remT <= 20u) ? COL_WARN : COL_OK);
  }

  /* 3. ODO */
  snprintf(buf, sizeof(buf), "%lu km", (unsigned long)(st.odoMeters / 1000u));
  drawRow(tft, 148, "ODO", buf, COL_TEXT);

  /* 4. Trip A */
  const uint32_t ta = st.tripAMeters / 100u;
  snprintf(buf, sizeof(buf), "%lu.%lu km", (unsigned long)(ta / 10u),
           (unsigned long)(ta % 10u));
  drawRow(tft, 178, "TRIP A", buf, COL_ACCENT);

  /* 5. Trip B */
  const uint32_t tb = st.tripBMeters / 100u;
  snprintf(buf, sizeof(buf), "%lu.%lu km", (unsigned long)(tb / 10u),
           (unsigned long)(tb % 10u));
  drawRow(tft, 208, "TRIP B", buf, COL_ACCENT);

  /* 6. Max speed & Max RPM */
  snprintf(buf, sizeof(buf), "%u / %u", (unsigned)st.maxSpeedKmh,
           (unsigned)st.maxRpm);
  drawRow(tft, 238, "MAX S/R", buf, COL_WARN);

  /* 7. Ride time & Avg speed */
  const uint32_t mins = st.rideSec / 60u;
  snprintf(buf, sizeof(buf), "%02lu:%02lu  %u", (unsigned long)(mins / 60u),
           (unsigned long)(mins % 60u), (unsigned)st.avgSpeedKmh);
  drawRow(tft, 268, "TIME/AVG", buf, COL_DIM);

  /* 8. Status line (REC / Night) */
  uiDrawIconRec(tft, 146, 300, s.recActive, COL_ERR, COL_BG);
  uiDrawIconMoon(tft, 214, 300, s.nightActive, COL_ACCENT, COL_BG);
}

void uiScreenDiagDraw(Tft &tft, const ClusterSnapshot &s, bool force) {
  const uint32_t now = millis();
  if (!force && (now - g_lastDiagDrawMs) < 120) {
    return;
  }
  g_lastDiagDrawMs = now;

  if (force) {
    drawHeader(tft, "DIAG", COL_WARN);
    tft.setFont(&fonts::Font0);
    tft.setTextSize(1.0f);
    tft.setTextColor(COL_DIM, COL_BG);
    tft.setTextDatum(middle_center);
    tft.drawString("B1:SCREEN   B2:REC TOGGLE", UI_CX, 326);
  }

  char buf[36];

  /* RPM live Hz + total pulses */
  snprintf(buf, sizeof(buf), "%d  %.1fHz", s.rpm, s.rpmHz);
  drawRow(tft, 88, "RPM GP0", buf, (s.rpmPulses > 0) ? COL_OK : COL_DIM);

  /* Speed live Hz + total pulses */
  snprintf(buf, sizeof(buf), "%d  %.1fHz", s.speed, s.spdHz);
  drawRow(tft, 118, "SPD GP1", buf, (s.spdPulses > 0) ? COL_OK : COL_DIM);

  /* Pulse counters */
  snprintf(buf, sizeof(buf), "R:%lu S:%lu", (unsigned long)(s.rpmPulses % 100000u),
           (unsigned long)(s.spdPulses % 100000u));
  drawRow(tft, 148, "PULSES", buf, COL_TEXT);

  /* Gear GPIO pills: N 1 2 3 4 5 6 (GP8, GP2..GP7) */
  static const char *kGearLbl[7] = {"N", "1", "2", "3", "4", "5", "6"};
  const int pillW = 32;
  const int pillGap = 4;
  const int startX = UI_CX - (7 * pillW + 6 * pillGap) / 2;
  const int pillY = 172;
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextSize(0.75f);
  tft.setTextDatum(middle_center);
  for (uint8_t i = 0; i < 7; i++) {
    const bool active = ((s.gearMask >> i) & 1u) != 0;
    const int px = startX + i * (pillW + pillGap);
    const uint16_t fill = active ? (i == 0 ? COL_ACCENT : COL_OK) : COL_TRACK;
    const uint16_t txt = active ? COL_BG : COL_DIM;
    tft.fillRoundRect(px, pillY, pillW, 28, 5, fill);
    tft.setTextColor(txt, fill);
    tft.drawString(kGearLbl[i], px + pillW / 2, pillY + 14);
  }

  /* High beam & Buttons */
  snprintf(buf, sizeof(buf), "HB:%d B1:%d B2:%d", s.hb ? 1 : 0,
           (s.btnMask & 1u) ? 1 : 0, (s.btnMask & 2u) ? 1 : 0);
  drawRow(tft, 224, "IN GP9-11", buf, s.hb ? COL_HB : COL_TEXT);

  /* Source mode */
  snprintf(buf, sizeof(buf), "%s %s %s", s.bikeConnected ? "BIKE" : "-",
           s.usbConnected ? "USB" : "-", s.demoMode ? "DEMO" : "PROD");
  drawRow(tft, 254, "SOURCE", buf, s.bikeConnected ? COL_OK : COL_ACCENT);

  /* LittleFS & Blackbox */
  snprintf(buf, sizeof(buf), "%s %uF %luK", s.recActive ? "REC" : "IDLE",
           (unsigned)s.logFiles, (unsigned long)s.fsFreeKB);
  drawRow(tft, 284, "FLASH", buf, s.recActive ? COL_ERR : COL_DIM);
}
