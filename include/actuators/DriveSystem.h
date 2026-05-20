#pragma once
#include <Arduino.h>

// ================================================================
// DriveSystem — 2x motori DC JGB37-520 via driver BTS7960
// PWM hardware LEDC 20kHz, encoder hall per odometria.
// Espone forward/reverse/turn e odometria (x, y, heading).
// ================================================================

struct Pose {
  float x       = 0.0f;  // metri dalla posizione iniziale
  float y       = 0.0f;
  float heading = 0.0f;  // gradi, 0=nord, 90=est
};

class DriveSystem {
public:
  void begin();

  // Controllo diretto
  void forward(uint8_t speed = 0);   // 0 = usa SPEED_NORMAL
  void reverse(uint8_t speed = 0);
  void turnLeft(uint8_t speed = 0);
  void turnRight(uint8_t speed = 0);
  void stop();

  // Impostazione velocità asimmetrica (PID wall follow)
  void setMotors(int16_t leftPwm, int16_t rightPwm);

  // Odometria
  void  update(unsigned long nowMs);    // chiamare da loop()
  Pose  getPose()                const { return pose_; }
  void  resetPose();

  // Distanza percorsa dall'ultimo reset (metri)
  float getDistanceTraveled()    const { return distM_; }
  void  resetDistance();

  // ISR handler pubblici (chiamati dai wrapper statici)
  void onEncLRise();
  void onEncRRise();

private:
  Pose  pose_{};
  float distM_ = 0.0f;

  volatile int32_t ticksL_ = 0;
  volatile int32_t ticksR_ = 0;
  int32_t lastTicksL_ = 0;
  int32_t lastTicksR_ = 0;
  unsigned long lastOdomMs_ = 0;

  void setLeft(int16_t pwm);    // >0=avanti, <0=indietro
  void setRight(int16_t pwm);
  void ledcSetup_();

public:
  static DriveSystem* instance_;  // accesso necessario agli ISR globali
};
