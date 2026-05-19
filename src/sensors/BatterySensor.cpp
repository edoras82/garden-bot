#include "sensors/BatterySensor.h"
#include "Config.h"
#include <Wire.h>
#include <Adafruit_INA219.h>

static Adafruit_INA219 ina219(i2c_addr::INA219);

bool BatterySensor::begin() {
  available_ = ina219.begin();
  if (available_) {
    Serial.println(F("[BAT] INA219 trovato"));
  } else {
    Serial.println(F("[BAT] INA219 NON trovato — batteria 100%"));
  }
  return available_;
}

void BatterySensor::update() {
  if (!available_) return;
  voltage_ = ina219.getBusVoltage_V();
  current_ = ina219.getCurrent_mA();
  percent_ = voltageToPercent(voltage_);
}

bool BatterySensor::isLow() const {
  return percent_ < thresholds::BATTERY_LOW_PCT;
}

// Curva lineare LiFePO4 24V (4s): 28.8V=100%, 20V=0%
float BatterySensor::voltageToPercent(float v) {
  constexpr float VMAX = 28.8f;
  constexpr float VMIN = 20.0f;
  float pct = (v - VMIN) / (VMAX - VMIN) * 100.0f;
  if (pct > 100.0f) pct = 100.0f;
  if (pct <   0.0f) pct =   0.0f;
  return pct;
}
