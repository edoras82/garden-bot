#include "StatusLed.h"

#include <Arduino.h>

StatusLed::StatusLed(uint8_t pin) : pin_(pin) {}

void StatusLed::begin() {
  pinMode(pin_, OUTPUT);
  write(false);
}

void StatusLed::write(bool level) {
  state_ = level;
  digitalWrite(pin_, level ? HIGH : LOW);
}

void StatusLed::on() {
  blinking_ = false;
  write(true);
}

void StatusLed::off() {
  blinking_ = false;
  write(false);
}

void StatusLed::blink(unsigned long intervalMs) {
  if (blinking_ && intervalMs_ == intervalMs) return;
  blinking_ = true;
  intervalMs_ = intervalMs;
  lastToggleMs_ = 0;
}

void StatusLed::update(unsigned long nowMs) {
  if (!blinking_) return;
  if (nowMs - lastToggleMs_ >= intervalMs_) {
    lastToggleMs_ = nowMs;
    write(!state_);
  }
}
