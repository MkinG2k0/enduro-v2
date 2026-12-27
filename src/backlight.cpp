#include "backlight.h"

#include "pins.h"
#include "ui_config.h"

static bool g_blReady = false;
static bool g_nightActive = false;
static float g_currentLevel = 0.0f;
static uint32_t g_lastTickMs = 0;

static uint8_t pctToPwm(uint8_t pct) {
  if (pct == 0) {
    return 0;
  }
  if (pct >= 100) {
    return 255;
  }
  /* Perceptual gamma (~1.8) so 20-35% is comfortable at night. */
  const float norm = (float)pct * 0.01f;
  const float curved = norm * norm * 0.65f + norm * 0.35f;
  int pwm = (int)(curved * 255.0f + 0.5f);
  if (pwm < 8) {
    pwm = 8;
  }
  if (pwm > 255) {
    pwm = 255;
  }
  return (uint8_t)pwm;
}

void backlightBegin() {
  pinMode(PIN_TFT_BLK, OUTPUT);
#if defined(ARDUINO_ARCH_RP2040)
  analogWriteFreq(1000);
  analogWriteRange(255);
#endif
  g_nightActive = g_ui.nightMode;
  const uint8_t pct = g_nightActive ? g_ui.brightNight : g_ui.brightDay;
  g_currentLevel = (float)pct;
  analogWrite(PIN_TFT_BLK, pctToPwm(pct));
  g_lastTickMs = millis();
  g_blReady = true;
}

void backlightForceOff() {
  pinMode(PIN_TFT_BLK, OUTPUT);
  analogWrite(PIN_TFT_BLK, 0);
  g_currentLevel = 0.0f;
}

void backlightSetNightOverride(bool night) {
  g_ui.nightMode = night;
  g_nightActive = night;
}

bool backlightIsNightActive() { return g_nightActive; }

uint8_t backlightCurrentPct() {
  int v = (int)(g_currentLevel + 0.5f);
  if (v < 0) {
    v = 0;
  }
  if (v > 100) {
    v = 100;
  }
  return (uint8_t)v;
}

void backlightTick(bool highBeamOn) {
  if (!g_blReady) {
    return;
  }
  const uint32_t now = millis();
  if ((now - g_lastTickMs) < 20) {
    return;
  }
  g_lastTickMs = now;

  g_nightActive = g_ui.nightMode || (g_ui.nightAutoHb && highBeamOn);
  const uint8_t targetPct = g_nightActive ? g_ui.brightNight : g_ui.brightDay;
  const float diff = (float)targetPct - g_currentLevel;
  if (diff > 2.5f) {
    g_currentLevel += 2.5f;
  } else if (diff < -2.5f) {
    g_currentLevel -= 2.5f;
  } else {
    g_currentLevel = (float)targetPct;
  }
  analogWrite(PIN_TFT_BLK, pctToPwm((uint8_t)(g_currentLevel + 0.5f)));
}
