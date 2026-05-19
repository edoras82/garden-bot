#pragma once
#include <Arduino.h>

// ================================================================
// EdgeSensor — 4x TCRT5000 infrarossi sotto chassis
// Rileva il bordo della zona piastrellata (uscita dall'area)
// LOW = superficie scura / nessuna riflessione = BORDO rilevato
// ================================================================

class EdgeSensor {
public:
  void begin();
  void update();

  bool edgeDetected()      const;  // almeno un sensore sul bordo
  bool frontEdgeLeft()     const { return fl_; }
  bool frontEdgeRight()    const { return fr_; }
  bool rearEdgeLeft()      const { return rl_; }
  bool rearEdgeRight()     const { return rr_; }

private:
  bool fl_ = false;
  bool fr_ = false;
  bool rl_ = false;
  bool rr_ = false;
};
