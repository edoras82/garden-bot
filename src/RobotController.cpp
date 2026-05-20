#include "RobotController.h"
#include <Arduino.h>
#include <Wire.h>

// ================================================================
// State machine principale — ogni transizione viene loggata
// sul Serial Monitor con il prefisso [state]
// ================================================================

const char* RobotController::getStateName() const {
  switch (state_) {
    case RobotState::IDLE:        return "IDLE";
    case RobotState::CLEANING:    return "CLEANING";
    case RobotState::WALL_FOLLOW: return "WALL FOLLOW";
    case RobotState::CORNER:      return "CORNER";
    case RobotState::AVOID:       return "AVOID";
    case RobotState::RETURN_BASE: return "RETURN BASE";
    case RobotState::FULL_BAG:    return "SACCA PIENA";
  }
  return "?";
}

unsigned long RobotController::getSessionMs() const {
  if (state_ == RobotState::IDLE || state_ == RobotState::FULL_BAG) return 0;
  return millis() - sessionStartMs_;
}

void RobotController::begin() {
  Serial.begin(SERIAL_BAUD);
  delay(200);
  Serial.println(F("\n=== GARDEN-BOT avvio ==="));

  // I2C inizializzato una sola volta per tutti i dispositivi condivisi
  Wire.begin(i2c_pins::SDA, i2c_pins::SCL);

  // LED
  pinMode(led_pins::GREEN, OUTPUT);
  pinMode(led_pins::RED,   OUTPUT);
  pinMode(led_pins::BLUE,  OUTPUT);
  digitalWrite(led_pins::GREEN, LOW);
  digitalWrite(led_pins::RED,   LOW);
  digitalWrite(led_pins::BLUE,  LOW);

  // Pulsante
  pinMode(button_pins::START, INPUT_PULLUP);

  // Sensori
  sonar_.begin();
  edge_.begin();
  imu_.begin();
  battery_.begin();
  bag_.begin();
  camera_.begin();

  // Attuatori
  drive_.begin();
  brush_.begin();

  // Navigatori
  pattern_.begin(&drive_, &imu_);
  wallFollower_.begin(&drive_, &sonar_);
  cornerRoutine_.begin(&drive_, &brush_, &sonar_);

  // Display
  display_.begin();

  // Web server (connette WiFi e avvia HTTP+WS)
  webServer_.begin(this);

  enterState(RobotState::IDLE, millis());
  Serial.println(F("=== Pronto. Premi il pulsante per avviare ==="));
}

void RobotController::enterState(RobotState next, unsigned long nowMs) {
  state_         = next;
  stateEnteredMs_ = nowMs;
  Serial.printf("[state] → %s\n", getStateName());

  switch (next) {
    case RobotState::IDLE:
      drive_.stop();
      brush_.stopAll();
      digitalWrite(led_pins::GREEN, LOW);
      digitalWrite(led_pins::RED,   LOW);
      break;

    case RobotState::CLEANING:
      sessionStartMs_ = nowMs;
      brush_.startCleaning();
      drive_.resetPose();
      pattern_.reset();
      digitalWrite(led_pins::GREEN, HIGH);
      digitalWrite(led_pins::RED,   LOW);
      break;

    case RobotState::WALL_FOLLOW:
      brush_.startCleaning();
      // Sceglie il lato in base a quale muro è più vicino
      wallFollower_.setWallSide(
        sonar_.getDistance(ObstacleSensor::LEFT) <
        sonar_.getDistance(ObstacleSensor::RIGHT)
          ? WallFollower::LEFT : WallFollower::RIGHT
      );
      break;

    case RobotState::CORNER:
      cornerRoutine_.start();
      break;

    case RobotState::AVOID:
      brush_.stopAll();
      drive_.reverse(nav_cfg::SPEED_SLOW);
      avoidStartX_ = drive_.getPose().x;
      avoidStartY_ = drive_.getPose().y;
      digitalWrite(led_pins::RED, HIGH);
      break;

    case RobotState::RETURN_BASE:
      brush_.stopAll();
      drive_.forward(nav_cfg::SPEED_SLOW);
      Serial.println(F("[state] Batteria bassa → rientro alla base"));
      break;

    case RobotState::FULL_BAG:
      drive_.stop();
      brush_.stopAll();
      digitalWrite(led_pins::RED, HIGH);
      webServer_.notifyAlert("Sacca piena! Svuotare e premere START.");
      Serial.println(F("[state] Sacca piena — fermo"));
      break;
  }
}

// ----------------------------------------------------------------
// Lettura pulsante con debounce
// ----------------------------------------------------------------
bool RobotController::buttonPressed(unsigned long nowMs) {
  bool reading = digitalRead(button_pins::START);
  if (reading != lastBtnReading_) {
    lastBtnReading_  = reading;
    lastBtnChangeMs_ = nowMs;
  }
  if (nowMs - lastBtnChangeMs_ >= timing::BUTTON_DEBOUNCE_MS &&
      reading != stableBtn_) {
    stableBtn_ = reading;
    if (stableBtn_ == LOW) return true;  // fronte di discesa = pressione
  }
  return false;
}

// ----------------------------------------------------------------
// Aggiornamento LED in base allo stato
// ----------------------------------------------------------------
void RobotController::updateLeds() {
  // LED verde: lampeggia in CLEANING / WALL_FOLLOW / CORNER
  static unsigned long lastBlink = 0;
  static bool blinkState = false;
  if (state_ == RobotState::CLEANING || state_ == RobotState::WALL_FOLLOW ||
      state_ == RobotState::CORNER) {
    if (millis() - lastBlink > 500) {
      lastBlink = millis();
      blinkState = !blinkState;
      digitalWrite(led_pins::GREEN, blinkState);
    }
  }
}

// ----------------------------------------------------------------
// Lettura sensori periodica
// ----------------------------------------------------------------
void RobotController::runSensors(unsigned long nowMs) {
  if (nowMs - lastSenseMs_ < timing::SENSE_INTERVAL_MS) return;
  lastSenseMs_ = nowMs;
  sonar_.update();
  edge_.update();
  imu_.update();
  battery_.update();
  bag_.update();
  camera_.update(nowMs);
}

// ----------------------------------------------------------------
// Comandi da REST / pulsante
// ----------------------------------------------------------------
void RobotController::handleCommand(const char* cmd) {
  unsigned long now = millis();
  if (strcmp(cmd, "start") == 0 && state_ == RobotState::IDLE) {
    enterState(RobotState::CLEANING, now);
  } else if (strcmp(cmd, "stop") == 0) {
    enterState(RobotState::IDLE, now);
  } else if (strcmp(cmd, "return_base") == 0) {
    enterState(RobotState::RETURN_BASE, now);
  }
}

// ================================================================
// Loop principale
// ================================================================
void RobotController::update(unsigned long nowMs) {
  drive_.update(nowMs);
  runSensors(nowMs);
  updateLeds();

  // Aggiornamento display ogni 500 ms
  if (nowMs - lastDisplayMs_ >= timing::DISPLAY_INTERVAL_MS) {
    lastDisplayMs_ = nowMs;
    display_.update(getStateName(),
                    battery_.getPercent(),
                    bag_.getPercent(),
                    getSessionMs());
  }

  webServer_.update(nowMs);

  // Output JSON ogni secondo — letto dal monitor Python via RFC2217 serial
  if (nowMs - lastJsonMs_ >= 1000) {
    lastJsonMs_ = nowMs;
    Pose p = drive_.getPose();
    Serial.printf(
      "{\"state\":\"%s\",\"battery\":%d,\"bag\":%d,\"x\":%.2f,\"y\":%.2f,\"heading\":%d,\"session_ms\":%lu}\n",
      getStateName(), (int)battery_.getPercent(), bag_.getPercent(),
      p.x, p.y, (int)p.heading, getSessionMs()
    );
  }

  // Comandi da Serial (monitor Python → handleCommand)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.printf("[cmd] ricevuto: %s\n", cmd.c_str());
      handleCommand(cmd.c_str());
    }
  }

  bool pressed = buttonPressed(nowMs);

  // Stop universale da pulsante
  if (pressed && state_ != RobotState::IDLE) {
    enterState(RobotState::IDLE, nowMs);
    return;
  }

  switch (state_) {
    // ----------------------------------------------------------
    case RobotState::IDLE:
      if (pressed) enterState(RobotState::CLEANING, nowMs);
      break;

    // ----------------------------------------------------------
    case RobotState::CLEANING:
      // Priorità: batteria bassa → RETURN_BASE
      if (battery_.isLow()) { enterState(RobotState::RETURN_BASE, nowMs); break; }
      // Sacca piena → FULL_BAG
      if (bag_.isFull())    { enterState(RobotState::FULL_BAG,   nowMs); break; }
      // Bordo rilevato → retromarcia
      if (edge_.edgeDetected()) { enterState(RobotState::AVOID, nowMs); break; }
      // Ostacolo frontale → AVOID
      if (sonar_.obstacleAhead()) { enterState(RobotState::AVOID, nowMs); break; }
      // Angolo rilevato → CORNER
      if (sonar_.cornerLeft() || sonar_.cornerRight()) {
        enterState(RobotState::CORNER, nowMs); break;
      }
      // Muro laterale → WALL_FOLLOW
      if (sonar_.wallLeft() || sonar_.wallRight()) {
        enterState(RobotState::WALL_FOLLOW, nowMs); break;
      }
      // Navigazione boustrophedon normale
      pattern_.update(nowMs);
      if (pattern_.isComplete()) enterState(RobotState::IDLE, nowMs);
      break;

    // ----------------------------------------------------------
    case RobotState::WALL_FOLLOW:
      if (battery_.isLow())  { enterState(RobotState::RETURN_BASE, nowMs); break; }
      if (bag_.isFull())     { enterState(RobotState::FULL_BAG,    nowMs); break; }
      if (sonar_.obstacleAhead()) { enterState(RobotState::AVOID, nowMs); break; }
      // Angolo rilevato durante wall follow
      if (sonar_.cornerLeft() || sonar_.cornerRight()) {
        enterState(RobotState::CORNER, nowMs); break;
      }
      wallFollower_.update();
      // Se il muro è perso torniamo al pattern
      if (wallFollower_.isWallLost()) enterState(RobotState::CLEANING, nowMs);
      break;

    // ----------------------------------------------------------
    case RobotState::CORNER:
      cornerRoutine_.update(nowMs);
      if (cornerRoutine_.isComplete()) enterState(RobotState::WALL_FOLLOW, nowMs);
      break;

    // ----------------------------------------------------------
    case RobotState::AVOID: {
      unsigned long elapsed = nowMs - stateEnteredMs_;
      if (elapsed < timing::AVOID_BACKUP_MS) {
        // retromarcia in corso
      } else if (elapsed < timing::AVOID_BACKUP_MS + timing::AVOID_TURN_MS) {
        // rotazione
        if (elapsed == timing::AVOID_BACKUP_MS) {
          drive_.stop();
          delay(50);
          drive_.turnRight(nav_cfg::SPEED_TURN);
        }
      } else {
        drive_.stop();
        enterState(RobotState::CLEANING, nowMs);
      }
      break;
    }

    // ----------------------------------------------------------
    case RobotState::RETURN_BASE: {
      // Strategia semplificata: torna all'origine (0,0) via odometria
      Pose p = drive_.getPose();
      float dist = sqrtf(p.x * p.x + p.y * p.y);
      if (dist < 0.2f) {
        // Arrivati alla base
        enterState(RobotState::IDLE, nowMs);
        break;
      }
      // Calcola angolo verso l'origine
      float targetAngle = atan2f(-p.y, -p.x) * 180.0f / M_PI;
      if (targetAngle < 0) targetAngle += 360.0f;
      float delta = targetAngle - p.heading;
      while (delta >  180.0f) delta -= 360.0f;
      while (delta < -180.0f) delta += 360.0f;

      if (fabsf(delta) > 10.0f) {
        // Allineati verso l'origine
        if (delta > 0) drive_.turnLeft(nav_cfg::SPEED_SLOW);
        else           drive_.turnRight(nav_cfg::SPEED_SLOW);
      } else {
        drive_.forward(nav_cfg::SPEED_SLOW);
      }
      break;
    }

    // ----------------------------------------------------------
    case RobotState::FULL_BAG:
      // Aspetta comando manuale (reset da pulsante già gestito sopra)
      break;
  }
}
