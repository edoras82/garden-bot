#include "sensors/IMUSensor.h"
#include "Config.h"
#include <Wire.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>

static Adafruit_BNO055 bno(55, i2c_addr::BNO055);

bool IMUSensor::begin() {
  available_ = bno.begin();
  if (available_) {
    bno.setExtCrystalUse(true);
    Serial.println(F("[IMU] BNO055 trovato"));
  } else {
    Serial.println(F("[IMU] BNO055 NON trovato — heading = 0"));
  }
  return available_;
}

void IMUSensor::update() {
  if (!available_) return;

  sensors_event_t event;
  bno.getEvent(&event);
  heading_ = event.orientation.x;  // 0-360 gradi

  // Calibrazione: 3 significa pienamente calibrato
  uint8_t sys, gyro, accel, mag;
  bno.getCalibration(&sys, &gyro, &accel, &mag);
  calibrated_ = (sys >= 2);
}

// Ritorna differenza angolare normalizzata in [-180, +180]
float IMUSensor::deltaFrom(float refDeg) const {
  float diff = heading_ - refDeg;
  while (diff >  180.0f) diff -= 360.0f;
  while (diff < -180.0f) diff += 360.0f;
  return diff;
}
