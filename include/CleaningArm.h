#pragma once

#include <stdint.h>

#include <ESP32Servo.h>

// Sweeping brush arm. Non-blocking: call update() each loop while active.
class CleaningArm {
 public:
  explicit CleaningArm(uint8_t pin);

  void begin();
  void start();
  void stop();
  bool isRunning() const { return running_; }

  void update(unsigned long nowMs);

 private:
  uint8_t pin_;
  Servo servo_;
  bool running_ = false;
  int angle_ = 0;
  int direction_ = 1;
  unsigned long lastStepMs_ = 0;
};
