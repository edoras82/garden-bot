#pragma once
#include <Arduino.h>

class DriveSystem;
class BrushSystem;
class ObstacleSensor;

// ================================================================
// CornerRoutine — sequenza pulizia angolo:
// 1. Avvicinati a CORNER_APPROACH_MM dall'angolo
// 2. Soffia 4 secondi con ventola laterale
// 3. Avanza con aspirazione
// 4. Routine a ventaglio (oscillazione)
// ================================================================

class CornerRoutine {
public:
  void begin(DriveSystem* drive, BrushSystem* brush, ObstacleSensor* sonar);
  void start();               // avvia la routine
  void update(unsigned long nowMs);
  bool isComplete() const { return complete_; }

private:
  enum class Phase { APPROACH, BLOW, VACUUM, FAN_SWEEP, DONE };

  DriveSystem*   drive_ = nullptr;
  BrushSystem*   brush_ = nullptr;
  ObstacleSensor* sonar_ = nullptr;

  Phase  phase_    = Phase::DONE;
  bool   complete_ = true;
  unsigned long phaseStart_ = 0;
  int    sweepDir_ = 1;
  int    sweepCount_ = 0;

  void enterPhase(Phase p, unsigned long nowMs);
};
