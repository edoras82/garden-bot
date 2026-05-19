#include "CleaningArm.h"

#include <Arduino.h>

#include "Config.h"

CleaningArm::CleaningArm(uint8_t pin) : pin_(pin) {}

void CleaningArm::begin() {
  servo_.attach(pin_);
  angle_ = cfg::BRUSH_MIN_ANGLE;
  servo_.write(angle_);
}

void CleaningArm::start() {
  running_ = true;
  lastStepMs_ = 0;
}

void CleaningArm::stop() {
  running_ = false;
  servo_.write(cfg::BRUSH_MIN_ANGLE);
  angle_ = cfg::BRUSH_MIN_ANGLE;
  direction_ = 1;
}

void CleaningArm::update(unsigned long nowMs) {
  if (!running_) return;
  if (nowMs - lastStepMs_ < cfg::BRUSH_INTERVAL_MS) return;
  lastStepMs_ = nowMs;

  angle_ += direction_ * cfg::BRUSH_STEP_DEG;
  if (angle_ >= cfg::BRUSH_MAX_ANGLE) {
    angle_ = cfg::BRUSH_MAX_ANGLE;
    direction_ = -1;
  } else if (angle_ <= cfg::BRUSH_MIN_ANGLE) {
    angle_ = cfg::BRUSH_MIN_ANGLE;
    direction_ = 1;
  }
  servo_.write(angle_);
}
