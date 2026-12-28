#include "serial_ui.h"

#include <stdio.h>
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

static void printHex565(uint16_t c) {
  char b[8];
  snprintf(b, sizeof(b), "0x%04X", (unsigned)c);
  Serial.print(b);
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
  } else if (!strcmp(k, "outerRing") || !strcmp(k, "showOuterRing")) {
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
    } else if (iv > UI_FONT_MAX_ID) {
      g_ui.fontId = UI_FONT_MAX_ID;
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
  } else if (!strcmp(k, "brightDay")) {
    g_ui.brightDay = (uint8_t)iv;
  } else if (!strcmp(k, "brightNight")) {
    g_ui.brightNight = (uint8_t)iv;
  } else if (!strcmp(k, "nightMode")) {
    g_ui.nightMode = iv != 0;
  } else if (!strcmp(k, "nightAutoHb")) {
    g_ui.nightAutoHb = iv != 0;
  } else if (!strcmp(k, "showWidget")) {
    g_ui.showWidget = iv != 0;
  } else if (!strcmp(k, "widgetMode")) {
    g_ui.widgetMode = (uint8_t)iv;
  } else if (!strcmp(k, "widgetX")) {
    g_ui.widgetX = (int)iv;
  } else if (!strcmp(k, "widgetY")) {
    g_ui.widgetY = (int)iv;
  } else if (!strcmp(k, "szWidget")) {
    g_ui.szWidget = fv;
  } else if (!strcmp(k, "serviceIntHr")) {
    g_ui.serviceIntHr = (uint16_t)iv;
  } else if (!strcmp(k, "bootLogo")) {
    g_ui.bootLogo = iv != 0;
  } else if (!strcmp(k, "logAuto")) {
    g_ui.logAuto = iv != 0;
  } else if (!strcmp(k, "logHz")) {
    g_ui.logHz = (uint8_t)iv;
  } else if (!strcmp(k, "themeId")) {
    g_ui.themeId = (iv >= 0 && iv < (long)THEME_COUNT) ? (uint8_t)iv : 0;
  } else if (!strcmp(k, "smoothAnim")) {
    g_ui.smoothAnim = iv != 0;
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
    g_remote.uiCfgGen++;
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

void serialUiDump() {
  Serial.print(F("UIK rpmMax=")); Serial.print(g_ui.rpmMax);
  Serial.print(F(" rpmWarn=")); Serial.print(g_ui.rpmWarn);
  Serial.print(F(" rpmRed=")); Serial.print(g_ui.rpmRed);
  Serial.print(F(" rpmDiv=")); Serial.print(g_ui.rpmDiv);
  Serial.print(F(" rOut=")); Serial.print(g_ui.rOut);
  Serial.print(F(" thick=")); Serial.println(g_ui.thickness);

  Serial.print(F("UIK start=")); Serial.print(g_ui.startDeg, 2);
  Serial.print(F(" sweep=")); Serial.print(g_ui.sweepDeg, 2);
  Serial.print(F(" gap=")); Serial.print(g_ui.gapDeg, 2);
  Serial.print(F(" step=")); Serial.print(g_ui.drawStepDeg, 2);
  Serial.print(F(" rev=")); Serial.print(g_ui.rev ? 1 : 0);
  Serial.print(F(" sym=")); Serial.println(g_ui.sym ? 1 : 0);

  Serial.print(F("UIK outerRing=")); Serial.print(g_ui.showOuterRing ? 1 : 0);
  Serial.print(F(" ticks=")); Serial.print(g_ui.showTicks ? 1 : 0);
  Serial.print(F(" showArc=")); Serial.print(g_ui.showArc ? 1 : 0);
  Serial.print(F(" showRpm=")); Serial.print(g_ui.showRpm ? 1 : 0);
  Serial.print(F(" showSpeed=")); Serial.print(g_ui.showSpeed ? 1 : 0);
  Serial.print(F(" showGear=")); Serial.println(g_ui.showGear ? 1 : 0);

  Serial.print(F("UIK showHb=")); Serial.print(g_ui.showHb ? 1 : 0);
  Serial.print(F(" fontId=")); Serial.print(g_ui.fontId);
  Serial.print(F(" szSpeed=")); Serial.print(g_ui.szSpeed, 2);
  Serial.print(F(" szRpm=")); Serial.print(g_ui.szRpm, 2);
  Serial.print(F(" szGear=")); Serial.print(g_ui.szGear, 2);
  Serial.print(F(" szBoot=")); Serial.println(g_ui.szBoot, 2);

  Serial.print(F("UIK spdX=")); Serial.print(g_ui.spdX);
  Serial.print(F(" spdY=")); Serial.print(g_ui.spdY);
  Serial.print(F(" rpmX=")); Serial.print(g_ui.rpmX);
  Serial.print(F(" rpmY=")); Serial.print(g_ui.rpmY);
  Serial.print(F(" gearX=")); Serial.print(g_ui.gearX);
  Serial.print(F(" gearY=")); Serial.println(g_ui.gearY);

  Serial.print(F("UIK hbCenter=")); Serial.print(g_ui.hbCenterDeg, 1);
  Serial.print(F(" hbSweep=")); Serial.print(g_ui.hbSweepDeg, 1);
  Serial.print(F(" hbROut=")); Serial.print(g_ui.hbROut);
  Serial.print(F(" hbThick=")); Serial.print(g_ui.hbThickness);
  Serial.print(F(" bootAnim=")); Serial.print(g_ui.bootAnim ? 1 : 0);
  Serial.print(F(" bootShowVer=")); Serial.println(g_ui.bootShowVer ? 1 : 0);

  Serial.print(F("UIK bootHoldMs=")); Serial.print(g_ui.bootHoldMs);
  Serial.print(F(" bootStepMs=")); Serial.print(g_ui.bootStepMs);
  Serial.print(F(" cutOffEn=")); Serial.print(g_ui.cutOffEn ? 1 : 0);
  Serial.print(F(" rpmCutOff=")); Serial.print(g_ui.rpmCutOff);
  Serial.print(F(" cutOffMs=")); Serial.print(g_ui.cutOffMs);
  Serial.print(F(" showSpdArc=")); Serial.println(g_ui.showSpdArc ? 1 : 0);

  Serial.print(F("UIK spdMax=")); Serial.print(g_ui.spdMax);
  Serial.print(F(" spdWarn=")); Serial.print(g_ui.spdWarn);
  Serial.print(F(" spdRed=")); Serial.print(g_ui.spdRed);
  Serial.print(F(" spdDiv=")); Serial.print(g_ui.spdDiv);
  Serial.print(F(" spdROut=")); Serial.print(g_ui.spdROut);
  Serial.print(F(" spdThick=")); Serial.println(g_ui.spdThick);

  Serial.print(F("UIK spdStart=")); Serial.print(g_ui.spdStartDeg, 2);
  Serial.print(F(" spdSweep=")); Serial.print(g_ui.spdSweepDeg, 2);
  Serial.print(F(" spdGap=")); Serial.print(g_ui.spdGapDeg, 2);
  Serial.print(F(" spdStep=")); Serial.print(g_ui.spdStepDeg, 2);
  Serial.print(F(" spdRev=")); Serial.print(g_ui.spdRev ? 1 : 0);
  Serial.print(F(" spdSym=")); Serial.println(g_ui.spdSym ? 1 : 0);

  Serial.print(F("UIK spdTicks=")); Serial.print(g_ui.spdTicks ? 1 : 0);
  Serial.print(F(" spdMono=")); Serial.print(g_ui.spdMono ? 1 : 0);
  Serial.print(F(" spdColor=")); printHex565(g_ui.spdColor);
  Serial.print(F(" rotation=")); Serial.print(g_ui.rotation);
  Serial.print(F(" wheelRadiusMm=")); Serial.println(g_ui.wheelRadiusMm);

  Serial.print(F("UIK spdPpr=")); Serial.print(g_ui.spdPpr);
  Serial.print(F(" rpmPpr=")); Serial.print(g_ui.rpmPpr, 3);
  Serial.print(F(" colBg=")); printHex565(g_ui.colBg);
  Serial.print(F(" colRing=")); printHex565(g_ui.colRing);
  Serial.print(F(" colTrack=")); printHex565(g_ui.colTrack);
  Serial.println();

  Serial.print(F("UIK colOk=")); printHex565(g_ui.colOk);
  Serial.print(F(" colWarn=")); printHex565(g_ui.colWarn);
  Serial.print(F(" colErr=")); printHex565(g_ui.colErr);
  Serial.print(F(" colText=")); printHex565(g_ui.colText);
  Serial.print(F(" colDim=")); printHex565(g_ui.colDim);
  Serial.println();

  Serial.print(F("UIK colAccent=")); printHex565(g_ui.colAccent);
  Serial.print(F(" colHb=")); printHex565(g_ui.colHb);
  Serial.print(F(" brightDay=")); Serial.print(g_ui.brightDay);
  Serial.print(F(" brightNight=")); Serial.print(g_ui.brightNight);
  Serial.print(F(" nightMode=")); Serial.print(g_ui.nightMode ? 1 : 0);
  Serial.print(F(" nightAutoHb=")); Serial.println(g_ui.nightAutoHb ? 1 : 0);

  Serial.print(F("UIK showWidget=")); Serial.print(g_ui.showWidget ? 1 : 0);
  Serial.print(F(" widgetMode=")); Serial.print(g_ui.widgetMode);
  Serial.print(F(" widgetX=")); Serial.print(g_ui.widgetX);
  Serial.print(F(" widgetY=")); Serial.print(g_ui.widgetY);
  Serial.print(F(" szWidget=")); Serial.println(g_ui.szWidget, 2);

  Serial.print(F("UIK serviceIntHr=")); Serial.print(g_ui.serviceIntHr);
  Serial.print(F(" bootLogo=")); Serial.print(g_ui.bootLogo ? 1 : 0);
  Serial.print(F(" logAuto=")); Serial.print(g_ui.logAuto ? 1 : 0);
  Serial.print(F(" logHz=")); Serial.print(g_ui.logHz);
  Serial.print(F(" themeId=")); Serial.print(g_ui.themeId);
  Serial.print(F(" smoothAnim=")); Serial.println(g_ui.smoothAnim ? 1 : 0);

  Serial.println(F("UI END"));
}
