#include "navigation/WallFollower.h"
#include "actuators/DriveSystem.h"
#include "sensors/ObstacleSensor.h"
#include "Config.h"

void WallFollower::begin(DriveSystem* drive, ObstacleSensor* sonar) {
  drive_ = drive;
  sonar_ = sonar;
}

void WallFollower::update() {
  using namespace nav_cfg;

  // Distanza dal muro lato selezionato
  float dist = (side_ == LEFT)
    ? sonar_->getDistance(ObstacleSensor::LEFT)
    : sonar_->getDistance(ObstacleSensor::RIGHT);

  float error    = dist - thresholds::WALL_FOLLOW_CM;
  integral_     += error;
  float derivative = error - prevErr_;
  prevErr_       = error;

  float correction = WF_KP * error + WF_KI * integral_ + WF_KD * derivative;

  // Correzione applicata asimmetricamente alle due ruote
  int16_t base = SPEED_NORMAL;
  int16_t leftPwm, rightPwm;

  if (side_ == LEFT) {
    // Muro a sinistra: correzione positiva → sterzare a sinistra (verso il muro)
    leftPwm  = base - (int16_t)correction;
    rightPwm = base + (int16_t)correction;
  } else {
    leftPwm  = base + (int16_t)correction;
    rightPwm = base - (int16_t)correction;
  }

  // Clamp a [0, 255]
  leftPwm  = constrain(leftPwm,  0, 255);
  rightPwm = constrain(rightPwm, 0, 255);

  drive_->setMotors(leftPwm, rightPwm);
}

bool WallFollower::isWallLost() const {
  float dist = (side_ == LEFT)
    ? sonar_->getDistance(ObstacleSensor::LEFT)
    : sonar_->getDistance(ObstacleSensor::RIGHT);
  return dist > thresholds::WALL_FOLLOW_MAX_CM;
}
