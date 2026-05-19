#include "sensors/BagSensor.h"
#include "Config.h"
#include <Wire.h>
#include <VL53L0X.h>

static VL53L0X tof;

bool BagSensor::begin() {
  tof.setTimeout(200);
  available_ = tof.init();
  if (available_) {
    tof.startContinuous(100);  // lettura continua ogni 100 ms
    Serial.println(F("[BAG] VL53L0X trovato"));
  } else {
    Serial.println(F("[BAG] VL53L0X NON trovato — sacca vuota"));
  }
  return available_;
}

void BagSensor::update() {
  if (!available_) return;
  uint16_t d = tof.readRangeContinuousMillimeters();
  if (tof.timeoutOccurred()) return;
  distMm_ = d;

  // Mappa distanza in percentuale di riempimento
  if (distMm_ >= DIST_EMPTY_MM) {
    percent_ = 0;
  } else if (distMm_ <= DIST_FULL_MM) {
    percent_ = 100;
  } else {
    percent_ = (uint8_t)((float)(DIST_EMPTY_MM - distMm_) /
                          (float)(DIST_EMPTY_MM - DIST_FULL_MM) * 100.0f);
  }
}

bool BagSensor::isFull() const {
  return available_ && distMm_ <= thresholds::BAG_FULL_MM;
}
