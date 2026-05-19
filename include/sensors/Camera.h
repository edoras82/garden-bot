#pragma once
#include <Arduino.h>

// ================================================================
// Camera — OV2640 blob detection per rilevamento sporco
// Analizza frame in scala di grigi, cerca zone scure su
// piastrellatura chiara. Attiva solo ogni CAMERA_INTERVAL_MS.
// Su hardware senza camera (Wokwi) ritorna sempre false.
// ================================================================

class Camera {
public:
  bool begin();   // false se camera non inizializzata
  void update(unsigned long nowMs);

  bool isDirtyZone()   const { return dirtyZone_; }
  bool isAvailable()   const { return available_; }

private:
  bool available_ = false;
  bool dirtyZone_ = false;
  unsigned long lastCaptureMs_ = 0;

  bool detectBlob();
};
