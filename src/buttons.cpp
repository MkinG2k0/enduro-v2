#include "buttons.h"

#include "pins.h"

static constexpr uint16_t kDebounceMs = 35;
static constexpr uint16_t kLongPressMs = 750;

struct BtnState {
  uint8_t pin;
  bool lastRaw;
  bool stable;
  bool longFired;
  uint32_t rawChangedMs;
  uint32_t pressedAtMs;
};

static BtnState g_b1 = {PIN_BTN_NEXT, false, false, false, 0, 0};
static BtnState g_b2 = {PIN_BTN_MODE, false, false, false, 0, 0};
static bool g_bothFired = false;
static uint32_t g_bothSinceMs = 0;
static BtnEvent g_injected = BTN_NONE;

static bool updateBtn(BtnState &b, uint32_t now, bool &shortReleased,
                      bool &longTriggered) {
  shortReleased = false;
  longTriggered = false;
  const bool raw = (digitalRead(b.pin) == LOW);
  if (raw != b.lastRaw) {
    b.lastRaw = raw;
    b.rawChangedMs = now;
  }
  if ((now - b.rawChangedMs) >= kDebounceMs && raw != b.stable) {
    b.stable = raw;
    if (b.stable) {
      b.pressedAtMs = now;
      b.longFired = false;
    } else {
      if (!b.longFired) {
        shortReleased = true;
      }
      b.longFired = false;
    }
  }
  if (b.stable && !b.longFired && (now - b.pressedAtMs) >= kLongPressMs) {
    b.longFired = true;
    longTriggered = true;
  }
  return b.stable;
}

void buttonsBegin() {
  pinMode(PIN_BTN_NEXT, INPUT_PULLUP);
  pinMode(PIN_BTN_MODE, INPUT_PULLUP);
  const uint32_t now = millis();
  g_b1 = {PIN_BTN_NEXT, false, false, false, now, 0};
  g_b2 = {PIN_BTN_MODE, false, false, false, now, 0};
  g_bothFired = false;
  g_bothSinceMs = 0;
  g_injected = BTN_NONE;
}

void buttonsInject(BtnEvent ev) { g_injected = ev; }

uint8_t buttonsReadMask() {
  uint8_t m = 0;
  if (digitalRead(PIN_BTN_NEXT) == LOW) {
    m |= 1u;
  }
  if (digitalRead(PIN_BTN_MODE) == LOW) {
    m |= 2u;
  }
  return m;
}

BtnEvent buttonsPoll() {
  if (g_injected != BTN_NONE) {
    const BtnEvent ev = g_injected;
    g_injected = BTN_NONE;
    return ev;
  }

  const uint32_t now = millis();
  bool s1 = false, l1 = false;
  bool s2 = false, l2 = false;
  const bool d1 = updateBtn(g_b1, now, s1, l1);
  const bool d2 = updateBtn(g_b2, now, s2, l2);

  if (d1 && d2) {
    if (g_bothSinceMs == 0) {
      g_bothSinceMs = now;
    }
    if (!g_bothFired && (now - g_bothSinceMs) >= kLongPressMs) {
      g_bothFired = true;
      g_b1.longFired = true;
      g_b2.longFired = true;
      return BTN_BOTH_LONG;
    }
    return BTN_NONE;
  } else {
    g_bothSinceMs = 0;
    if (!d1 && !d2) {
      g_bothFired = false;
    }
  }

  if (g_bothFired) {
    return BTN_NONE;
  }

  if (l1) {
    return BTN1_LONG;
  }
  if (l2) {
    return BTN2_LONG;
  }
  if (s1) {
    return BTN1_SHORT;
  }
  if (s2) {
    return BTN2_SHORT;
  }
  return BTN_NONE;
}
