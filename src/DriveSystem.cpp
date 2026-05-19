#include "DriveSystem.h"

#include <Arduino.h>

#include "Config.h"

DriveSystem::DriveSystem(uint8_t leftPin, uint8_t rightPin)
    : leftPin_(leftPin), rightPin_(rightPin) {}

void DriveSystem::begin() {
  left_.attach(leftPin_);
  right_.attach(rightPin_);
  stop();
}

// The right wheel is mounted mirrored, so its command is inverted around
// the WHEEL_STOP midpoint to make "forward" mean forward for both.
void DriveSystem::drive(int leftSpeed, int rightSpeed) {
  int rightMirrored = 2 * cfg::WHEEL_STOP - rightSpeed;
  left_.write(leftSpeed);
  right_.write(rightMirrored);
}

void DriveSystem::stop() { drive(cfg::WHEEL_STOP, cfg::WHEEL_STOP); }

void DriveSystem::forward() { drive(cfg::WHEEL_FORWARD, cfg::WHEEL_FORWARD); }

void DriveSystem::reverse() { drive(cfg::WHEEL_REVERSE, cfg::WHEEL_REVERSE); }

void DriveSystem::turnLeft() { drive(cfg::WHEEL_REVERSE, cfg::WHEEL_FORWARD); }

void DriveSystem::turnRight() { drive(cfg::WHEEL_FORWARD, cfg::WHEEL_REVERSE); }
