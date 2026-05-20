#include "display/DisplayManager.h"
#include "Config.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static Adafruit_SSD1306 oled(128, 64, &Wire, -1);

bool DisplayManager::begin() {
  available_ = oled.begin(SSD1306_SWITCHCAPVCC, i2c_addr::OLED);
  if (available_) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(20, 24);
    oled.print(F("GARDEN-BOT v1.0"));
    oled.display();
    delay(1000);
    Serial.println(F("[OLED] Display pronto"));
  } else {
    Serial.println(F("[OLED] Display NON trovato"));
  }
  return available_;
}

// Disegna una barra di avanzamento orizzontale
void DisplayManager::drawBar(uint8_t x, uint8_t y, uint8_t widthMax, uint8_t pct) {
  uint8_t filled = (uint8_t)((float)widthMax * pct / 100.0f);
  oled.drawRect(x, y, widthMax, 6, SSD1306_WHITE);
  if (filled > 2) oled.fillRect(x + 1, y + 1, filled - 2, 4, SSD1306_WHITE);
}

String DisplayManager::formatTime(unsigned long ms) {
  unsigned long s = ms / 1000;
  unsigned long h = s / 3600; s %= 3600;
  unsigned long m = s / 60;   s %= 60;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
  return String(buf);
}

void DisplayManager::update(const char* state, float batPct, uint8_t bagPct, unsigned long sessionMs) {
  if (!available_) return;

  oled.clearDisplay();
  oled.setTextSize(1);

  // Riga 1: stato
  oled.setCursor(0, 0);
  oled.print(state);

  // Riga 2: batteria
  oled.setCursor(0, 14);
  oled.printf("BAT %3d%%", (int)batPct);
  drawBar(44, 15, 82, (uint8_t)batPct);

  // Riga 3: sacca
  oled.setCursor(0, 28);
  oled.printf("SAC %3d%%", bagPct);
  drawBar(44, 29, 82, bagPct);

  // Riga 4: tempo sessione
  oled.setCursor(0, 50);
  oled.print(F("T "));
  oled.print(formatTime(sessionMs));

  oled.display();
}
