#include "latch_sensor.h"
#include "config.h"

void LatchSensor::begin() {
  pinMode(PIN_LATCH_IR, INPUT);
  _open = _candidate = (digitalRead(PIN_LATCH_IR) == LATCH_OPEN_LEVEL);
  _since = _openedAt = millis();
}

void LatchSensor::update() {
  bool reading = (digitalRead(PIN_LATCH_IR) == LATCH_OPEN_LEVEL);
  uint32_t now = millis();
  if (reading != _candidate) {            // input changed: restart the debounce timer
    _candidate = reading;
    _since = now;
  } else if (_candidate != _open && (now - _since) >= LATCH_DEBOUNCE_MS) {
    _open = _candidate;                   // stable long enough: accept the new state
    _changed = true;
    if (_open) _openedAt = now;
  }
}

bool LatchSensor::takeChanged() {
  bool c = _changed;
  _changed = false;
  return c;
}

bool LatchSensor::openTooLong() const {
  return _open && (millis() - _openedAt) > LATCH_ALERT_MS;
}
