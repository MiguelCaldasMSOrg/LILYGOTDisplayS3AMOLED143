// LILYGO T-Display S3 AMOLED 1.43: Wi-Fi setup by touch and scaffolding for every on-board device.
#include <Arduino.h>

#include "app.h"
#include "console.h"

void setup() {
  Serial.begin(115200);
  app::begin();
  Serial.println("Ready. Send \"help\" for the console commands.");
}

void loop() {
  app::update();
  console::update();
  delay(5);
}
