/**
 * Multi-theme engine for Enduro v2 (GC9B72 360×360 on RP2040 Core 1).
 * Provides 7 curated visual themes (Apex Halo, Tactical Pill, Pixel Pods,
 * Rally Horizon, Neon Split, Pixel 8-Bit, Nothing Glyph) with RGB565 LUT
 * gradients, smooth EMA damping, gear-shift micro-animations, and unified
 * ThemeStyle palette for Trip & Diag.
 */
#pragma once

#include <Arduino.h>

#include "cluster_ipc.h"
#include "lgfx_enduro.h"
#include "ui_config.h"

struct ThemeStyle {
  uint16_t bg;
  uint16_t surface;
  uint16_t surfaceAlt;
  uint16_t border;
  uint16_t ring;
  uint16_t track;
  uint16_t text;
  uint16_t dim;
  uint16_t accent;
  uint16_t ok;
  uint16_t warn;
  uint16_t err;
  uint16_t hb;
  uint8_t cardRadius;
  bool bezelTicks;
  bool splitBars;
  bool headerPill;
  bool solidHeaderBar;
};

/** Returns built-in default style for a theme (ignores custom overrides). */
ThemeStyle uiThemeBaseStyle(uint8_t themeId);

/** Returns unified visual style for the active theme (with custom overrides applied). */
ThemeStyle uiThemeStyle(uint8_t themeId);

/** RGB565 linear color interpolation (t in 0..255). */
uint16_t uiColorLerp565(uint16_t c0, uint16_t c1, uint8_t t);

/** Shared widget text & color formatter for all themes. */
void uiThemeFormatWidget(uint8_t mode, const StatsView &st,
                         const ThemeStyle &th, char *out, size_t cap,
                         char *lblOut, size_t lblCap, uint16_t &colOut);

/** Release cached sprites & reset incremental state (called on theme/screen switch). */
void uiThemesReset();

/** Draw static chrome for active theme (Main screen, themeId 1..7). */
void uiThemeDrawChrome(Tft &tft, uint8_t themeId);

/** Update active theme Main screen (themeId 1..7). Returns true while animating. */
bool uiThemeUpdateMain(Tft &tft, const ClusterSnapshot &snap, bool force);

/** Draw decorative theme bezel ticks/bars (shared by Main, Trip, Diag). */
void uiThemeDrawBezelDecor(Tft &tft, uint8_t themeId);
