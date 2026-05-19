#pragma once
#include <Arduino.h>

// ================================================================
// IMUSensor — BNO055 via I2C
// Fornisce heading (yaw) assoluto per navigazione pattern
// e wall following. Fallback a 0° se sensore non disponibile.
// ================================================================

class IMUSensor {
public:
  bool begin();          // false se BNO055 non trovato
  void update();

  float getHeading()     const { return heading_; }  // 0-359 gradi
  bool  isCalibrated()   const { return calibrated_; }
  bool  isAvailable()    const { return available_; }

  // Restituisce la differenza angolare rispetto a un heading di riferimento
  float deltaFrom(float refDeg) const;

private:
  float   heading_    = 0.0f;
  bool    calibrated_ = false;
  bool    available_  = false;
};
