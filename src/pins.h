/**
 * Pro Micro RP2040 pin map (silkscreen = GPIO).
 *
 * Bike: GP0…GP9 consecutive.
 * TFT: HW SPI1 — SCK/MOSI MUST be SPI-capable pins on RP2040:
 *   SPI1 SCK ∈ {10,14,26}, MOSI ∈ {11,15,27}
 * Soft-SPI-any-GPIO worked but was too slow for 360×360.
 */
#pragma once

#include <Arduino.h>

/* ---- bike / PC817 ---- */
static constexpr int PIN_RPM = 0;
static constexpr int PIN_SPEED = 1;
static constexpr int PIN_GEAR_1 = 2;
static constexpr int PIN_GEAR_2 = 3;
static constexpr int PIN_GEAR_3 = 4;
static constexpr int PIN_GEAR_4 = 5;
static constexpr int PIN_GEAR_5 = 6;
static constexpr int PIN_GEAR_6 = 7;
static constexpr int PIN_GEAR_N = 8;
static constexpr int PIN_HIGH_BEAM = 9;

/* ---- handlebar menu buttons (active LOW → GND) ---- */
static constexpr int PIN_BTN_NEXT = 10; /* Screen switch / Long: Day-Night */
static constexpr int PIN_BTN_MODE = 11; /* Widget switch / Long: Reset/Action */

/* ---- GC9B72 SPI TFT (SPI1) ---- */
static constexpr int PIN_TFT_CS = 12;
static constexpr int PIN_TFT_DC = 13;
static constexpr int PIN_TFT_SCK = 14;  /* SPI1 SCK */
static constexpr int PIN_TFT_MOSI = 15; /* SPI1 TX  */
static constexpr int PIN_TFT_RST = 16;
static constexpr int PIN_TFT_BLK = 18;

/* Onboard status LED on many Pro Micro RP2040 clones */
static constexpr int PIN_STATUS_LED = 17;
