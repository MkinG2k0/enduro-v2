/**
 * LovyanGFX device — GC9B72 360×360 on RP2040 SPI1.
 */
#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "pins.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_GC9B72 _panel;
  lgfx::Bus_SPI _bus;

public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host = 1; /* SPI1 */
      cfg.spi_mode = 0;
      /* RP2040 @ 133 MHz: fapb=66.5 MHz, div=0 -> 66.5 MHz max HW SPI1. */
      cfg.freq_write = 66500000;
      cfg.freq_read = 20000000;
      cfg.pin_sclk = PIN_TFT_SCK;
      cfg.pin_mosi = PIN_TFT_MOSI;
      cfg.pin_miso = -1;
      cfg.pin_dc = PIN_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs = PIN_TFT_CS;
      cfg.pin_rst = PIN_TFT_RST;
      cfg.pin_busy = -1;
      cfg.panel_width = 360;
      cfg.panel_height = 360;
      cfg.memory_width = 360;
      cfg.memory_height = 360;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.readable = false;
      cfg.invert = false;
      /* Panel wants BGR — without this WARN=cyan, RED=blue, HB=gold. */
      cfg.rgb_order = true;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel.config(cfg);
    }
    setPanel(&_panel);
  }
};

using Tft = LGFX;
