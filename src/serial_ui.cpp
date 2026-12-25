#include "serial_ui.h"

#include <string.h>

#include "remote.h"
#include "ui_config.h"

/** Lightweight float parse — avoids linking strtod (~0.6KB). */
static float parseF(const char *s) {
  float neg = 1.0f;
  if (*s == '-') {
    neg = -1.0f;
    s++;
  } else if (*s == '+') {
    s++;
  }
  float v = 0.0f;
  while (*s >= '0' && *s <= '9') {
    v = v * 10.0f + (float)(*s - '0');
    s++;
  }
  if (*s == '.') {
    s++;
    float place = 0.1f;
    while (*s >= '0' && *s <= '9') {
      v += (float)(*s - '0') * place;
      place *= 0.1f;
      s++;
    }
  }
  return neg * v;
}

static uint16_t parseColor565(const char *v, long iv) {
  unsigned long uv = 0;
  if (v[0] == '0' && (v[1] == 'x' || v[1] == 'X')) {
    uv = strtoul(v, nullptr, 16);
  } else {
    uv = (unsigned long)iv;
  }
  return (uint16_t)(uv & 0xFFFFu);
}

static bool setKey(const char *k, const char *v) {
  const float fv = parseF(v);
  const long iv = atol(v);
  if (!strcmp(k, "rpmMax")) {
    g_ui.rpmMax = (iv < 100) ? 100 : (int)iv;
  } else if (!strcmp(k, "rpmWarn")) {
    g_ui.rpmWarn = (int)iv;
  } else if (!strcmp(k, "rpmRed")) {
    g_ui.rpmRed = (int)iv;
  } else if (!strcmp(k, "rpmDiv")) {
    g_ui.rpmDiv = (iv < 1) ? 1000 : (int)iv;
  } else if (!strcmp(k, "rOut")) {
    g_ui.rOut = (int)iv;
  } else if (!strcmp(k, "thick") || !strcmp(k, "thickness")) {
    g_ui.thickness = (int)iv;
  } else if (!strcmp(k, "start")) {
    g_ui.startDeg = fv;
  } else if (!strcmp(k, "sweep")) {
    g_ui.sweepDeg = fv;
  } else if (!strcmp(k, "gap")) {
    g_ui.gapDeg = fv;
  } else if (!strcmp(k, "step")) {
    g_ui.drawStepDeg = fv;
  } else if (!strcmp(k, "rev")) {
    g_ui.rev = iv != 0;
  } else if (!strcmp(k, "sym")) {
    g_ui.sym = iv != 0;
  } else if (!strcmp(k, "outerRing")) {
    g_ui.showOuterRing = iv != 0;
  } else if (!strcmp(k, "ticks")) {
    g_ui.showTicks = iv != 0;
  } else if (!strcmp(k, "showArc")) {
    g_ui.showArc = iv != 0;
  } else if (!strcmp(k, "showRpm")) {
    g_ui.showRpm = iv != 0;
  } else if (!strcmp(k, "showSpeed")) {
    g_ui.showSpeed = iv != 0;
  } else if (!strcmp(k, "showGear")) {
    g_ui.showGear = iv != 0;
  } else if (!strcmp(k, "showHb")) {
    g_ui.showHb = iv != 0;
  } else if (!strcmp(k, "szSpeed")) {
    g_ui.szSpeed = (fv < 0.25f) ? 0.25f : ((fv > 6.0f) ? 6.0f : fv);
  } else if (!strcmp(k, "szRpm")) {
    g_ui.szRpm = (fv < 0.25f) ? 0.25f : ((fv > 6.0f) ? 6.0f : fv);
  } else if (!strcmp(k, "szGear")) {
    g_ui.szGear = (fv < 0.25f) ? 0.25f : ((fv > 6.0f) ? 6.0f : fv);
  } else if (!strcmp(k, "szBoot")) {
    g_ui.szBoot = (fv < 0.25f) ? 0.25f : ((fv > 6.0f) ? 6.0f : fv);
  } else if (!strcmp(k, "rpmY")) {
    g_ui.rpmY = (int)iv;
  } else if (!strcmp(k, "gearY")) {
    g_ui.gearY = (int)iv;
  } else if (!strcmp(k, "hbCenter")) {
    g_ui.hbCenterDeg = fv;
  } else if (!strcmp(k, "hbSweep")) {
    g_ui.hbSweepDeg = fv;
  } else if (!strcmp(k, "hbThick")) {
    g_ui.hbThickness = (int)iv;
  } else if (!strcmp(k, "hbROut")) {
    g_ui.hbROut = (int)iv;
  } else if (!strcmp(k, "bootAnim")) {
    g_ui.bootAnim = iv != 0;
  } else if (!strcmp(k, "bootShowVer")) {
    g_ui.bootShowVer = iv != 0;
  } else if (!strcmp(k, "bootHoldMs")) {
    g_ui.bootHoldMs = (uint16_t)iv;
  } else if (!strcmp(k, "bootStepMs")) {
    g_ui.bootStepMs = (uint8_t)iv;
  } else if (!strcmp(k, "cutOffEn")) {
    g_ui.cutOffEn = iv != 0;
  } else if (!strcmp(k, "rpmCutOff")) {
    g_ui.rpmCutOff = (int)iv;
  } else if (!strcmp(k, "cutOffMs")) {
    g_ui.cutOffMs = (uint8_t)((iv < 40) ? 40 : ((iv > 250) ? 250 : iv));
  } else if (!strcmp(k, "fontId")) {
    if (iv < 0) {
      g_ui.fontId = 0;
    } else if (iv > 7) {
      g_ui.fontId = 7;
    } else {
      g_ui.fontId = (uint8_t)iv;
    }
  } else if (!strcmp(k, "showSpdArc")) {
    g_ui.showSpdArc = iv != 0;
  } else if (!strcmp(k, "spdMax")) {
    g_ui.spdMax = (iv < 1) ? 1 : (int)iv;
  } else if (!strcmp(k, "spdWarn")) {
    g_ui.spdWarn = (int)iv;
  } else if (!strcmp(k, "spdRed")) {
    g_ui.spdRed = (int)iv;
  } else if (!strcmp(k, "spdDiv")) {
    g_ui.spdDiv = (iv < 1) ? 1 : (int)iv;
  } else if (!strcmp(k, "spdROut")) {
    g_ui.spdROut = (int)iv;
  } else if (!strcmp(k, "spdThick")) {
    g_ui.spdThick = (int)iv;
  } else if (!strcmp(k, "spdStart")) {
    g_ui.spdStartDeg = fv;
  } else if (!strcmp(k, "spdSweep")) {
    g_ui.spdSweepDeg = fv;
  } else if (!strcmp(k, "spdGap")) {
    g_ui.spdGapDeg = fv;
  } else if (!strcmp(k, "spdStep")) {
    g_ui.spdStepDeg = fv;
  } else if (!strcmp(k, "spdRev")) {
    g_ui.spdRev = iv != 0;
  } else if (!strcmp(k, "spdSym")) {
    g_ui.spdSym = iv != 0;
  } else if (!strcmp(k, "spdTicks")) {
    g_ui.spdTicks = iv != 0;
  } else if (!strcmp(k, "spdMono")) {
    g_ui.spdMono = iv != 0;
  } else if (!strcmp(k, "spdColor")) {
    g_ui.spdColor = parseColor565(v, iv);
  } else if (!strcmp(k, "rotation")) {
    g_ui.rotation = (uint8_t)(iv & 3);
  } else if (!strcmp(k, "wheelRadiusMm")) {
    g_ui.wheelRadiusMm = (uint16_t)iv;
  } else if (!strcmp(k, "spdPpr")) {
    g_ui.spdPpr = (uint8_t)iv;
  } else if (!strcmp(k, "rpmPpr")) {
    g_ui.rpmPpr = fv;
  } else if (!strcmp(k, "spdX")) {
    g_ui.spdX = (int)iv;
  } else if (!strcmp(k, "spdY")) {
    g_ui.spdY = (int)iv;
  } else if (!strcmp(k, "rpmX")) {
    g_ui.rpmX = (int)iv;
  } else if (!strcmp(k, "gearX")) {
    g_ui.gearX = (int)iv;
  } else if (!strcmp(k, "colBg")) {
    g_ui.colBg = parseColor565(v, iv);
  } else if (!strcmp(k, "colRing")) {
    g_ui.colRing = parseColor565(v, iv);
  } else if (!strcmp(k, "colTrack")) {
    g_ui.colTrack = parseColor565(v, iv);
  } else if (!strcmp(k, "colOk")) {
    g_ui.colOk = parseColor565(v, iv);
  } else if (!strcmp(k, "colWarn")) {
    g_ui.colWarn = parseColor565(v, iv);
  } else if (!strcmp(k, "colErr")) {
    g_ui.colErr = parseColor565(v, iv);
  } else if (!strcmp(k, "colText")) {
    g_ui.colText = parseColor565(v, iv);
  } else if (!strcmp(k, "colDim")) {
    g_ui.colDim = parseColor565(v, iv);
  } else if (!strcmp(k, "colAccent")) {
    g_ui.colAccent = parseColor565(v, iv);
  } else if (!strcmp(k, "colHb")) {
    g_ui.colHb = parseColor565(v, iv);
  } else {
    return false;
  }
  return true;
}

bool serialUiApply(char *args) {
  bool changed = false;
  char *tok = strtok(args, " \t");
  while (tok != nullptr) {
    char *eqs = strchr(tok, '=');
    if (eqs != nullptr && eqs != tok) {
      *eqs = 0;
      if (setKey(tok, eqs + 1)) {
        changed = true;
      }
    }
    tok = strtok(nullptr, " \t");
  }
  if (changed) {
    uiCfgSanitize(g_ui);
    g_remote.uiDirty = true;
  }
  return changed;
}

void serialUiPrint() {
  Serial.print(F("UI "));
  Serial.print(g_ui.rpmMax);
  Serial.print(' ');
  Serial.print(g_ui.rOut);
  Serial.print(' ');
  Serial.print(g_ui.thickness);
  Serial.print(' ');
  Serial.print(g_ui.szSpeed);
  Serial.print(' ');
  Serial.print(g_ui.rpmY);
  Serial.print(' ');
  Serial.println(g_ui.gearY);
}
