#pragma once
#include <stdint.h>

// ================================================================
// Config.h — Configurazione centralizzata garden-bot
// Modifica qui pin, soglie, SSID WiFi e parametri PID
// ================================================================

// --- WiFi --------------------------------------------------------
#ifdef WOKWI_SIM
// Simulazione Wokwi: rete virtuale automatica, nessuna password
namespace wifi_cfg {
  constexpr char SSID[]     = "Wokwi-GUEST";
  constexpr char PASSWORD[] = "";
  constexpr char HOSTNAME[] = "garden-bot";
  constexpr uint16_t HTTP_PORT = 80;
}
#else
// Hardware reale: inserisci qui le tue credenziali WiFi di casa
namespace wifi_cfg {
  constexpr char SSID[]     = "NomeReteWiFi";   // <-- modifica
  constexpr char PASSWORD[] = "PasswordWiFi";   // <-- modifica
  constexpr char HOSTNAME[] = "garden-bot";
  constexpr uint16_t HTTP_PORT = 80;
}
#endif

// --- I2C bus condiviso (BNO055, INA219, VL53L0X, OLED SSD1306) --
namespace i2c_pins {
  constexpr uint8_t SDA = 8;
  constexpr uint8_t SCL = 9;
}

// --- Driver BTS7960 — motore sinistro ----------------------------
// RPWM alto = avanti, LPWM alto = indietro (mai entrambi alti)
namespace drive_pins {
  constexpr uint8_t LEFT_RPWM  = 1;
  constexpr uint8_t LEFT_LPWM  = 2;
  constexpr uint8_t RIGHT_RPWM = 3;
  constexpr uint8_t RIGHT_LPWM = 4;
  // Encoder hall 500 PPR (interrupt su fronte di salita)
  constexpr uint8_t ENC_L_A    = 5;
  constexpr uint8_t ENC_L_B    = 6;
  constexpr uint8_t ENC_R_A    = 7;
  constexpr uint8_t ENC_R_B    = 15;
}

// --- 6x HC-SR04 — trigger individuale, echo separato -----------
namespace sonar_pins {
  // Trigger
  constexpr uint8_t FRONT_TRIG  = 16;
  constexpr uint8_t BACK_TRIG   = 17;
  constexpr uint8_t LEFT_TRIG   = 18;
  constexpr uint8_t RIGHT_TRIG  = 19;
  constexpr uint8_t DIAG_L_TRIG = 20;
  constexpr uint8_t DIAG_R_TRIG = 21;
  // Echo
  constexpr uint8_t FRONT_ECHO  = 35;
  constexpr uint8_t BACK_ECHO   = 36;
  constexpr uint8_t LEFT_ECHO   = 37;
  constexpr uint8_t RIGHT_ECHO  = 38;
  constexpr uint8_t DIAG_L_ECHO = 39;
  constexpr uint8_t DIAG_R_ECHO = 40;
}

// --- 4x TCRT5000 — sensori bordo (LOW = fuori piastrellatura) ---
namespace edge_pins {
  constexpr uint8_t FL = 41;  // fronte-sinistra
  constexpr uint8_t FR = 42;  // fronte-destra
  constexpr uint8_t RL = 43;  // retro-sinistra
  constexpr uint8_t RR = 44;  // retro-destra
}

// --- Attuatori pulizia ------------------------------------------
namespace cleaning_pins {
  constexpr uint8_t BRUSH_L  = 10;  // spazzola sinistra
  constexpr uint8_t BRUSH_R  = 11;  // spazzola destra
  constexpr uint8_t FAN_MAIN = 12;  // ventola aspirazione principale
  constexpr uint8_t FAN_BLOW = 13;  // ventola soffiaggio angoli
}

// --- LED di stato -----------------------------------------------
namespace led_pins {
  constexpr uint8_t GREEN = 45;  // attivo/cleaning (con 10k pulldown per boot)
  constexpr uint8_t RED   = 46;  // errore (con 10k pulldown per boot)
  constexpr uint8_t BLUE  = 47;  // WiFi connesso
}

// --- Pulsante fisico start/stop ---------------------------------
namespace button_pins {
  constexpr uint8_t START = 0;  // GPIO0 = tasto BOOT presente sul DevKit
}

// --- OV2640 Camera (DVP) — non simulata in Wokwi ---------------
// Produzione: usare scheda ESP32-S3-CAM con pinout DVP dedicato
namespace cam_pins {
  constexpr int8_t PWDN  = -1;
  constexpr int8_t RESET = -1;
  constexpr int8_t XCLK  = 14;
  constexpr int8_t SIOD  = 48;   // SCCB data (I2C separato dai sensori)
  constexpr int8_t SIOC  = 47;   // SCCB clock
  constexpr int8_t VSYNC = -1;   // definire su scheda CAM dedicata
  constexpr int8_t HREF  = -1;
  constexpr int8_t PCLK  = -1;
}

// --- Indirizzi I2C ----------------------------------------------
namespace i2c_addr {
  constexpr uint8_t OLED    = 0x3C;
  constexpr uint8_t BNO055  = 0x28;
  constexpr uint8_t INA219  = 0x40;
  constexpr uint8_t VL53L0X = 0x29;
}

// --- Soglie sensori ---------------------------------------------
namespace thresholds {
  constexpr float OBSTACLE_FRONT_CM  = 25.0f;  // ostacolo frontale → AVOID
  constexpr float WALL_FOLLOW_CM     = 8.0f;   // distanza muro per wall follow
  constexpr float WALL_FOLLOW_MAX_CM = 20.0f;  // muro perso se oltre questa distanza
  constexpr float CORNER_DETECT_CM   = 10.0f;  // 2 sensori laterali → angolo rilevato
  constexpr float SONAR_MAX_CM       = 400.0f; // nessun eco = distanza massima
  constexpr float BATTERY_LOW_PCT    = 20.0f;  // sotto il 20% → RETURN_BASE
  constexpr uint16_t BAG_FULL_MM     = 50;     // VL53L0X sotto 50mm → sacca piena
  // Camera blob detection
  constexpr int BLOB_MIN_PIXELS      = 200;
  constexpr uint8_t BLOB_DARK_THR    = 80;     // soglia grigio (0-255)
}

// --- Parametri navigazione boustrophedon -------------------------
namespace nav_cfg {
  constexpr float AREA_WIDTH_M   = 10.0f;
  constexpr float AREA_HEIGHT_M  = 10.0f;
  constexpr float STRIPE_WIDTH_M = 0.25f;  // larghezza passata (25 cm)
  constexpr float WHEEL_BASE_M   = 0.22f;  // interasse ruote
  constexpr float WHEEL_DIAM_M   = 0.08f;  // diametro ruota 80mm
  constexpr int   ENCODER_PPR    = 500;    // impulsi per giro encoder

  // PID wall follow (Kp, Ki, Kd)
  constexpr float WF_KP = 1.2f;
  constexpr float WF_KI = 0.02f;
  constexpr float WF_KD = 0.5f;

  // Velocità PWM (0-255)
  constexpr uint8_t SPEED_NORMAL = 150;
  constexpr uint8_t SPEED_SLOW   = 80;
  constexpr uint8_t SPEED_TURN   = 110;

  // Corner routine
  constexpr uint16_t CORNER_APPROACH_MM  = 200;   // avvicinarsi a 20 cm dall'angolo
  constexpr unsigned long CORNER_BLOW_MS = 4000;  // soffiaggio angolo
  constexpr unsigned long CORNER_FAN_MS  = 2000;  // aspirazione post-soffiaggio
}

// --- Temporizzazioni (ms) ----------------------------------------
namespace timing {
  constexpr unsigned long SENSE_INTERVAL_MS     = 100;
  constexpr unsigned long CAMERA_INTERVAL_MS    = 2000;
  constexpr unsigned long DISPLAY_INTERVAL_MS   = 500;
  constexpr unsigned long WS_PUSH_INTERVAL_MS   = 1000;
  constexpr unsigned long BUTTON_DEBOUNCE_MS    = 50;
  constexpr unsigned long AVOID_BACKUP_MS       = 600;
  constexpr unsigned long AVOID_TURN_MS         = 750;
}

// --- LEDC canali PWM (ESP32 hardware PWM) -----------------------
namespace ledc_cfg {
  constexpr uint32_t FREQ_HZ    = 20000;  // 20kHz, inudibile
  constexpr uint8_t  RESOLUTION = 8;     // 8-bit: valori 0-255
  constexpr uint8_t CH_LEFT_R   = 0;
  constexpr uint8_t CH_LEFT_L   = 1;
  constexpr uint8_t CH_RIGHT_R  = 2;
  constexpr uint8_t CH_RIGHT_L  = 3;
  constexpr uint8_t CH_BRUSH_L  = 4;
  constexpr uint8_t CH_BRUSH_R  = 5;
  constexpr uint8_t CH_FAN_MAIN = 6;
  constexpr uint8_t CH_FAN_BLOW = 7;
}

constexpr unsigned long SERIAL_BAUD = 115200;
