#include "sensors/ObstacleSensor.h"
#include "Config.h"
#include <Arduino.h>

// Strutture di mappatura pin per iterazione su tutti i sensori
static const uint8_t TRIG_PINS[ObstacleSensor::COUNT] = {
  sonar_pins::FRONT_TRIG, sonar_pins::BACK_TRIG,
  sonar_pins::LEFT_TRIG,  sonar_pins::RIGHT_TRIG,
  sonar_pins::DIAG_L_TRIG, sonar_pins::DIAG_R_TRIG
};
static const uint8_t ECHO_PINS[ObstacleSensor::COUNT] = {
  sonar_pins::FRONT_ECHO, sonar_pins::BACK_ECHO,
  sonar_pins::LEFT_ECHO,  sonar_pins::RIGHT_ECHO,
  sonar_pins::DIAG_L_ECHO, sonar_pins::DIAG_R_ECHO
};

void ObstacleSensor::begin() {
  for (int i = 0; i < COUNT; i++) {
    pinMode(TRIG_PINS[i], OUTPUT);
    digitalWrite(TRIG_PINS[i], LOW);
    pinMode(ECHO_PINS[i], INPUT);
    distances_[i] = thresholds::SONAR_MAX_CM;
  }
}

// Misura singolo sensore con pulseIn (timeout 5 ms → max ~85 cm)
float ObstacleSensor::pingCm(uint8_t trigPin, uint8_t echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 5000);  // µs
  if (duration == 0) return thresholds::SONAR_MAX_CM;
  return (duration / 2.0f) * 0.0343f;  // cm
}

// Aggiorna tutti e 6 i sensori sequenzialmente (~60 ms totale)
void ObstacleSensor::update() {
  for (int i = 0; i < COUNT; i++) {
    distances_[i] = pingCm(TRIG_PINS[i], ECHO_PINS[i]);
    delay(5);  // pausa inter-sensore per evitare risonanze acustiche
  }
}

bool ObstacleSensor::obstacleAhead() const {
  return distances_[FRONT] < thresholds::OBSTACLE_FRONT_CM;
}

bool ObstacleSensor::wallLeft() const {
  return distances_[LEFT] < thresholds::WALL_FOLLOW_CM;
}

bool ObstacleSensor::wallRight() const {
  return distances_[RIGHT] < thresholds::WALL_FOLLOW_CM;
}

bool ObstacleSensor::wallDiagLeft() const {
  return distances_[DIAG_L] < thresholds::CORNER_DETECT_CM;
}

bool ObstacleSensor::wallDiagRight() const {
  return distances_[DIAG_R] < thresholds::CORNER_DETECT_CM;
}

bool ObstacleSensor::cornerLeft() const {
  return wallLeft() && wallDiagLeft();
}

bool ObstacleSensor::cornerRight() const {
  return wallRight() && wallDiagRight();
}
