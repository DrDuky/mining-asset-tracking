// latch_sensor.h - IR sensor that reports whether the explosive magazine latch is closed.
#pragma once
#include <Arduino.h>

class LatchSensor {
 public:
  void begin();
  void update();
  bool isOpen() const { return _open; }
  bool takeChanged();            // true once after every open/closed change
  bool openTooLong() const;      // open for more than 5 minutes
 private:
  bool     _open      = false;
  bool     _candidate = false;
  bool     _changed   = false;
  uint32_t _since     = 0;
  uint32_t _openedAt  = 0;
};
