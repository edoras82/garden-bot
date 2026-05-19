#pragma once

#include <stdint.h>

// Non-blocking LED driver supporting solid on/off and timed blinking.
class StatusLed {
 public:
  explicit StatusLed(uint8_t pin);

  void begin();
  void on();
  void off();
  void blink(unsigned long intervalMs);

  // Call every loop() iteration to advance blink timing.
  void update(unsigned long nowMs);

 private:
  uint8_t pin_;
  bool blinking_ = false;
  bool state_ = false;
  unsigned long intervalMs_ = 0;
  unsigned long lastToggleMs_ = 0;

  void write(bool level);
};
