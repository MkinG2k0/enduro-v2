/**
 * USB smoke test — Serial + LED GP17 only.
 * pio run -e usb_smoke
 */
#include <Arduino.h>

static constexpr int PIN_STATUS_LED = 17;

void setup() {
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);
  Serial.begin(115200);
  delay(500);
  Serial.println(F("enduro usb_smoke ok"));
}

void loop() {
  digitalWrite(PIN_STATUS_LED, HIGH);
  delay(250);
  digitalWrite(PIN_STATUS_LED, LOW);
  delay(250);
  Serial.println(F("ping"));
}
