// strain_gauge.h - analog weight sensor: load cell -> AD623 (gain ~910) -> 50 Hz low-pass -> 12-bit ADC.
#pragma once
#include <Arduino.h>
#include <Preferences.h>

class StrainGauge {
 public:
  void  begin();
  void  update();                 // call often: samples, averages and filters the ADC
  float weightKg() const;         // last good weight (kept if the sensor fails)
  uint16_t rawCounts() const { return _raw; }
  void  tare();                   // current load becomes 0 kg (saved in flash)
  bool  calibrate(float knownKg); // put a known weight on the carousel (after tare); saves the scale
  bool  failed() const { return _failed; }

 private:
  Preferences _prefs;
  float    _zeroCounts = 0;
  float    _kgPerCount = 0;
  float    _filtered   = 0;
  float    _lastGoodKg = 0;
  uint16_t _raw        = 0;
  uint16_t _lastRaw    = 0;
  bool     _failed     = false;
  bool     _primed     = false;
  uint32_t _lastSample = 0;
  uint32_t _badSince   = 0;
  uint32_t _changedAt  = 0;
};
