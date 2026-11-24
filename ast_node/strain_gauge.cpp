#include "strain_gauge.h"
#include "config.h"

void StrainGauge::begin() {
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_STRAIN_ADC, ADC_11db);   // full 0 - 3.3 V range
  _prefs.begin("strain", false);
  _zeroCounts = _prefs.getFloat("zero", 0.0f);
  _kgPerCount = _prefs.getFloat("scale", STRAIN_FULL_LOAD_KG / STRAIN_FULL_LOAD_COUNTS);
  _changedAt = millis();
}

void StrainGauge::update() {
  uint32_t now = millis();
  if (now - _lastSample < 20) return;                   // sample every 20 ms
  _lastSample = now;

  uint32_t sum = 0;
  for (uint8_t i = 0; i < 8; i++) sum += analogRead(PIN_STRAIN_ADC);
  _raw = sum / 8;

  if (!_primed) { _filtered = _raw; _primed = true; }
  _filtered += 0.2f * ((float)_raw - _filtered);        // smooth the reading (exponential filter)

  // Failure detection: stuck at 0 or full scale, or a value that never changes.
  bool outOfRange = (_raw <= STRAIN_FAIL_LOW) || (_raw >= STRAIN_FAIL_HIGH);
  if (outOfRange) {
    if (_badSince == 0) _badSince = now;
  } else {
    _badSince = 0;
  }
  if (_raw != _lastRaw) { _lastRaw = _raw; _changedAt = now; }
  bool flat = (now - _changedAt) > STRAIN_FLAT_MS;
  _failed = (_badSince != 0 && (now - _badSince) > STRAIN_FAIL_HOLD_MS) || flat;

  if (!_failed) {
    float kg = (_filtered - _zeroCounts) * _kgPerCount;
    _lastGoodKg = (kg < 0.0f && kg > -0.5f) ? 0.0f : kg;
  }
}

float StrainGauge::weightKg() const { return _lastGoodKg; }

void StrainGauge::tare() {
  _zeroCounts = _filtered;
  _prefs.putFloat("zero", _zeroCounts);
}

bool StrainGauge::calibrate(float knownKg) {
  float counts = _filtered - _zeroCounts;
  if (knownKg <= 0.0f || counts < 50.0f) return false;   // too little signal to calibrate
  _kgPerCount = knownKg / counts;
  _prefs.putFloat("scale", _kgPerCount);
  return true;
}
