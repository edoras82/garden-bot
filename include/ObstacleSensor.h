#pragma once

#include <stdint.h>

// HC-SR04 ultrasonic range finder.
class ObstacleSensor {
 public:
  ObstacleSensor(uint8_t trigPin, uint8_t echoPin);

  void begin();

  // Returns distance in cm, or cfg::SONAR_MAX_RANGE_CM when no echo.
  float readDistanceCm();

  bool obstacleAhead();

 private:
  uint8_t trigPin_;
  uint8_t echoPin_;
};
