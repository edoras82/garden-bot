#pragma once
#include <Arduino.h>

class RobotController;

// ================================================================
// WebServer — HTTP + WebSocket + REST API sull'ESP32-S3
// Dashboard: http://garden-bot.local (mDNS)
// REST:  GET /status   → JSON stato
//        POST /command → {"cmd":"start|stop|return_base"}
// WS:    ws://garden-bot.local/ws → push periodico stato
// ================================================================

class WebServer {
public:
  void begin(RobotController* robot);
  void update(unsigned long nowMs);

  // Invia notifica push via WebSocket (sacca piena, batteria scarica)
  void notifyAlert(const char* message);

  bool isConnected() const { return wifiOk_; }

private:
  RobotController* robot_  = nullptr;
  bool wifiOk_             = false;
  unsigned long lastPushMs_ = 0;

  void connectWiFi();
  void setupRoutes();
  void pushStatus();
  String buildStatusJson(bool forWs);
};
