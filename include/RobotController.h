#pragma once

#include "Config.h"
#include "sensors/ObstacleSensor.h"
#include "sensors/EdgeSensor.h"
#include "sensors/IMUSensor.h"
#include "sensors/BatterySensor.h"
#include "sensors/BagSensor.h"
#include "sensors/Camera.h"
#include "actuators/DriveSystem.h"
#include "actuators/BrushSystem.h"
#include "navigation/PatternNavigator.h"
#include "navigation/WallFollower.h"
#include "navigation/CornerRoutine.h"
#include "display/DisplayManager.h"
#include "network/WebServer.h"

// ================================================================
// RobotController — state machine principale garden-bot
// Stati:
//   IDLE         → fermo, display aggiornato
//   CLEANING     → navigazione boustrophedon, spazzole + aspirazione
//   WALL_FOLLOW  → segue il perimetro con spazzole attive
//   CORNER       → routine pulizia angolo
//   AVOID        → ostacolo frontale: retromarcia + rotazione
//   RETURN_BASE  → batteria bassa: torna all'origine via odometria
//   FULL_BAG     → sacca piena: fermo + notifica
// ================================================================

enum class RobotState {
  IDLE,
  CLEANING,
  WALL_FOLLOW,
  CORNER,
  AVOID,
  RETURN_BASE,
  FULL_BAG
};

class RobotController {
public:
  void begin();
  void update(unsigned long nowMs);

  // Accesso ai sottosistemi (usato da WebServer per JSON)
  DriveSystem&    getDrive()   { return drive_; }
  BatterySensor&  getBattery() { return battery_; }
  BagSensor&      getBag()     { return bag_; }
  RobotState      getState()   const { return state_; }
  const char*     getStateName() const;
  unsigned long   getSessionMs() const;

  // Comandi REST / pulsante
  void handleCommand(const char* cmd);

private:
  // Sensori
  ObstacleSensor sonar_;
  EdgeSensor     edge_;
  IMUSensor      imu_;
  BatterySensor  battery_;
  BagSensor      bag_;
  Camera         camera_;

  // Attuatori
  DriveSystem    drive_;
  BrushSystem    brush_;

  // Navigatori
  PatternNavigator pattern_;
  WallFollower     wallFollower_;
  CornerRoutine    cornerRoutine_;

  // Display e rete
  DisplayManager display_;
  WebServer      webServer_;

  // State machine
  RobotState    state_         = RobotState::IDLE;
  unsigned long stateEnteredMs_ = 0;
  unsigned long sessionStartMs_ = 0;
  unsigned long lastSenseMs_    = 0;
  unsigned long lastDisplayMs_  = 0;
  unsigned long lastJsonMs_     = 0;

  // Pulsante
  bool lastBtnReading_ = true;
  bool stableBtn_      = true;
  unsigned long lastBtnChangeMs_ = 0;

  // AVOID: posizione da cui è partita la manovra di evitamento
  float avoidStartX_ = 0, avoidStartY_ = 0;

  void enterState(RobotState next, unsigned long nowMs);
  bool buttonPressed(unsigned long nowMs);
  void updateLeds();
  void runSensors(unsigned long nowMs);
};
