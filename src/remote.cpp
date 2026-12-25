#include "remote.h"

#include "demo.h"
#include "gear_inputs.h"
#include "high_beam.h"
#include "rpm.h"
#include "source_mode.h"
#include "speed.h"
#include "ui_config.h"

RemoteState g_remote = {};

static bool g_sensorsOk = false;

static constexpr uint16_t BIKE_DETECT_DEBOUNCE_MS = 40;
static constexpr uint32_t BIKE_PULSE_THRESHOLD = 2;

static bool g_bikeLatched = false;
static uint32_t g_bikeLowSinceMs = 0;
static uint32_t g_rpmBasePulses = 0;
static uint32_t g_speedBasePulses = 0;

static void resetBikeDetect() {
  g_bikeLatched = false;
  g_bikeLowSinceMs = 0;
  g_rpmBasePulses = getRPMTotalPulses();
  g_speedBasePulses = getSpeedIsrPulses();
}

static bool updateBikeLatch() {
  if (g_bikeLatched) {
    return true;
  }
  if ((getRPMTotalPulses() - g_rpmBasePulses) >= BIKE_PULSE_THRESHOLD ||
      (getSpeedIsrPulses() - g_speedBasePulses) >= BIKE_PULSE_THRESHOLD) {
    g_bikeLatched = true;
    return true;
  }
  if (isBikeSignalLineActive()) {
    const uint32_t now = millis();
    if (g_bikeLowSinceMs == 0) {
      g_bikeLowSinceMs = now;
    }
    if ((now - g_bikeLowSinceMs) >= BIKE_DETECT_DEBOUNCE_MS) {
      g_bikeLatched = true;
      return true;
    }
  } else {
    g_bikeLowSinceMs = 0;
  }
  return false;
}

static void enterDemo() {
  g_remote.demo = true;
  g_remote.live = true;
  g_remote.hold = false;
  demoBegin();
  g_remote.speed = demoSpeedKmh();
  g_remote.rpm = demoRpm();
  g_remote.gear = demoGear();
  g_remote.hb = demoHighBeam();
}

static void enterProd() {
  g_remote.demo = false;
  g_remote.live = false;
  g_remote.hold = false;
}

static void applyAuto() {
  g_remote.bike = updateBikeLatch();
  g_remote.usb = isUsbConnected();
  if (g_remote.manual) {
    return;
  }
  if (g_remote.bike) {
    if (g_remote.demo || g_remote.live || g_remote.hold) {
      enterProd();
    }
    return;
  }
  if (g_remote.usb) {
    if (!g_remote.demo) {
      enterDemo();
    }
  } else if (g_remote.demo || g_remote.live) {
    enterProd();
  }
}

void remoteBegin() {
  g_remote = {};
  setupRPM();
  setupSpeed();
  setupHighBeam();
  g_sensorsOk = setupGearInputs();
  resetBikeDetect();

  /* Boot-time settle check so bike power-up never flashes DEMO. */
  bool allLow = true;
  for (uint8_t i = 0; i < 5; i++) {
    delay(2);
    if (!isBikeSignalLineActive()) {
      allLow = false;
      break;
    }
  }
  if (allLow) {
    g_bikeLatched = true;
  }

  demoBegin();
  applyAuto();
}

void remoteSetDemo(bool on) {
  g_remote.manual = true;
  if (on) {
    enterDemo();
  } else {
    enterProd();
  }
}

void remoteSetLive(bool on) {
  if (on) {
    g_remote.manual = true;
    g_remote.live = true;
    g_remote.demo = false;
    g_remote.hold = true;
  } else {
    g_remote.manual = false;
    g_remote.hold = false;
    applyAuto();
  }
}

void remoteSetAuto() {
  g_remote.manual = false;
  g_remote.hold = false;
  resetBikeDetect();
  applyAuto();
}

void remoteHoldValues(int speed, int rpm, int gear, bool hb) {
  if (speed < 0) {
    speed = 0;
  }
  if (speed > 999) {
    speed = 999;
  }
  if (rpm < 0) {
    rpm = 0;
  }
  if (rpm > UI_RPM_MAX) {
    rpm = UI_RPM_MAX;
  }
  if (gear < -1) {
    gear = -1;
  }
  if (gear > 6) {
    gear = 6;
  }
  g_remote.manual = true;
  g_remote.live = true;
  g_remote.hold = true;
  g_remote.demo = false;
  g_remote.speed = speed;
  g_remote.rpm = rpm;
  g_remote.gear = gear;
  g_remote.hb = hb;
}

void remoteTick() {
  applyAuto();

  if (g_remote.demo && !g_remote.hold) {
    demoUpdate();
    g_remote.speed = demoSpeedKmh();
    g_remote.rpm = demoRpm();
    g_remote.gear = demoGear();
    g_remote.hb = demoHighBeam();
    return;
  }
  if (g_remote.live || g_remote.hold) {
    return;
  }
  updateRPM();
  updateSpeed();
}

void remoteRead(int &speed, int &rpm, int &gear, bool &hb) {
  if (g_remote.demo || g_remote.live || g_remote.hold) {
    speed = g_remote.speed;
    rpm = g_remote.rpm;
    gear = g_remote.gear;
    hb = g_remote.hb;
    return;
  }
  speed = (int)(getSpeedKmh() + 0.5f);
  rpm = (int)(getRPM() + 0.5f);
  gear = g_sensorsOk ? g_gearInputs.readGearStable() : -1;
  hb = isHighBeamOn();
}
