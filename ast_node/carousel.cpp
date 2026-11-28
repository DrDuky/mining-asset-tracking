#include "carousel.h"
#include "config.h"

// ---- PWM helpers that work with both Arduino-ESP32 core 2.x and 3.x
static const uint8_t CH_IN1 = 0, CH_IN2 = 1;
static void pwmBegin(uint8_t pin, uint8_t ch) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(pin, PWM_FREQ_HZ, 8);
#else
  ledcSetup(ch, PWM_FREQ_HZ, 8);
  ledcAttachPin(pin, ch);
#endif
}
static void pwmWrite(uint8_t pin, uint8_t ch, uint8_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

// ---- Encoder: counts on every edge of channel A, channel B gives the direction
static volatile long encoderPos = 0;
static void IRAM_ATTR encoderISR() {
  bool a = digitalRead(PIN_ENC_A);
  bool b = digitalRead(PIN_ENC_B);
  encoderPos += (a == b) ? 1 : -1;       // swap the two encoder wires if the carousel counts backwards
}

void Carousel::begin() {
  pwmBegin(PIN_MOTOR_IN1, CH_IN1);
  pwmBegin(PIN_MOTOR_IN2, CH_IN2);
  stop();
  pinMode(PIN_ENC_A, INPUT);
  pinMode(PIN_ENC_B, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  _target = position();
}

long Carousel::position() const {
  noInterrupts();
  long p = encoderPos;
  interrupts();
  return p;
}

void Carousel::drive(int duty) {
  duty = constrain(duty, -255, 255);
  if (duty >= 0) { pwmWrite(PIN_MOTOR_IN1, CH_IN1, duty);  pwmWrite(PIN_MOTOR_IN2, CH_IN2, 0); }
  else           { pwmWrite(PIN_MOTOR_IN1, CH_IN1, 0);     pwmWrite(PIN_MOTOR_IN2, CH_IN2, -duty); }
}

void Carousel::stop() {
  pwmWrite(PIN_MOTOR_IN1, CH_IN1, 255);   // both inputs high = brake on the DRV8871
  pwmWrite(PIN_MOTOR_IN2, CH_IN2, 255);
  _moving = false;
  _integ = 0;
}

void Carousel::setDisabled(bool d) {
  _disabled = d;
  if (d) stop();
}

void Carousel::requestNext() {
  if (_disabled || _moving || _fault) return;
  _target = position() + PULSES_PER_SLOT;
  _slot = (_slot + 1) % CAROUSEL_SLOTS;
  _integ = 0;
  _moving = true;
  _moveStart = _lastPosChange = millis();
  _lastPos = position();
}

void Carousel::update() {
  uint32_t now = millis();
  if (now - _lastCtl < CONTROL_PERIOD_MS) return;
  float dt = (now - _lastCtl) / 1000.0f;
  _lastCtl = now;
  if (!_moving) return;

  long pos = position();
  long err = _target - pos;

  if (labs(err) <= POSITION_TOL) { stop(); return; }                  // arrived

  if (pos != _lastPos) { _lastPos = pos; _lastPosChange = now; }
  if ((now - _lastPosChange) > STUCK_MS) {                            // driven but not turning: jammed, or
    stop(); _fault = true; return;                                    // the emergency stop cut the motor power
  }
  if ((now - _moveStart) > MOVE_TIMEOUT_MS) { stop(); _fault = true; return; }   // too slow

  // PI control: the setpoint is the target position, the encoder is the feedback, the output is the PWM duty.
  _integ = constrain(_integ + err * dt, -PID_I_LIMIT, PID_I_LIMIT);
  float u = PID_KP * err + PID_KI * _integ;
  int duty = (int)constrain(fabsf(u), (float)MIN_DUTY, (float)MAX_DUTY);   // MIN_DUTY beats motor friction
  drive(u >= 0 ? duty : -duty);
}
