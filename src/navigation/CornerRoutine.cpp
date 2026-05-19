#include "navigation/CornerRoutine.h"
#include "actuators/DriveSystem.h"
#include "actuators/BrushSystem.h"
#include "sensors/ObstacleSensor.h"
#include "Config.h"

void CornerRoutine::begin(DriveSystem* drive, BrushSystem* brush, ObstacleSensor* sonar) {
  drive_ = drive;
  brush_ = brush;
  sonar_ = sonar;
}

void CornerRoutine::start() {
  complete_   = false;
  sweepCount_ = 0;
  sweepDir_   = 1;
  enterPhase(Phase::APPROACH, millis());
}

void CornerRoutine::enterPhase(Phase p, unsigned long nowMs) {
  phase_      = p;
  phaseStart_ = nowMs;

  switch (p) {
    case Phase::APPROACH:
      drive_->forward(nav_cfg::SPEED_SLOW);
      Serial.println(F("[CORNER] Avvicinamento angolo"));
      break;

    case Phase::BLOW:
      drive_->stop();
      brush_->startBlowing();
      Serial.println(F("[CORNER] Soffiaggio 4s"));
      break;

    case Phase::VACUUM:
      brush_->startCleaning();
      drive_->forward(nav_cfg::SPEED_SLOW);
      Serial.println(F("[CORNER] Aspirazione"));
      break;

    case Phase::FAN_SWEEP:
      drive_->stop();
      Serial.println(F("[CORNER] Ventaglio"));
      break;

    case Phase::DONE:
      drive_->stop();
      brush_->stopAll();
      complete_ = true;
      Serial.println(F("[CORNER] Routine completata"));
      break;
  }
}

void CornerRoutine::update(unsigned long nowMs) {
  if (complete_) return;
  unsigned long elapsed = nowMs - phaseStart_;

  switch (phase_) {
    case Phase::APPROACH: {
      // Avanza fino a circa CORNER_APPROACH_MM dall'angolo (sensore frontale)
      float frontDist = sonar_->getDistance(ObstacleSensor::FRONT);
      if (frontDist * 10.0f <= nav_cfg::CORNER_APPROACH_MM || elapsed > 3000) {
        enterPhase(Phase::BLOW, nowMs);
      }
      break;
    }

    case Phase::BLOW:
      if (elapsed >= nav_cfg::CORNER_BLOW_MS) {
        enterPhase(Phase::VACUUM, nowMs);
      }
      break;

    case Phase::VACUUM:
      if (elapsed >= nav_cfg::CORNER_FAN_MS) {
        enterPhase(Phase::FAN_SWEEP, nowMs);
      }
      break;

    case Phase::FAN_SWEEP:
      // Oscillazione a ventaglio: 3 movimenti alternati
      if (elapsed >= 600) {
        sweepCount_++;
        if (sweepCount_ >= 6) {
          enterPhase(Phase::DONE, nowMs);
        } else {
          sweepDir_ = -sweepDir_;
          phaseStart_ = nowMs;
          if (sweepDir_ > 0) drive_->turnRight(nav_cfg::SPEED_SLOW);
          else               drive_->turnLeft(nav_cfg::SPEED_SLOW);
        }
      }
      break;

    case Phase::DONE:
      break;
  }
}
