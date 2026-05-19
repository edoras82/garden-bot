#pragma once

#include "CleaningArm.h"
#include "Config.h"
#include "DriveSystem.h"
#include "ObstacleSensor.h"
#include "StatusLed.h"

enum class RobotState { Idle, Cleaning, AvoidBackup, AvoidTurn };

// Top-level behavior: a non-blocking state machine that drives the robot,
// runs the brush, and avoids obstacles. A push button toggles cleaning.
class RobotController {
 public:
  RobotController();

  void begin();
  void update(unsigned long nowMs);

 private:
  StatusLed statusLed_;
  StatusLed cleaningLed_;
  ObstacleSensor sonar_;
  DriveSystem drive_;
  CleaningArm brush_;

  RobotState state_ = RobotState::Idle;
  unsigned long stateEnteredMs_ = 0;
  unsigned long lastSenseMs_ = 0;

  bool lastButtonReading_ = true;
  bool stableButton_ = true;
  unsigned long lastButtonChangeMs_ = 0;

  void enterState(RobotState next, unsigned long nowMs);
  bool buttonPressed(unsigned long nowMs);
  const char* stateName(RobotState s) const;
};
