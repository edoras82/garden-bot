#include <Arduino.h>

#include "Config.h"
#include "RobotController.h"

RobotController robot;

void setup() {
  Serial.begin(cfg::SERIAL_BAUD);
  delay(200);
  robot.begin();
}

void loop() {
  robot.update(millis());
}
