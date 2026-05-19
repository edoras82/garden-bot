#pragma once
#include <Arduino.h>

// ================================================================
// BatterySensor — INA219 via I2C
// Monitora tensione e corrente della batteria LiFePO4 24V 10Ah
// Curve di scarica: 28.8V = 100%, 20V = 0%
// Se INA219 non disponibile → riporta 100% (sicuro)
// ================================================================

class BatterySensor {
public:
  bool begin();
  void update();

  float getVoltage()   const { return voltage_; }
  float getCurrent()   const { return current_; }  // mA
  float getPercent()   const { return percent_; }
  bool  isLow()        const;
  bool  isAvailable()  const { return available_; }

private:
  float voltage_   = 24.0f;
  float current_   = 0.0f;
  float percent_   = 100.0f;
  bool  available_ = false;

  float voltageToPercent(float v);
};
