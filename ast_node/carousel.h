// carousel.h - DC motor (DRV8871) + Hall encoder position control for the equipment carousel.
// Each press of the select button moves the carousel to the next tool position.
#pragma once
#include <Arduino.h>

class Carousel {
 public:
  void begin();
  void update();                 // call every loop: runs the control loop every 10 ms
  void requestNext();            // move to the next tool position
  void stop();                   // brake the motor now
  void clearFault() { _fault = false; }
  bool moving() const { return _moving; }
  bool fault() const { return _fault; }      // stuck, or did not reach the setpoint in 5 s -> status OVERRIDE
  long position() const;                     // encoder pulses
  uint8_t slot() const { return _slot; }
  void setDisabled(bool d);                  // used on low battery: no more moves
 private:
  void drive(int duty);                      // duty > 0 forward, < 0 reverse
  long     _target = 0;
  uint8_t  _slot = 0;
  bool     _moving = false;
  bool     _fault = false;
  bool     _disabled = false;
  float    _integ = 0;
  long     _lastPos = 0;
  uint32_t _lastCtl = 0, _moveStart = 0, _lastPosChange = 0;
};
