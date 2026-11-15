/**
 * GC9B72 text test — SPI1 HW (SCK=14 MOSI=15).
 */
#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <SPI.h>

#include "Adafruit_GC9B72.h"
#include "pins.h"

static Adafruit_GC9B72 *tft = nullptr;

static void spi1BindTft() {
  SPI1.setRX(NOPIN);
  SPI1.setSCK(PIN_TFT_SCK);
  SPI1.setTX(PIN_TFT_MOSI);
}

void setup() {
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);

  Serial.begin(115200);
  delay(800);
  Serial.println(F("tft_text_test spi1"));

  pinMode(PIN_TFT_BLK, OUTPUT);
  digitalWrite(PIN_TFT_BLK, HIGH);

  spi1BindTft();
  SPI1.begin(false);
  spi1BindTft();

  tft = new Adafruit_GC9B72(&SPI1, PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_RST);
  tft->begin(32000000);
  spi1BindTft();
  tft->setSPISpeed(32000000);
  tft->setRotation(0);

  tft->fillScreen(0x001F);
  delay(150);
  tft->fillScreen(0x0000);
  tft->setTextColor(0xFFFF);
  tft->setTextSize(3);
  tft->setCursor(40, 140);
  tft->print(F("ENDURO"));
  tft->setTextSize(2);
  tft->setCursor(40, 200);
  tft->print(F("SPI1 OK"));
  tft->drawRect(10, 10, 340, 340, 0x07E0);
  Serial.println(F("drawn"));
}

void loop() {
  digitalWrite(PIN_STATUS_LED, HIGH);
  delay(400);
  digitalWrite(PIN_STATUS_LED, LOW);
  delay(400);
}
