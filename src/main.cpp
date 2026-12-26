/**
 * Enduro — rider cluster (Pro Micro RP2040 + GC9B72 360×360)
 * Display: LovyanGFX fillArc on SPI1 (SCK=GP14, MOSI=GP15).
 */

#include <Arduino.h>

#include "lgfx_enduro.h"
#include "pins.h"
#include "remote.h"
#include "serial_cmd.h"
#include "ui.h"
#include "ui_config.h"

static Tft tft;
static uint32_t lastUiMs = 0;
static uint32_t lastLogMs = 0;
static bool uiArcBusy = false;
static bool tftReady = false;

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
    delay(60);
    digitalWrite(PIN_STATUS_LED, LOW);
    delay(60);
  }
}

void setup() {
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.wdt_begin(4000);
#endif

  Serial.begin(115200);
  delay(100);
  Serial.println(F(ENDURO_FW_VERSION));
  Serial.println(F("usb ok"));
  blink(2);

  remoteBegin();
  uiCfgLoad();
  Serial.println(F("sensors ok"));

  pinMode(PIN_TFT_BLK, OUTPUT);
  digitalWrite(PIN_TFT_BLK, LOW);

  if (!tft.init()) {
    Serial.println(F("tft init fail"));
  }
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.wdt_reset();
#endif
  tft.setRotation(g_ui.rotation);
  tft.setColorDepth(16);
  Serial.println(F("tft lgfx"));

  digitalWrite(PIN_TFT_BLK, HIGH);
  tft.fillScreen(COL_BG);

  uiBegin(tft);
  uiBootAnim(tft, PIN_TFT_BLK);
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.wdt_reset();
#endif
  tftReady = true;

  int speed = 0;
  int rpm = 0;
  int gear = 0;
  bool hb = false;
  remoteRead(speed, rpm, gear, hb);
  uiUpdate(speed, rpm, gear, hb, true);
  digitalWrite(PIN_STATUS_LED, HIGH);
  Serial.println(F("ready"));
}

void loop() {
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.wdt_reset();
#endif
  serialCmdPoll();
  remoteTick();

  if (!tftReady) {
    return;
  }

  const uint32_t now = millis();
  int speed = 0;
  int rpm = 0;
  int gear = 0;
  bool hb = false;
  remoteRead(speed, rpm, gear, hb);

  if (g_remote.uiDirty) {
    g_remote.uiDirty = false;
    uiReload();
    uiArcBusy = uiUpdate(speed, rpm, gear, hb, true);
    lastUiMs = now;
  } else {
    static constexpr uint16_t kUiFrameMs = 16;
    if (now - lastUiMs >= kUiFrameMs) {
      lastUiMs = now;
      uiArcBusy = uiUpdate(speed, rpm, gear, hb, false);
    }
  }

  if (now - lastLogMs >= 500) {
    lastLogMs = now;
    if (Serial && Serial.availableForWrite() >= 32) {
      logStatus(speed, rpm, gear, hb);
    }
  }
}
