#pragma once
#include <Arduino.h>

// ================================================================
// DisplayManager — OLED SSD1306 128×64 via I2C
// Layout 4 righe:
//   Riga 1: stato robot
//   Riga 2: batteria % con barra grafica
//   Riga 3: sacca   % con barra grafica
//   Riga 4: tempo sessione
// ================================================================

class DisplayManager {
public:
  bool begin();    // false se display non trovato
  void update(const char* state, float batPct, uint8_t bagPct, unsigned long sessionMs);

private:
  bool available_ = false;

  void drawBar(uint8_t x, uint8_t y, uint8_t widthMax, uint8_t pct);
  static String formatTime(unsigned long ms);
};
