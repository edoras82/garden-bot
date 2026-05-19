#pragma once
#include <Arduino.h>

// ================================================================
// BagSensor — VL53L0X TOF via I2C
// Misura la distanza dall'apertura della sacca alla superficie
// delle foglie accumulate. Distanza bassa = sacca piena.
// Se VL53L0X non disponibile → riporta 0% (sacca vuota)
// ================================================================

class BagSensor {
public:
  bool begin();
  void update();

  uint16_t getDistanceMm() const { return distMm_; }
  uint8_t  getPercent()    const { return percent_; }  // 0=vuota 100=piena
  bool     isFull()        const;
  bool     isAvailable()   const { return available_; }

private:
  uint16_t distMm_    = 500;
  uint8_t  percent_   = 0;
  bool     available_ = false;

  // Distanza massima (sacca vuota) e minima (sacca piena)
  static constexpr uint16_t DIST_EMPTY_MM = 500;
  static constexpr uint16_t DIST_FULL_MM  = 50;
};
