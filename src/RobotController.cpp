#include "RobotController.h"

#include <Arduino.h>

RobotController::RobotController()
    : statusLed_(pins::STATUS_LED),
      cleaningLed_(pins::CLEANING_LED),
      sonar_(pins::SONAR_TRIG, pins::SONAR_ECHO),
      drive_(pins::WHEEL_LEFT, pins::WHEEL_RIGHT),
      brush_(pins::BRUSH) {}

void RobotController::begin() {
  pinMode(pins::START_BUTTON, INPUT_PULLUP);
  statusLed_.begin();
  cleaningLed_.begin();
  sonar_.begin();
  drive_.begin();
  brush_.begin();
  enterState(RobotState::Idle, millis());
  Serial.println(F("garden-bot ready. Press the button to start cleaning."));
}

const char* RobotController::stateName(RobotState s) const {
  switch (s) {
    case RobotState::Idle:        return "IDLE";
    case RobotState::Cleaning:    return "CLEANING";
    case RobotState::AvoidBackup: return "AVOID_BACKUP";
    case RobotState::AvoidTurn:   return "AVOID_TURN";
  }
  return "?";
}

void RobotController::enterState(RobotState next, unsigned long nowMs) {
  state_ = next;
  stateEnteredMs_ = nowMs;
  Serial.print(F("[state] -> "));
  Serial.println(stateName(next));

  switch (next) {
    case RobotState::Idle:
      drive_.stop();
      brush_.stop();
      cleaningLed_.off();
      statusLed_.blink(800);
      break;
    case RobotState::Cleaning:
      brush_.start();
      drive_.forward();
      cleaningLed_.on();
      statusLed_.on();
      break;
    case RobotState::AvoidBackup:
      brush_.stop();
      drive_.reverse();
      statusLed_.blink(150);
      break;
    case RobotState::AvoidTurn:
      drive_.turnRight();
      break;
  }
}

bool RobotController::buttonPressed(unsigned long nowMs) {
  bool reading = digitalRead(pins::START_BUTTON);  // HIGH = released
  if (reading != lastButtonReading_) {
    lastButtonReading_ = reading;
    lastButtonChangeMs_ = nowMs;
  }
  if (nowMs - lastButtonChangeMs_ >= cfg::BUTTON_DEBOUNCE_MS &&
      reading != stableButton_) {
    stableButton_ = reading;
    if (stableButton_ == LOW) return true;  // falling edge = press
  }
  return false;
}

void RobotController::update(unsigned long nowMs) {
  statusLed_.update(nowMs);
  cleaningLed_.update(nowMs);
  brush_.update(nowMs);

  bool pressed = buttonPressed(nowMs);

  switch (state_) {
    case RobotState::Idle:
      if (pressed) enterState(RobotState::Cleaning, nowMs);
      break;

    case RobotState::Cleaning:
      if (pressed) {
        enterState(RobotState::Idle, nowMs);
        break;
      }
      if (nowMs - lastSenseMs_ >= cfg::SENSE_INTERVAL_MS) {
        lastSenseMs_ = nowMs;
        if (sonar_.obstacleAhead()) {
          Serial.println(F("[sonar] obstacle detected"));
          enterState(RobotState::AvoidBackup, nowMs);
        }
      }
      break;

    case RobotState::AvoidBackup:
      if (pressed) {
        enterState(RobotState::Idle, nowMs);
        break;
      }
      if (nowMs - stateEnteredMs_ >= cfg::AVOID_BACKUP_MS) {
        enterState(RobotState::AvoidTurn, nowMs);
      }
      break;

    case RobotState::AvoidTurn:
      if (pressed) {
        enterState(RobotState::Idle, nowMs);
        break;
      }
      if (nowMs - stateEnteredMs_ >= cfg::AVOID_TURN_MS) {
        enterState(RobotState::Cleaning, nowMs);
      }
      break;
  }
}
