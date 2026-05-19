#include "sensors/Camera.h"
#include "Config.h"
#include <Arduino.h>

// ================================================================
// Blob detection su frame OV2640 in scala di grigi.
// Su hardware Wokwi / senza camera → begin() ritorna false e
// isDirtyZone() ritorna sempre false (nessun falso positivo).
// Per abilitare su hardware reale: decommentare #define USE_CAMERA
// e assicurarsi che la scheda abbia il connettore DVP (ESP32-S3-CAM)
// ================================================================

// #define USE_CAMERA   // decommentare su hardware reale

#ifdef USE_CAMERA
#include "esp_camera.h"

static camera_config_t camConfig() {
  camera_config_t c{};
  c.pin_pwdn  = cam_pins::PWDN;
  c.pin_reset = cam_pins::RESET;
  c.pin_xclk  = cam_pins::XCLK;
  c.pin_sscb_sda = cam_pins::SIOD;
  c.pin_sscb_scl = cam_pins::SIOC;
  c.pin_vsync = cam_pins::VSYNC;
  c.pin_href  = cam_pins::HREF;
  c.pin_pclk  = cam_pins::PCLK;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer   = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_GRAYSCALE;
  c.frame_size   = FRAMESIZE_QVGA;   // 320×240
  c.jpeg_quality = 12;
  c.fb_count     = 1;
  return c;
}
#endif

bool Camera::begin() {
#ifdef USE_CAMERA
  camera_config_t cfg = camConfig();
  esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    Serial.printf("[CAM] Init fallita: 0x%x\n", err);
    return false;
  }
  available_ = true;
  Serial.println(F("[CAM] OV2640 pronta"));
  return true;
#else
  Serial.println(F("[CAM] Camera disabilitata (Wokwi/stub)"));
  return false;
#endif
}

void Camera::update(unsigned long nowMs) {
  if (!available_) return;
  if (nowMs - lastCaptureMs_ < timing::CAMERA_INTERVAL_MS) return;
  lastCaptureMs_ = nowMs;
  dirtyZone_ = detectBlob();
}

bool Camera::detectBlob() {
#ifdef USE_CAMERA
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return false;

  int darkPixels = 0;
  for (size_t i = 0; i < fb->len; i++) {
    if (fb->buf[i] < thresholds::BLOB_DARK_THR) darkPixels++;
  }
  esp_camera_fb_return(fb);
  return darkPixels >= thresholds::BLOB_MIN_PIXELS;
#else
  return false;
#endif
}
