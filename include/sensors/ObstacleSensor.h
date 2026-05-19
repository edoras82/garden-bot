#pragma once
#include <Arduino.h>

// ================================================================
// ObstacleSensor — gestisce 6x HC-SR04 ultrasonici
// Disposizione: frontale, posteriore, sinistra, destra,
//               diagonale-sinistra, diagonale-destra
// Trigger individuale per ogni sensore, senza crosstalk
// ================================================================

class ObstacleSensor {
public:
  // Indice sensore (usato in getDistance())
  enum Sensor { FRONT = 0, BACK, LEFT, RIGHT, DIAG_L, DIAG_R, COUNT };

  void begin();

  // Aggiorna le distanze di tutti i sensori (bloccante ~60 ms)
  void update();

  // Restituisce la distanza in cm dell'ultimo update()
  float getDistance(Sensor s) const { return distances_[s]; }

  bool obstacleAhead()    const;   // frontale < soglia
  bool wallLeft()         const;   // muro a sinistra entro soglia
  bool wallRight()        const;   // muro a destra entro soglia
  bool wallDiagLeft()     const;
  bool wallDiagRight()    const;
  bool cornerLeft()       const;   // sinistra + diag-sinistra
  bool cornerRight()      const;   // destra  + diag-destra

private:
  float distances_[COUNT]{};

  float pingCm(uint8_t trigPin, uint8_t echoPin);
};
