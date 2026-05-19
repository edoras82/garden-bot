#include "sensors/EdgeSensor.h"
#include "Config.h"

void EdgeSensor::begin() {
  // INPUT_PULLUP: HIGH = superficie riflettente (piastrella), LOW = bordo/vuoto
  pinMode(edge_pins::FL, INPUT_PULLUP);
  pinMode(edge_pins::FR, INPUT_PULLUP);
  pinMode(edge_pins::RL, INPUT_PULLUP);
  pinMode(edge_pins::RR, INPUT_PULLUP);
}

void EdgeSensor::update() {
  fl_ = (digitalRead(edge_pins::FL) == LOW);
  fr_ = (digitalRead(edge_pins::FR) == LOW);
  rl_ = (digitalRead(edge_pins::RL) == LOW);
  rr_ = (digitalRead(edge_pins::RR) == LOW);
}

bool EdgeSensor::edgeDetected() const {
  return fl_ || fr_ || rl_ || rr_;
}
