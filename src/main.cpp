/**
 * Enduro v4.0.0 — Dual-Core Rider Cluster (Pro Micro RP2040 16MB + GC9B72 360×360)
 *
 * Core 0 (setup/loop):
 *   - RPM / SPEED interrupts & filtering, Gears, High Beam, 2x Handlebar Buttons
 *   - Hour Meter, Service Reminders, ODO/Trip A/B, Trip Computer (LittleFS)
 *   - 16 MB Flash Telemetry Blackbox (LittleFS)
 *   - PWM Backlight (GP18) Day/Night
 *   - USB Serial & Enduro Studio bidirectional protocol
 *
 * Core 1 (setup1/loop1):
 *   - Dedicated GC9B72 HW SPI1 rendering (60 FPS, zero Serial/Flash jitter)
 *   - Smooth anti-aliased fonts, icons, custom RAM-cached boot logo, 3 screens
 */

#include <Arduino.h>

#include "backlight.h"
#include "blackbox.h"
#include "boot_logo.h"
#include "buttons.h"
#include "cluster_ipc.h"
#include "gear_inputs.h"
#include "high_beam.h"
#include "lgfx_enduro.h"
#include "pins.h"
#include "remote.h"
#include "rpm.h"
#include "screen_capture.h"
#include "serial_cmd.h"
#include "serial_dispatch.h"
#include "speed.h"
#include "stats.h"
#include "ui.h"
#include "ui_config.h"

/* External helper from serial_dispatch.cpp */
void serialPrintDiagLine();

/* ---- Dual-core shared IPC ---- */
#if defined(ARDUINO_ARCH_RP2040)
/* Give Core 1 a dedicated 8 KB stack for smooth 8-bit VLW anti-aliased fonts. */
bool core1_separate_stack = true;
mutex_t g_ipcMutex;
#endif
ClusterSnapshot g_ipcSnap = {};
volatile bool g_core0Ready = false;
volatile bool g_core1DisplayOn = false;
volatile uint32_t g_core1HeartbeatMs = 0;

/* Core 1 display instance */
static Tft tft;

/* Core 0 timers */
static uint32_t lastLogMs = 0;
static uint32_t lastDiagMs = 0;
static uint32_t lastSnapMs = 0;

static void logStatus(int speed, int rpm, int gear, bool hb) {
  Serial.print(speed);
  Serial.print(' ');
  Serial.print(rpm);
  Serial.print(' ');
  Serial.print(gear);
  Serial.print(' ');
  Serial.print(hb ? 1 : 0);
  Serial.print(' ');
  Serial.print(g_remote.bike ? 1 : 0);
  Serial.print(' ');
  Serial.println(g_remote.usb ? 1 : 0);
}

static void blink(uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    digitalWrite(PIN_STATUS_LED, HIGH);
    delay(50);
    digitalWrite(PIN_STATUS_LED, LOW);
    delay(50);
  }
}

static void handleButtonEvent(BtnEvent ev) {
  switch (ev) {
  case BTN1_SHORT:
    g_remote.screen = (uint8_t)((g_remote.screen + 1u) % SCREEN_COUNT);
    break;
  case BTN1_LONG:
    backlightSetNightOverride(!backlightIsNightActive());
    break;
  case BTN2_SHORT:
    if (g_remote.screen == SCREEN_MAIN) {
      g_ui.widgetMode = (uint8_t)((g_ui.widgetMode + 1u) % WIDGET_COUNT);
    } else if (g_remote.screen == SCREEN_DIAG) {
      if (blackboxIsRecording()) {
        blackboxStop();
      } else {
        blackboxStart(true);
      }
    } else if (g_remote.screen == SCREEN_TRIP) {
      g_ui.widgetMode = (uint8_t)((g_ui.widgetMode + 1u) % WIDGET_COUNT);
    }
    break;
  case BTN2_LONG:
    if (g_remote.screen == SCREEN_MAIN) {
      if (g_ui.widgetMode == WIDGET_TRIP_A) {
        statsResetTrip('A');
      } else if (g_ui.widgetMode == WIDGET_TRIP_B) {
        statsResetTrip('B');
      } else if (g_ui.widgetMode == WIDGET_SERVICE) {
        statsResetService();
      } else if (g_ui.widgetMode == WIDGET_MAX_SPD ||
                 g_ui.widgetMode == WIDGET_RIDE_TIME) {
        statsResetTrip('S');
      }
    } else if (g_remote.screen == SCREEN_TRIP) {
      statsResetTrip('A');
    }
    break;
  case BTN_BOTH_LONG:
    g_remote.screen =
        (g_remote.screen == SCREEN_DIAG) ? SCREEN_MAIN : SCREEN_DIAG;
    break;
  case BTN_NONE:
  default:
    break;
  }
}

static void publishSnapshot(int speed, int rpm, int gear, bool hb) {
  ClusterSnapshot snap = {};
  snap.speed = speed;
  snap.rpm = rpm;
  snap.gear = gear;
  snap.hb = hb;
  snap.screen = g_remote.screen;
  snap.nightActive = backlightIsNightActive();
  snap.recActive = blackboxIsRecording();
  snap.bikeConnected = g_remote.bike;
  snap.usbConnected = g_remote.usb;
  snap.demoMode = g_remote.demo;
  snap.stats = statsGetView();
  snap.rpmHz = getRPMFrequency();
  snap.spdHz = getSpeedFrequency();
  snap.rpmPulses = getRPMTotalPulses();
  snap.spdPulses = getSpeedIsrPulses();
  snap.gearMask = g_gearInputs.readMask();
  snap.btnMask = buttonsReadMask();
  const BlackboxStatus bb = blackboxGetStatus();
  snap.fsFreeKB = bb.freeKB;
  snap.logFiles = bb.fileCount;
  snap.uiCfgGen = g_remote.uiCfgGen;
  snap.logoPreviewGen = g_remote.logoPreviewGen;
  ipcPublish(snap);
}

/* ==================== CORE 0: Sensors, Storage, Serial ==================== */
void setup() {
  ipcInit();
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.wdt_begin(5000);
#endif

  Serial.begin(115200);
  delay(80);
  Serial.println(F(ENDURO_FW_VERSION));
  Serial.println(F("usb ok"));
  blink(2);

  backlightForceOff();
  remoteBegin();
  buttonsBegin();
  uiCfgLoad();
  statsBegin();
  bootLogoLoad();
  blackboxBegin();
  backlightBegin();
  Serial.println(F("core0 ok"));

  int speed = 0, rpm = 0, gear = 0;
  bool hb = false;
  remoteRead(speed, rpm, gear, hb);
  publishSnapshot(speed, rpm, gear, hb);

  /* Signal Core 1 to initialize TFT & run boot animation */
  g_core0Ready = true;
  digitalWrite(PIN_STATUS_LED, HIGH);
  Serial.println(F("ready"));
}

void loop() {
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.wdt_reset();
#endif
  serialCmdPoll();
  screenCapturePollCore0();
  remoteTick();

  const BtnEvent ev = buttonsPoll();
  if (ev != BTN_NONE) {
    handleButtonEvent(ev);
  }

  int speed = 0, rpm = 0, gear = 0;
  bool hb = false;
  remoteRead(speed, rpm, gear, hb);

  const bool simulated = g_remote.demo || g_remote.hold;
  statsTick(speed, rpm, simulated);

  const StatsView st = statsGetView();
  if (g_core1DisplayOn) {
    backlightTick(hb);
  }
  blackboxTick(speed, rpm, gear, hb, st.svcDue, backlightIsNightActive(),
               st.tripAMeters, st.engineSec, simulated);

  const uint32_t now = millis();
  if ((now - lastSnapMs) >= 12 || g_remote.uiDirty) {
    if (g_remote.uiDirty) {
      g_remote.uiDirty = false;
      g_remote.uiCfgGen++;
    }
    lastSnapMs = now;
    publishSnapshot(speed, rpm, gear, hb);
  }

  if (g_remote.diagStream && !screenCaptureBusy() && (now - lastDiagMs) >= 200) {
    lastDiagMs = now;
    if (Serial && Serial.availableForWrite() >= 64) {
      serialPrintDiagLine();
    }
  }

  if (!screenCaptureBusy() && (now - lastLogMs) >= 500) {
    lastLogMs = now;
    if (Serial && Serial.availableForWrite() >= 32) {
      logStatus(speed, rpm, gear, hb);
    }
  }
}

/* ==================== CORE 1: Dedicated TFT Rendering ==================== */
#if defined(ARDUINO_ARCH_RP2040)
static uint32_t g_c1LastUiMs = 0;
static uint32_t g_c1UiGen = 0;
static uint32_t g_c1LogoGen = 0;
static bool g_c1TftReady = false;

void setup1() {
  while (!g_core0Ready) {
    delay(2);
  }

  if (!tft.init()) {
    g_c1TftReady = false;
    return;
  }
  tft.setRotation(g_ui.rotation);
  tft.setColorDepth(16);
  tft.fillScreen(COL_BG);

  uiBegin(tft);
  const ClusterSnapshot initSnap = ipcRead();
  g_c1UiGen = initSnap.uiCfgGen;
  g_c1LogoGen = initSnap.logoPreviewGen;

  /* Render clean zeroed dashboard while backlight is still 0%, then trigger
   * smooth fade-in on Core 0 and run automotive gauge-staging sweep. */
  ClusterSnapshot zeroSnap = initSnap;
  zeroSnap.screen = SCREEN_MAIN;
  zeroSnap.rpm = 0;
  zeroSnap.speed = 0;
  zeroSnap.gear = 0;
  zeroSnap.hb = false;
  zeroSnap.recActive = false;
  uiUpdateSnapshot(zeroSnap, true);
  g_core1DisplayOn = true;

  uiBootAnim(tft, initSnap);

  g_c1TftReady = true;
  uiUpdateSnapshot(ipcRead(), false);
  g_c1LastUiMs = millis();
}

void loop1() {
  g_core1HeartbeatMs = millis();
  if (!g_c1TftReady) {
    delay(50);
    return;
  }

  const ClusterSnapshot snap = ipcRead();

  if (screenCaptureTickCore1(tft, snap)) {
    delayMicroseconds(100);
    return;
  }

  if (snap.logoPreviewGen != g_c1LogoGen) {
    g_c1LogoGen = snap.logoPreviewGen;
    tft.waitDMA();
    tft.fillScreen(COL_BG);
    uiDrawBootLogoOnly(tft);
    delay(900);
    uiReload();
    uiUpdateSnapshot(ipcRead(), true);
    g_c1LastUiMs = millis();
    return;
  }

  if (snap.uiCfgGen != g_c1UiGen) {
    g_c1UiGen = snap.uiCfgGen;
    uiReload();
    uiUpdateSnapshot(snap, true);
    g_c1LastUiMs = millis();
    return;
  }

  const uint32_t now = millis();
  static constexpr uint16_t kUiFrameMs = 16;
  if ((now - g_c1LastUiMs) >= kUiFrameMs) {
    g_c1LastUiMs = now;
    uiUpdateSnapshot(snap, false);
  } else {
    delay(1);
  }
}
#endif
