#include "ui.h"

#include <math.h>

#include "boot_logo.h"
#include "ui_colors.h"
#include "ui_icons.h"

static constexpr float kPi = 3.14159265358979323846f;

void uiDrawBootLogoOnly(Tft &tft) {
  const BootLogoRam &logo = bootLogoGet();
  if (logo.valid && logo.fmt == LOGO_FMT_JPG && logo.len > 0) {
    const int cy = (logo.h > 210) ? UI_CY : 146;
    tft.drawJpg(logo.data, logo.len, UI_CX, cy, 0, 0, 0, 0, 1.0f, 1.0f,
                lgfx::datum_t::middle_center);
  } else if (logo.valid && logo.fmt == LOGO_FMT_MONO && logo.w > 0 &&
             logo.h > 0) {
    const int16_t x0 = (int16_t)(UI_CX - (int)logo.w / 2);
    const int16_t y0 = (int16_t)(146 - (int)logo.h / 2);
    const uint16_t col = logo.color565 ? logo.color565 : COL_TEXT;
    tft.drawBitmap(x0, y0, logo.data, logo.w, logo.h, col, COL_BG);
  } else {
    uiDrawDefaultBootLogo(tft, UI_CX, 140, COL_TEXT, COL_ACCENT, COL_BG);
  }
}

static void sweepFrame(const ClusterSnapshot &snap, uint32_t frameMs) {
  const uint32_t t0 = millis();
  bool busy = uiUpdateSnapshot(snap, false);
  /* Classic theme budgets wedges per call; let it catch up inside frame time */
  for (uint8_t extra = 0; busy && UI_THEME_ID == THEME_CLASSIC && extra < 6;
       extra++) {
    busy = uiUpdateSnapshot(snap, false);
  }
  const uint32_t elapsed = millis() - t0;
  if (elapsed < frameMs) {
    delay(frameMs - elapsed);
  }
}

/* Smooth ease-in-out S-curve for automotive needle staging */
static inline float easeInOutSine(float t) {
  return 0.5f - 0.5f * cosf(t * kPi);
}

/* Slightly snappier return with soft damped landing at 0 */
static inline float easeOutDamped(float t) {
  const float inv = 1.0f - t;
  return 1.0f - inv * inv * inv;
}

void uiBootAnim(Tft &tft, const ClusterSnapshot &initSnap) {
  (void)tft;

  /* Automotive gauge staging / needle sweep directly on the live dashboard.
   * Initial zeroed dashboard is already drawn by setup1() right before
   * backlight fade-in begins. */
  ClusterSnapshot snap = initSnap;
  snap.screen = SCREEN_MAIN;
  snap.rpm = 0;
  snap.speed = 0;
  snap.gear = 0;
  snap.hb = false;
  snap.recActive = false;

  const bool savedSmooth = g_ui.smoothAnim;
  g_ui.smoothAnim = false;

  /* Let the backlight smoothly fade in on the crisp zeroed cluster */
  delay(220);

  const int maxRpm = (g_ui.rpmMax > 100) ? g_ui.rpmMax : 12000;
  const int maxSpd = (g_ui.spdMax > 20) ? g_ui.spdMax : 200;
  static constexpr uint32_t kFrameMs = 16; /* ~60 FPS */
  static constexpr int kUpFrames = 42;     /* ~670 ms smooth sweep up */
  static constexpr int kPeakFrames = 18;   /* ~290 ms hold at 100% max */
  static constexpr int kDownFrames = 38;   /* ~610 ms damped return to 0 */

  /* Phase 1: Full gauge sweep 0 -> 100% (RPM arc, speed, gears N..6, lamps) */
  for (int i = 1; i <= kUpFrames; i++) {
    const float t = (float)i / (float)kUpFrames;
    const float e = easeInOutSine(t);
    snap.rpm = (int)lroundf(e * (float)maxRpm);
    snap.speed = (int)lroundf(e * (float)maxSpd);
    const int g = (int)(t * 7.0f);
    snap.gear = (g > 6) ? 6 : g;
    snap.hb = (t >= 0.22f);
    snap.recActive = (t >= 0.45f);
    sweepFrame(snap, kFrameMs);
  }

  /* Phase 2: Peak hold at full scale (all arcs 100%, lamps & shift-light ON) */
  snap.rpm = maxRpm;
  snap.speed = maxSpd;
  snap.gear = 6;
  snap.hb = true;
  snap.recActive = true;
  for (int i = 0; i < kPeakFrames; i++) {
    sweepFrame(snap, kFrameMs);
  }

  /* Phase 3: Smooth damped return 100% -> 0 (gears 6..1 -> N, lamps OFF) */
  for (int i = 1; i <= kDownFrames; i++) {
    const float t = (float)i / (float)kDownFrames;
    const float rem = 1.0f - easeOutDamped(t);
    snap.rpm = (int)lroundf(rem * (float)maxRpm);
    snap.speed = (int)lroundf(rem * (float)maxSpd);
    const int g = 6 - (int)(t * 7.0f);
    snap.gear = (g < 0) ? 0 : g;
    snap.hb = (t < 0.65f);
    snap.recActive = (t < 0.45f) ? true : initSnap.recActive;
    sweepFrame(snap, kFrameMs);
  }

  /* Clean zero settle before live sensors take over */
  snap.rpm = 0;
  snap.speed = 0;
  snap.gear = 0;
  snap.hb = false;
  snap.recActive = initSnap.recActive;
  for (uint8_t settle = 0; settle < 8; settle++) {
    if (!uiUpdateSnapshot(snap, false)) {
      break;
    }
  }
  delay(80);

  g_ui.smoothAnim = savedSmooth;
}
