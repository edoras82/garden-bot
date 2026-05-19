#pragma once
#include <Arduino.h>

class DriveSystem;
class IMUSensor;

// ================================================================
// PatternNavigator — navigazione boustrophedon su area 10×10 m
// Percorre strisce parallele alternando destra/sinistra.
// Usa odometria di DriveSystem e heading di IMUSensor.
// ================================================================

class PatternNavigator {
public:
  void begin(DriveSystem* drive, IMUSensor* imu);
  void update(unsigned long nowMs);

  bool isComplete() const { return complete_; }
  void reset();

private:
  enum class Step {
    DRIVE_STRIPE,   // avanza lungo la striscia corrente
    TURN_1,         // rotazione 90° verso striscia successiva
    SHIFT,          // avanza di STRIPE_WIDTH
    TURN_2,         // rotazione 90° per affrontare la striscia successiva
    COMPLETE
  };

  DriveSystem* drive_    = nullptr;
  IMUSensor*   imu_      = nullptr;
  Step         step_     = Step::DRIVE_STRIPE;
  bool         complete_ = false;

  int     stripeIndex_   = 0;   // striscia corrente (0..N)
  bool    goingRight_    = true;
  float   stripeStartX_  = 0.0f;
  float   stripeStartY_  = 0.0f;
  float   refHeading_    = 0.0f; // heading di riferimento per i turn
  unsigned long stepStart_ = 0;

  void enterStep(Step s, unsigned long nowMs);
  bool isTurnComplete(float targetDeg) const;
  float turnTarget(bool clockwise) const;
};
