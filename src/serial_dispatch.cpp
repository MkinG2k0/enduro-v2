#include "serial_dispatch.h"

#include <Arduino.h>
#include <string.h>

#include "backlight.h"
#include "blackbox.h"
#include "boot_logo.h"
#include "buttons.h"
#include "cluster_ipc.h"
#include "gear_inputs.h"
#include "high_beam.h"
#include "remote.h"
#include "rpm.h"
#include "screen_capture.h"
#include "serial_ui.h"
#include "speed.h"
#include "stats.h"
#include "ui_config.h"

static bool isOn(const char *s) {
  return s[0] == '1' || strcasecmp(s, "ON") == 0;
}

static bool isOff(const char *s) {
  return s[0] == '0' || strcasecmp(s, "OFF") == 0;
}

static int parseGear(const char *s) {
  return (s[0] == 'N' || s[0] == 'n') ? 0 : atoi(s);
}

static void ok() { Serial.println(F("OK")); }

static void printStatsLine() {
  const StatsView st = statsGetView();
  Serial.print(F("STATS engSec="));
  Serial.print(st.engineSec);
  Serial.print(F(" svcInt="));
  Serial.print(g_ui.serviceIntHr);
  Serial.print(F(" svcLast="));
  Serial.print(st.lastServiceSec);
  Serial.print(F(" svcRemSec="));
  Serial.print(st.svcRemSec);
  Serial.print(F(" odoM="));
  Serial.print(st.odoMeters);
  Serial.print(F(" tripAM="));
  Serial.print(st.tripAMeters);
  Serial.print(F(" tripBM="));
  Serial.print(st.tripBMeters);
  Serial.print(F(" rideSec="));
  Serial.print(st.rideSec);
  Serial.print(F(" maxSpd="));
  Serial.print(st.maxSpeedKmh);
  Serial.print(F(" maxRpm="));
  Serial.print(st.maxRpm);
  Serial.print(F(" avgSpd="));
  Serial.println(st.avgSpeedKmh);
}

void serialPrintDiagLine() {
  Serial.print(F("DIAG rpm="));
  Serial.print((int)(getRPM() + 0.5f));
  Serial.print(F(" rpmHz="));
  Serial.print(getRPMFrequency(), 2);
  Serial.print(F(" rpmP="));
  Serial.print(getRPMTotalPulses());
  Serial.print(F(" spd="));
  Serial.print((int)(getSpeedKmh() + 0.5f));
  Serial.print(F(" spdHz="));
  Serial.print(getSpeedFrequency(), 2);
  Serial.print(F(" spdP="));
  Serial.print(getSpeedIsrPulses());
  Serial.print(F(" gMask="));
  Serial.print(g_gearInputs.readMask());
  Serial.print(F(" gear="));
  Serial.print(g_gearInputs.readGear());
  Serial.print(F(" hb="));
  Serial.print(isHighBeamOn() ? 1 : 0);
  Serial.print(F(" btn="));
  Serial.print(buttonsReadMask());
  Serial.print(F(" bike="));
  Serial.print(g_remote.bike ? 1 : 0);
  Serial.print(F(" usb="));
  Serial.print(g_remote.usb ? 1 : 0);
  Serial.print(F(" scr="));
  Serial.print(g_remote.screen);
  Serial.print(F(" rec="));
  Serial.print(blackboxIsRecording() ? 1 : 0);
  Serial.print(F(" bl="));
  Serial.println(backlightCurrentPct());
}

static void handleSet(char *args) {
  int speed = g_remote.speed;
  int rpm = g_remote.rpm;
  int gear = g_remote.gear;
  bool hb = g_remote.hb;
  char *tok = strtok(args, " \t");
  while (tok != nullptr) {
    char *eq = strchr(tok, '=');
    if (eq != nullptr && eq != tok) {
      *eq = 0;
      const char *v = eq + 1;
      if (tok[0] == 'S' || tok[0] == 's') {
        speed = atoi(v);
      } else if (tok[0] == 'R' || tok[0] == 'r') {
        rpm = atoi(v);
      } else if (tok[0] == 'G' || tok[0] == 'g') {
        gear = parseGear(v);
      } else if (strcasecmp(tok, "HB") == 0) {
        hb = isOn(v);
      }
    }
    tok = strtok(nullptr, " \t");
  }
  remoteHoldValues(speed, rpm, gear, hb);
  ok();
}

static void handleLogCmd(char *args) {
  char *sub = strtok(args, " \t");
  if (!sub || strcasecmp(sub, "STATUS") == 0) {
    blackboxPrintStatus();
  } else if (strcasecmp(sub, "LIST") == 0) {
    blackboxPrintList();
  } else if (strcasecmp(sub, "START") == 0) {
    if (blackboxStart(true)) {
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(sub, "STOP") == 0) {
    blackboxStop();
    ok();
  } else if (strcasecmp(sub, "CLEAR") == 0) {
    blackboxClearAll();
    ok();
  } else if (strcasecmp(sub, "DUMP") == 0) {
    char *fname = strtok(nullptr, " \t");
    blackboxDumpFile(fname);
  } else {
    Serial.println(F("ERR"));
  }
}

static void handleLogoCmd(char *args) {
  char *sub = strtok(args, " \t");
  if (!sub || strcasecmp(sub, "INFO") == 0) {
    bootLogoPrintInfo();
  } else if (strcasecmp(sub, "CLEAR") == 0) {
    bootLogoClear();
    g_remote.logoPreviewGen++;
    ok();
  } else if (strcasecmp(sub, "BEGIN") == 0) {
    char *sw = strtok(nullptr, " \t");
    char *sh = strtok(nullptr, " \t");
    char *sc = strtok(nullptr, " \t");
    if (!sw || !sh) {
      Serial.println(F("ERR"));
      return;
    }
    const uint16_t w = (uint16_t)atoi(sw);
    const uint16_t h = (uint16_t)atoi(sh);
    uint16_t col = g_ui.colText;
    if (sc) {
      col = (uint16_t)(strtoul(sc, nullptr, 0) & 0xFFFFu);
    }
    if (bootLogoUploadBeginMono(w, h, col)) {
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(sub, "JPG") == 0) {
    char *slen = strtok(nullptr, " \t");
    char *sw = strtok(nullptr, " \t");
    char *sh = strtok(nullptr, " \t");
    if (!slen) {
      Serial.println(F("ERR"));
      return;
    }
    const uint32_t len = (uint32_t)strtoul(slen, nullptr, 10);
    const uint16_t w = sw ? (uint16_t)atoi(sw) : 240;
    const uint16_t h = sh ? (uint16_t)atoi(sh) : 240;
    if (bootLogoUploadBeginJpg(len, w, h)) {
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(sub, "B64") == 0) {
    char *b64 = strtok(nullptr, "");
    if (b64 && bootLogoUploadBase64(b64)) {
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(sub, "DATA") == 0) {
    char *hex = strtok(nullptr, "");
    if (hex && bootLogoUploadHex(hex)) {
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(sub, "END") == 0) {
    if (bootLogoUploadEnd()) {
      g_remote.logoPreviewGen++;
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(sub, "PREVIEW") == 0) {
    g_remote.logoPreviewGen++;
    ok();
  } else {
    Serial.println(F("ERR"));
  }
}

void serialDispatchLine(char *line) {
  while (*line == ' ' || *line == '\t') {
    line++;
  }
  if (*line == 0) {
    return;
  }
  char *args = line;
  while (*args && *args != ' ' && *args != '\t') {
    args++;
  }
  if (*args) {
    *args++ = 0;
    while (*args == ' ' || *args == '\t') {
      args++;
    }
  }

  if (strcasecmp(line, "HELP") == 0) {
    Serial.println(
        F("HELP PING VER ST AUTO DEMO LIVE SET UI THEME TH DIAG STATS TRIP SVC "
          "HOURS ODO SCREEN WIDGET NIGHT BRIGHT BTN LOG LOGO SCRSHOT"));
  } else if (strcasecmp(line, "SCRSHOT") == 0) {
    const int sc = (*args != 0) ? atoi(args) : 1;
    if (!screenCaptureRequest((uint8_t)(sc == 2 ? 2 : 1))) {
      Serial.println(F("SCR ERR"));
    }
  } else if (strcasecmp(line, "PING") == 0) {
    Serial.println(F("PONG"));
  } else if (strcasecmp(line, "VER") == 0) {
    Serial.println(F(ENDURO_FW_VERSION));
  } else if (strcasecmp(line, "STATUS") == 0 || strcasecmp(line, "ST") == 0) {
    Serial.print(F("ST d="));
    Serial.print(g_remote.demo);
    Serial.print(F(" b="));
    Serial.print(g_remote.bike);
    Serial.print(F(" u="));
    Serial.print(g_remote.usb);
    Serial.print(F(" scr="));
    Serial.print(g_remote.screen);
    Serial.print(F(" w="));
    Serial.print(g_ui.widgetMode);
    Serial.print(F(" th="));
    Serial.print(g_ui.themeId);
    Serial.print(' ');
    Serial.print(g_remote.speed);
    Serial.print(' ');
    Serial.print(g_remote.rpm);
    Serial.print(' ');
    Serial.print(g_remote.gear);
    Serial.print(' ');
    Serial.println(g_remote.hb);
  } else if (strcasecmp(line, "AUTO") == 0) {
    remoteSetAuto();
    ok();
  } else if (strcasecmp(line, "DEMO") == 0) {
    if (isOn(args)) {
      remoteSetDemo(true);
      ok();
    } else if (isOff(args)) {
      remoteSetDemo(false);
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "LIVE") == 0) {
    if (isOn(args)) {
      remoteSetLive(true);
      ok();
    } else if (isOff(args)) {
      remoteSetLive(false);
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "SPEED") == 0) {
    remoteHoldValues(atoi(args), g_remote.rpm, g_remote.gear, g_remote.hb);
    ok();
  } else if (strcasecmp(line, "RPM") == 0) {
    remoteHoldValues(g_remote.speed, atoi(args), g_remote.gear, g_remote.hb);
    ok();
  } else if (strcasecmp(line, "GEAR") == 0) {
    remoteHoldValues(g_remote.speed, g_remote.rpm, parseGear(args),
                     g_remote.hb);
    ok();
  } else if (strcasecmp(line, "HB") == 0) {
    remoteHoldValues(g_remote.speed, g_remote.rpm, g_remote.gear, isOn(args));
    ok();
  } else if (strcasecmp(line, "SET") == 0) {
    handleSet(args);
  } else if (strcasecmp(line, "DIAG") == 0) {
    if (*args == 0) {
      serialPrintDiagLine();
    } else if (isOn(args)) {
      g_remote.diagStream = true;
      serialPrintDiagLine();
      ok();
    } else if (isOff(args)) {
      g_remote.diagStream = false;
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "STATS") == 0) {
    if (strcasecmp(args, "SAVE") == 0) {
      statsSave();
      ok();
    } else {
      printStatsLine();
    }
  } else if (strcasecmp(line, "TRIP") == 0) {
    char *sub = strtok(args, " \t");
    char *which = strtok(nullptr, " \t");
    if (sub && strcasecmp(sub, "RESET") == 0) {
      statsResetTrip(which ? which[0] : 'A');
      printStatsLine();
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "SVC") == 0) {
    char *sub = strtok(args, " \t");
    char *val = strtok(nullptr, " \t");
    if (sub && strcasecmp(sub, "RESET") == 0) {
      statsResetService();
      printStatsLine();
      ok();
    } else if (sub && strcasecmp(sub, "SET") == 0 && val) {
      g_ui.serviceIntHr = (uint16_t)atoi(val);
      uiCfgSanitize(g_ui);
      uiCfgSave();
      printStatsLine();
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "HOURS") == 0) {
    char *sub = strtok(args, " \t");
    char *val = strtok(nullptr, " \t");
    if (sub && strcasecmp(sub, "SET") == 0 && val) {
      statsSetEngineTenths((uint32_t)atol(val));
      printStatsLine();
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "ODO") == 0) {
    char *sub = strtok(args, " \t");
    char *val = strtok(nullptr, " \t");
    if (sub && strcasecmp(sub, "SET") == 0 && val) {
      statsSetOdoTenthsKm((uint32_t)atol(val));
      printStatsLine();
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "SCREEN") == 0) {
    const int sc = atoi(args);
    if (sc >= 0 && sc < (int)SCREEN_COUNT) {
      g_remote.screen = (uint8_t)sc;
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "WIDGET") == 0) {
    const int wm = atoi(args);
    if (wm >= 0 && wm < (int)WIDGET_COUNT) {
      g_ui.widgetMode = (uint8_t)wm;
      g_remote.uiCfgGen++;
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "TH") == 0) {
    if (serialThemeApply(args)) {
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "THEME") == 0) {
    const int th = atoi(args);
    if (th >= 0 && th < (int)THEME_COUNT) {
      g_ui.themeId = (uint8_t)th;
      g_remote.uiDirty = true;
      g_remote.uiCfgGen++;
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "NIGHT") == 0) {
    if (isOn(args)) {
      backlightSetNightOverride(true);
      ok();
    } else if (isOff(args)) {
      backlightSetNightOverride(false);
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "BRIGHT") == 0) {
    const int pct = atoi(args);
    if (pct >= 5 && pct <= 100) {
      if (backlightIsNightActive()) {
        g_ui.brightNight = (uint8_t)pct;
      } else {
        g_ui.brightDay = (uint8_t)pct;
      }
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "BTN") == 0) {
    if (strcasecmp(args, "1") == 0) {
      buttonsInject(BTN1_SHORT);
      ok();
    } else if (strcasecmp(args, "1L") == 0) {
      buttonsInject(BTN1_LONG);
      ok();
    } else if (strcasecmp(args, "2") == 0) {
      buttonsInject(BTN2_SHORT);
      ok();
    } else if (strcasecmp(args, "2L") == 0) {
      buttonsInject(BTN2_LONG);
      ok();
    } else if (strcasecmp(args, "BOTH") == 0) {
      buttonsInject(BTN_BOTH_LONG);
      ok();
    } else {
      Serial.println(F("ERR"));
    }
  } else if (strcasecmp(line, "LOG") == 0) {
    handleLogCmd(args);
  } else if (strcasecmp(line, "LOGO") == 0) {
    handleLogoCmd(args);
  } else if (strcasecmp(line, "UI") == 0) {
    if (strcasecmp(args, "DUMP") == 0) {
      serialUiDump();
    } else if (strcasecmp(args, "GET") == 0 || *args == 0) {
      serialUiPrint();
    } else if (strcasecmp(args, "RESET") == 0) {
      uiCfgReset();
      uiCfgErase();
      g_remote.uiDirty = true;
      g_remote.uiCfgGen++;
      ok();
    } else if (strcasecmp(args, "SAVE") == 0) {
      uiCfgSave();
      ok();
    } else if (strcasecmp(args, "LOAD") == 0) {
      if (uiCfgLoad()) {
        g_remote.uiDirty = true;
        g_remote.uiCfgGen++;
        ok();
      } else {
        Serial.println(F("ERR"));
      }
    } else if (serialUiApply(args)) {
      ok();
    }
  } else {
    Serial.println(F("ERR"));
  }
}
