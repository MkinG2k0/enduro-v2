/**
 * Lockstep strip-based screen capture for RP2040 (Core 1 renders into a
 * 360x40 RGB565 strip panel -> Core 0 RLE-compresses and streams over USB).
 * Zero SPI MISO wiring required; zero flicker on the physical GC9B72 panel.
 */
#pragma once

#include <Arduino.h>

#include "cluster_ipc.h"
#include "lgfx_enduro.h"

/** Core 0: request a screen capture (scale: 1 = 360x360 lossless, 2 = 180x180 fast). */
bool screenCaptureRequest(uint8_t scale);

/** Core 0: call every loop() iteration to stream ready bands over USB Serial. */
void screenCapturePollCore0();

/** Core 0: true while a capture transfer is active. */
bool screenCaptureBusy();

/** Core 1: call in loop1() — renders requested strip(s) when signaled by Core 0. */
bool screenCaptureTickCore1(Tft &tft, const ClusterSnapshot &snap);
