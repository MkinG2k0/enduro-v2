/**
 * GC9B72 360×360 round TFT — Adafruit_SPITFT driver.
 * Init sequence from xboot fb-gc9b72.c / MaliosDark Arduino_GC9B72 (MIT).
 */
#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SPITFT.h>
#include <Adafruit_SPITFT_Macros.h>
#include <Arduino.h>
#include <SPI.h>

#define GC9B72_TFTWIDTH 360
#define GC9B72_TFTHEIGHT 360

class Adafruit_GC9B72 : public Adafruit_SPITFT {
public:
  Adafruit_GC9B72(int16_t cs, int16_t dc, int16_t mosi, int16_t sclk,
                  int16_t rst = -1, int16_t miso = -1);
  Adafruit_GC9B72(int16_t cs, int16_t dc, int16_t rst = -1);
#if !defined(ESP8266)
  Adafruit_GC9B72(SPIClass *spiClass, int16_t dc, int16_t cs = -1,
                  int16_t rst = -1);
#endif

  void begin(uint32_t freq = 0);
  void setRotation(uint8_t r);
  void invertDisplay(bool invert);
  void setAddrWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
};
