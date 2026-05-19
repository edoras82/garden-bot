#include "ObstacleSensor.h"

#include <Arduino.h>

#include "Config.h"

ObstacleSensor::ObstacleSensor(uint8_t trigPin, uint8_t echoPin)
    : trigPin_(trigPin), echoPin_(echoPin) {}

void ObstacleSensor::begin() {
  pinMode(trigPin_, OUTPUT);
  pinMode(echoPin_, INPUT);
  digitalWrite(trigPin_, LOW);
}

float ObstacleSensor::readDistanceCm() {
  digitalWrite(trigPin_, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin_, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin_, LOW);

  // Timeout sized to the max range round-trip (~58 us per cm).
  const unsigned long timeoutUs =
      static_cast<unsigned long>(cfg::SONAR_MAX_RANGE_CM * 58.0f) + 1000UL;
  unsigned long durationUs = pulseIn(echoPin_, HIGH, timeoutUs);
  if (durationUs == 0) return cfg::SONAR_MAX_RANGE_CM;

  float distance = durationUs / 58.0f;
  if (distance > cfg::SONAR_MAX_RANGE_CM) return cfg::SONAR_MAX_RANGE_CM;
  return distance;
}

bool ObstacleSensor::obstacleAhead() {
  return readDistanceCm() < cfg::OBSTACLE_DISTANCE_CM;
}
