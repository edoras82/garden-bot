#pragma once
#include <Arduino.h>

// ================================================================
// BrushSystem — 2 spazzole laterali + 2 ventole
// Spazzole: motori DC 12V via MOSFET, controllo PWM
// FAN_MAIN: aspirazione principale (sempre attiva in pulizia)
// FAN_BLOW: soffiaggio angoli (attiva solo in CORNER_ROUTINE)
// ================================================================

class BrushSystem {
public:
  void begin();

  void startCleaning();   // spazzole + aspirazione a piena velocità
  void startBlowing();    // solo soffiaggio angoli
  void stopAll();

  void setBrushSpeed(uint8_t pwm);  // 0-255
  void setFanMainSpeed(uint8_t pwm);
  void setFanBlowSpeed(uint8_t pwm);

  bool isCleaning() const { return cleaning_; }

private:
  bool cleaning_ = false;

  void setPin(uint8_t ledcCh, uint8_t pwm);
};
