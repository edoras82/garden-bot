#include "actuators/BrushSystem.h"
#include "Config.h"
#include <Arduino.h>

void BrushSystem::begin() {
  ledcSetup(ledc_cfg::CH_BRUSH_L,  ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcSetup(ledc_cfg::CH_BRUSH_R,  ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcSetup(ledc_cfg::CH_FAN_MAIN, ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcSetup(ledc_cfg::CH_FAN_BLOW, ledc_cfg::FREQ_HZ, ledc_cfg::RESOLUTION);
  ledcAttachPin(cleaning_pins::BRUSH_L,  ledc_cfg::CH_BRUSH_L);
  ledcAttachPin(cleaning_pins::BRUSH_R,  ledc_cfg::CH_BRUSH_R);
  ledcAttachPin(cleaning_pins::FAN_MAIN, ledc_cfg::CH_FAN_MAIN);
  ledcAttachPin(cleaning_pins::FAN_BLOW, ledc_cfg::CH_FAN_BLOW);
  stopAll();
}

void BrushSystem::startCleaning() {
  setBrushSpeed(255);
  setFanMainSpeed(255);
  setFanBlowSpeed(0);
  cleaning_ = true;
}

void BrushSystem::startBlowing() {
  setBrushSpeed(200);
  setFanMainSpeed(200);
  setFanBlowSpeed(255);
}

void BrushSystem::stopAll() {
  ledcWrite(ledc_cfg::CH_BRUSH_L,  0);
  ledcWrite(ledc_cfg::CH_BRUSH_R,  0);
  ledcWrite(ledc_cfg::CH_FAN_MAIN, 0);
  ledcWrite(ledc_cfg::CH_FAN_BLOW, 0);
  cleaning_ = false;
}

void BrushSystem::setBrushSpeed(uint8_t pwm) {
  ledcWrite(ledc_cfg::CH_BRUSH_L, pwm);
  ledcWrite(ledc_cfg::CH_BRUSH_R, pwm);
}
void BrushSystem::setFanMainSpeed(uint8_t pwm) { ledcWrite(ledc_cfg::CH_FAN_MAIN, pwm); }
void BrushSystem::setFanBlowSpeed(uint8_t pwm) { ledcWrite(ledc_cfg::CH_FAN_BLOW, pwm); }
