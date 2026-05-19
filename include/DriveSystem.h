#pragma once

#include <stdint.h>

#include <ESP32Servo.h>

// Two continuous-rotation servos acting as left/right drive wheels.
class DriveSystem {
 public:
  DriveSystem(uint8_t leftPin, uint8_t rightPin);

  void begin();
  void stop();
  void forward();
  void reverse();
  void turnLeft();
  void turnRight();

 private:
  uint8_t leftPin_;
  uint8_t rightPin_;
  Servo left_;
  Servo right_;

  void drive(int leftSpeed, int rightSpeed);
};
