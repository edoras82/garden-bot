#include <Arduino.h>
#include "RobotController.h"

// Istanza globale del robot (static per evitare inizializzazione dinamica)
static RobotController robot;

void setup() {
  robot.begin();
}

void loop() {
  robot.update(millis());
}
