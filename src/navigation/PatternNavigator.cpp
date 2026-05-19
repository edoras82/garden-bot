#include "navigation/PatternNavigator.h"
#include "actuators/DriveSystem.h"
#include "sensors/IMUSensor.h"
#include "Config.h"
#include <math.h>

static constexpr int TOTAL_STRIPES =
  (int)(nav_cfg::AREA_HEIGHT_M / nav_cfg::STRIPE_WIDTH_M);

void PatternNavigator::begin(DriveSystem* drive, IMUSensor* imu) {
  drive_ = drive;
  imu_   = imu;
  reset();
}

void PatternNavigator::reset() {
  stripeIndex_ = 0;
  goingRight_  = true;
  complete_    = false;
  step_        = Step::DRIVE_STRIPE;
  drive_->resetDistance();
  stripeStartX_ = drive_->getPose().x;
  stripeStartY_ = drive_->getPose().y;
  refHeading_   = drive_->getPose().heading;
}

void PatternNavigator::enterStep(Step s, unsigned long nowMs) {
  step_      = s;
  stepStart_ = nowMs;

  switch (s) {
    case Step::DRIVE_STRIPE:
      drive_->resetDistance();
      drive_->forward(nav_cfg::SPEED_NORMAL);
      Serial.printf("[NAV] Striscia %d/%d (%s)\n",
        stripeIndex_ + 1, TOTAL_STRIPES,
        goingRight_ ? "→" : "←");
      break;

    case Step::TURN_1:
      // Prima rotazione 90°: direzione dipende da striscia pari/dispari
      refHeading_ = drive_->getPose().heading;
      drive_->turnRight(nav_cfg::SPEED_TURN);
      break;

    case Step::SHIFT:
      drive_->resetDistance();
      drive_->forward(nav_cfg::SPEED_SLOW);
      break;

    case Step::TURN_2:
      refHeading_ = drive_->getPose().heading;
      drive_->turnRight(nav_cfg::SPEED_TURN);
      break;

    case Step::COMPLETE:
      drive_->stop();
      complete_ = true;
      Serial.println(F("[NAV] Pattern completato!"));
      break;
  }
}

bool PatternNavigator::isTurnComplete(float targetDeg) const {
  float current = imu_->isAvailable() ? imu_->getHeading()
                                       : drive_->getPose().heading;
  float diff = fabsf(current - targetDeg);
  if (diff > 180.0f) diff = 360.0f - diff;
  return diff < 5.0f;  // tolleranza 5°
}

void PatternNavigator::update(unsigned long nowMs) {
  if (complete_) return;

  switch (step_) {
    case Step::DRIVE_STRIPE:
      // Avanza finché non ha percorso l'intera larghezza dell'area
      if (drive_->getDistanceTraveled() >= nav_cfg::AREA_WIDTH_M) {
        stripeIndex_++;
        if (stripeIndex_ >= TOTAL_STRIPES) {
          enterStep(Step::COMPLETE, nowMs);
        } else {
          goingRight_ = !goingRight_;
          enterStep(Step::TURN_1, nowMs);
        }
      }
      break;

    case Step::TURN_1: {
      // Ruota 90° in senso orario per allinearsi verso la striscia successiva
      float target = fmodf(refHeading_ + 90.0f, 360.0f);
      if (isTurnComplete(target) || (nowMs - stepStart_ > 2000)) {
        drive_->stop();
        delay(100);
        enterStep(Step::SHIFT, nowMs);
      }
      break;
    }

    case Step::SHIFT:
      // Avanza di una larghezza striscia
      if (drive_->getDistanceTraveled() >= nav_cfg::STRIPE_WIDTH_M) {
        drive_->stop();
        delay(100);
        enterStep(Step::TURN_2, nowMs);
      }
      break;

    case Step::TURN_2: {
      // Secondo 90° per affrontare la striscia successiva
      float target = fmodf(refHeading_ + 90.0f, 360.0f);
      if (isTurnComplete(target) || (nowMs - stepStart_ > 2000)) {
        drive_->stop();
        delay(100);
        enterStep(Step::DRIVE_STRIPE, nowMs);
      }
      break;
    }

    case Step::COMPLETE:
      break;
  }
}
