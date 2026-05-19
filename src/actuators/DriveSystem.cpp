#include "actuators/DriveSystem.h"
#include "Config.h"
#include <Arduino.h>
#include <math.h>

DriveSystem* DriveSystem::instance_ = nullptr;

// ISR wrapper globali — chiamano i metodi dell'istanza singleton
static void IRAM_ATTR encLISR() { DriveSystem::instance_->onEncLRise(); }
static void IRAM_ATTR encRISR() { DriveSystem::instance_->onEncRRise(); }

void DriveSystem::begin() {
  instance_ = this;
  ledcSetup_();

  // Encoder: interrupt su fronte di salita del canale A
  // Il canale B viene letto all'interno dell'ISR per determinare la direzione
  pinMode(drive_pins::ENC_L_A, INPUT_PULLUP);
  pinMode(drive_pins::ENC_L_B, INPUT_PULLUP);
  pinMode(drive_pins::ENC_R_A, INPUT_PULLUP);
  pinMode(drive_pins::ENC_R_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(drive_pins::ENC_L_A), encLISR, RISING);
  attachInterrupt(digitalPinToInterrupt(drive_pins::ENC_R_A), encRISR, RISING);

  lastOdomMs_ = millis();
  stop();
}

void DriveSystem::ledcSetup_() {
  ledcSetup(ledc_cfg::CH_LEFT_R,  ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcSetup(ledc_cfg::CH_LEFT_L,  ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcSetup(ledc_cfg::CH_RIGHT_R, ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcSetup(ledc_cfg::CH_RIGHT_L, ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcAttachPin(drive_pins::LEFT_RPWM,  ledc_cfg::CH_LEFT_R);
  ledcAttachPin(drive_pins::LEFT_LPWM,  ledc_cfg::CH_LEFT_L);
  ledcAttachPin(drive_pins::RIGHT_RPWM, ledc_cfg::CH_RIGHT_R);
  ledcAttachPin(drive_pins::RIGHT_LPWM, ledc_cfg::CH_RIGHT_L);
}

// pwm >0 = avanti, <0 = indietro, 0 = fermo
void DriveSystem::setLeft(int16_t pwm) {
  if (pwm > 0) {
    ledcWrite(ledc_cfg::CH_LEFT_R, pwm);
    ledcWrite(ledc_cfg::CH_LEFT_L, 0);
  } else if (pwm < 0) {
    ledcWrite(ledc_cfg::CH_LEFT_R, 0);
    ledcWrite(ledc_cfg::CH_LEFT_L, -pwm);
  } else {
    ledcWrite(ledc_cfg::CH_LEFT_R, 0);
    ledcWrite(ledc_cfg::CH_LEFT_L, 0);
  }
}

void DriveSystem::setRight(int16_t pwm) {
  if (pwm > 0) {
    ledcWrite(ledc_cfg::CH_RIGHT_R, pwm);
    ledcWrite(ledc_cfg::CH_RIGHT_L, 0);
  } else if (pwm < 0) {
    ledcWrite(ledc_cfg::CH_RIGHT_R, 0);
    ledcWrite(ledc_cfg::CH_RIGHT_L, -pwm);
  } else {
    ledcWrite(ledc_cfg::CH_RIGHT_R, 0);
    ledcWrite(ledc_cfg::CH_RIGHT_L, 0);
  }
}

void DriveSystem::stop()      { setLeft(0);  setRight(0); }
void DriveSystem::forward(uint8_t s)  {
  uint8_t sp = s ? s : nav_cfg::SPEED_NORMAL;
  setLeft(sp); setRight(sp);
}
void DriveSystem::reverse(uint8_t s)  {
  uint8_t sp = s ? s : nav_cfg::SPEED_NORMAL;
  setLeft(-sp); setRight(-sp);
}
void DriveSystem::turnLeft(uint8_t s) {
  uint8_t sp = s ? s : nav_cfg::SPEED_TURN;
  setLeft(-sp); setRight(sp);
}
void DriveSystem::turnRight(uint8_t s) {
  uint8_t sp = s ? s : nav_cfg::SPEED_TURN;
  setLeft(sp); setRight(-sp);
}
void DriveSystem::setMotors(int16_t l, int16_t r) { setLeft(l); setRight(r); }

// ISR: incrementa/decrementa contatore in base alla direzione (canale B)
void IRAM_ATTR DriveSystem::onEncLRise() {
  ticksL_ += (digitalRead(drive_pins::ENC_L_B) == HIGH) ? 1 : -1;
}
void IRAM_ATTR DriveSystem::onEncRRise() {
  ticksR_ += (digitalRead(drive_pins::ENC_R_B) == HIGH) ? 1 : -1;
}

// Odometria differenziale aggiornata ogni ciclo
void DriveSystem::update(unsigned long nowMs) {
  if (nowMs - lastOdomMs_ < 20) return;  // max 50 Hz
  lastOdomMs_ = nowMs;

  int32_t dL = ticksL_ - lastTicksL_;
  int32_t dR = ticksR_ - lastTicksR_;
  lastTicksL_ = ticksL_;
  lastTicksR_ = ticksR_;

  constexpr float MM_PER_TICK =
    (nav_cfg::WHEEL_DIAM_M * M_PI) / nav_cfg::ENCODER_PPR;

  float distL = dL * MM_PER_TICK;
  float distR = dR * MM_PER_TICK;
  float dist  = (distL + distR) / 2.0f;
  float dTheta = (distR - distL) / nav_cfg::WHEEL_BASE_M;  // rad

  float headRad = pose_.heading * M_PI / 180.0f;
  pose_.x       += dist * cosf(headRad);
  pose_.y       += dist * sinf(headRad);
  pose_.heading += dTheta * 180.0f / M_PI;
  // Normalizza heading in [0, 360)
  while (pose_.heading <   0.0f) pose_.heading += 360.0f;
  while (pose_.heading >= 360.0f) pose_.heading -= 360.0f;

  distM_ += fabsf(dist);
}

void DriveSystem::resetPose()     { pose_ = {}; }
void DriveSystem::resetDistance() { distM_ = 0.0f; }
