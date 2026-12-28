#include "ui.h"

#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_labels.h"
#include "ui_screens.h"
#include "ui_themes.h"

static constexpr uint16_t kArcWedgesPerFrame = 48;
/* When labels redraw this frame, keep arc catch-up light — Free fonts +
 * fillArc in one shot hitch the whole cluster (esp. speed). */
static constexpr uint16_t kArcWedgesWithLabels = 8;

static Tft *g_tft = nullptr;
static uint8_t g_lastScreen = 255;
static int g_lastArcW = -1;
static int g_lastSpdArcW = -1;
static int g_lastSpeed = -1;
static int g_lastRpmNum = -1;
static int g_lastGear = -99;
static bool g_lastHb = false;
static bool g_cutOn = false;
static bool g_cutPhase = false;
static uint32_t g_cutHoldUntil = 0;

static void resetState() {
  uiLabelsReset();
  uiThemesReset();
  g_lastArcW = -1;
  g_lastSpdArcW = -1;
  g_lastSpeed = -1;
  g_lastRpmNum = -1;
  g_lastGear = -99;
  g_lastHb = false;
  g_cutOn = false;
  g_cutPhase = false;
  g_cutHoldUntil = 0;
}

void uiBegin(Tft &tft) {
  g_tft = &tft;
  g_lastScreen = 255;
  resetState();
}

void uiReload() {
  if (g_tft == nullptr) {
    return;
  }
  g_tft->waitDMA();
  g_tft->setRotation(g_ui.rotation);
  g_lastScreen = 255;
  resetState();
  uiDrawChrome();
}

void uiDrawChrome() {
  if (UI_THEME_ID != THEME_CLASSIC) {
    uiThemeDrawChrome(*g_tft, UI_THEME_ID);
    return;
  }
  g_tft->fillScreen(COL_BG);
  if (ARC_SHOW_OUTER_RING) {
    g_tft->drawCircle(UI_CX, UI_CY, UI_RING_R, COL_RING);
    g_tft->drawCircle(UI_CX, UI_CY, UI_RING_R - 1, COL_RING);
  }
  g_lastArcW = -1;
  g_lastSpdArcW = -1;
}

static bool uiUpdateMain(const ClusterSnapshot &snap, bool force) {
  int speedKmh = snap.speed;
  int rpm = snap.rpm;
  const int gear = snap.gear;
  const bool hb = snap.hb;

  if (rpm < 0) {
    rpm = 0;
  }
  if (speedKmh < 0) {
    speedKmh = 0;
  }

  const int rpmShown = (rpm / 50) * 50;
  const int arcQ = rpmShown;
  const ArcSpec rpmSpec = arcSpecRpm();
  const ArcSpec spdSpec = arcSpecSpeed();
  const uint16_t arcTarget = arcWedgesForValue(rpmSpec, arcQ);
  const int spdQ = speedKmh; /* 1 km/h arc resolution */
  const uint16_t spdArcTarget = arcWedgesForValue(spdSpec, spdQ);
  const bool cutWant = UI_SHOW_ARC && UI_CUTOFF_EN && UI_RPM_CUTOFF > 0 &&
                       rpm >= UI_RPM_CUTOFF;
  const bool leftCut = UI_SHOW_ARC && !cutWant && g_cutOn;
  if (!cutWant) {
    g_cutOn = false;
  }
  const uint16_t period =
      (UI_CUTOFF_MS < 80) ? 80 : (uint16_t)UI_CUTOFF_MS;

  const bool rpmFull =
      UI_SHOW_ARC && !cutWant && (force || g_lastArcW < 0 || leftCut);
  const bool spdFull =
      UI_SHOW_SPD_ARC && (force || g_lastSpdArcW < 0 || rpmFull);

  const bool arcDirty =
      UI_SHOW_ARC &&
      (force || g_lastArcW < 0 || (uint16_t)g_lastArcW != arcTarget);
  const bool spdArcDirty =
      UI_SHOW_SPD_ARC &&
      (force || g_lastSpdArcW < 0 || (uint16_t)g_lastSpdArcW != spdArcTarget);
  bool rpmDirty = UI_SHOW_RPM && (force || rpmShown != g_lastRpmNum);
  bool spdDirty = UI_SHOW_SPEED && (force || speedKmh != g_lastSpeed);
  bool gearDirty = UI_SHOW_GEAR && (force || gear != g_lastGear);
  bool hbDirty = UI_SHOW_HB && (force || hb != g_lastHb);

  const bool labelsDirty =
      rpmFull || spdFull || rpmDirty || spdDirty || gearDirty || hbDirty;

  bool cutEntered = false;
  bool cutPhaseDirty = false;
  if (cutWant) {
    const uint32_t now = millis();
    if (!g_cutOn) {
      g_cutOn = true;
      g_cutPhase = true;
      cutEntered = true;
      cutPhaseDirty = true;
    } else if ((int32_t)(now - g_cutHoldUntil) >= 0) {
      g_cutPhase = !g_cutPhase;
      cutPhaseDirty = true;
    }
  }

  const bool cutDraw = cutWant && (cutPhaseDirty || arcDirty || force) &&
                       (!spdDirty || force || cutEntered);
  const bool anyDraw = rpmFull || spdFull || cutDraw ||
                       (UI_SHOW_ARC && !cutWant && arcDirty) ||
                       (UI_SHOW_SPD_ARC && spdArcDirty) || rpmDirty ||
                       spdDirty || gearDirty || hbDirty || UI_SHOW_WIDGET ||
                       force;

  bool rpmBusy = false;
  bool spdBusy = false;

  if (!UI_SHOW_ARC) {
    g_lastArcW = -1;
  }
  if (!UI_SHOW_SPD_ARC) {
    g_lastSpdArcW = -1;
  }

  if (anyDraw) {
    g_tft->startWrite();

    if (UI_SHOW_ARC) {
      if (cutWant) {
        if (cutDraw) {
          if (cutEntered || force) {
            arcDrawGaugeOf(*g_tft, rpmSpec, arcQ);
          } else if (g_lastArcW >= 0 && arcTarget < (uint16_t)g_lastArcW) {
            arcUpdateWedgesOf(*g_tft, rpmSpec, (uint16_t)g_lastArcW, arcTarget,
                              arcWedgeCountOf(rpmSpec));
          }
          arcDrawCutoffOf(*g_tft, rpmSpec, arcQ, g_cutPhase);
          g_lastArcW = (int)arcTarget;
          if (cutPhaseDirty) {
            g_cutHoldUntil = millis() + period;
          }
        }
        rpmBusy = true;
      } else if (rpmFull) {
        arcDrawGaugeOf(*g_tft, rpmSpec, arcQ);
        g_lastArcW = (int)arcTarget;
      } else if (arcDirty) {
        const uint16_t budget =
            labelsDirty ? kArcWedgesWithLabels : kArcWedgesPerFrame;
        g_lastArcW = (int)arcUpdateWedgesOf(
            *g_tft, rpmSpec, (uint16_t)g_lastArcW, arcTarget, budget);
        rpmBusy = g_lastArcW >= 0 && (uint16_t)g_lastArcW != arcTarget;
      }
    }

    if (UI_SHOW_SPD_ARC) {
      if (spdFull) {
        arcDrawGaugeOf(*g_tft, spdSpec, spdQ);
        g_lastSpdArcW = (int)spdArcTarget;
      } else if (spdArcDirty) {
        const uint16_t budget = (labelsDirty || rpmBusy)
                                    ? kArcWedgesWithLabels
                                    : kArcWedgesPerFrame;
        g_lastSpdArcW = (int)arcUpdateWedgesOf(
            *g_tft, spdSpec, (uint16_t)g_lastSpdArcW, spdArcTarget, budget);
        spdBusy = g_lastSpdArcW >= 0 && (uint16_t)g_lastSpdArcW != spdArcTarget;
      }
    }

    if (rpmFull || spdFull) {
      g_tft->waitDMA();
      uiLabelsReset();
      rpmDirty = UI_SHOW_RPM;
      spdDirty = UI_SHOW_SPEED;
      gearDirty = UI_SHOW_GEAR;
      hbDirty = UI_SHOW_HB;
    }

    if (rpmDirty) {
      uiPaintRpmNum(*g_tft, rpmShown);
      g_lastRpmNum = rpmShown;
    }
    if (spdDirty) {
      uiPaintSpeed(*g_tft, speedKmh);
      g_lastSpeed = speedKmh;
    }
    if (gearDirty) {
      uiPaintGear(*g_tft, gear);
      g_lastGear = gear;
    }
    if (hbDirty || (UI_SHOW_HB && gearDirty && uiGearOverlapsHb())) {
      uiPaintHb(*g_tft, hb);
      g_lastHb = hb;
    }
    if (UI_SHOW_WIDGET) {
      uiPaintWidget(*g_tft, UI_WIDGET_MODE, snap.stats);
    }
    uiPaintStatusIcons(*g_tft, snap.stats.svcDue, snap.recActive,
                       snap.nightActive, force || rpmFull || spdFull);

    g_tft->endWrite();
  } else {
    rpmBusy = UI_SHOW_ARC && cutWant;
  }

  return rpmBusy || spdBusy || cutWant;
}

bool uiUpdateSnapshot(const ClusterSnapshot &snap, bool force) {
  if (g_tft == nullptr) {
    return false;
  }
  const bool screenChanged = (snap.screen != g_lastScreen);
  if (screenChanged) {
    g_lastScreen = snap.screen;
    resetState();
    if (snap.screen == SCREEN_MAIN) {
      uiDrawChrome();
    }
    force = true;
  }

  if (snap.screen == SCREEN_TRIP) {
    uiScreenTripDraw(*g_tft, snap, force);
    return false;
  }
  if (snap.screen == SCREEN_DIAG) {
    uiScreenDiagDraw(*g_tft, snap, force);
    return false;
  }
  if (UI_THEME_ID != THEME_CLASSIC) {
    return uiThemeUpdateMain(*g_tft, snap, force);
  }
  return uiUpdateMain(snap, force);
}
