#pragma once
#include <Arduino.h>

class DriveSystem;
class ObstacleSensor;

// ================================================================
// WallFollower — segue il perimetro con PID sul sensore laterale
// Mantiene una distanza WALL_FOLLOW_CM dal muro.
// Il lato (LEFT/RIGHT) viene impostato al momento dell'ingresso.
// ================================================================

class WallFollower {
public:
  enum Side { LEFT, RIGHT };

  void begin(DriveSystem* drive, ObstacleSensor* sonar);
  void setWallSide(Side side) { side_ = side; integral_ = 0; prevErr_ = 0; }
  void update();

  bool isWallLost() const;   // muro sparito → tornare a CLEANING

private:
  DriveSystem*   drive_ = nullptr;
  ObstacleSensor* sonar_ = nullptr;
  Side side_ = LEFT;

  float integral_ = 0.0f;
  float prevErr_  = 0.0f;
};
