// config.h - pins, constants and tuning values for one Asset & Material Tracking (AST) node.
// Target board: ESP32-32E (ESP32-WROOM). All values marked "calibrate" must be measured on the built node.
#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------- Node identity and timing
#define NODE_ID                "AST-01"
constexpr uint32_t RECORD_INTERVAL_MS = 5000;     // one record every 5 s (or on an event)
constexpr uint32_t LINK_LOST_MS       = 120000;   // no LoRa acknowledgement for 2 min -> LINK_LOST
constexpr uint8_t  SD_KEEP_DAYS       = 7;        // keep 7 daily log files on the microSD card
constexpr uint32_t WDT_TIMEOUT_S      = 5;        // watchdog: reboot if the loop freezes for 5 s

// ---------------------------------------------------------------- Pins
// Shared SPI bus (default VSPI): SCK = 18, MISO = 19, MOSI = 23. Each device has its own chip select.
constexpr uint8_t PIN_LORA_CS   = 5;     // RFM95W (SX1276)
constexpr uint8_t PIN_LORA_RST  = 17;
constexpr uint8_t PIN_LORA_DIO0 = 16;    // NOTE: GPIO16/17 are used by PSRAM on WROVER boards; use a WROOM board
constexpr uint8_t PIN_SD_CS     = 13;    // microSD board
constexpr uint8_t PIN_PN532_SS  = 27;    // PN532 NFC/RFID reader, set to SPI mode with its DIP switches

constexpr uint8_t PIN_STRAIN_ADC = 34;   // AD623 output through the 50 Hz low-pass filter (ADC1, input only)
constexpr uint8_t PIN_BATT_ADC   = 35;   // LiPo voltage through a 1:2 divider (ADC1, input only)
constexpr uint8_t PIN_LATCH_IR   = 32;   // IR sensor on the explosive magazine latch
constexpr uint8_t PIN_SELECT_BTN = 33;   // worker's select push-button (to GND, internal pull-up)

constexpr uint8_t PIN_MOTOR_IN1  = 25;   // DRV8871 IN1 (PWM, forward)
constexpr uint8_t PIN_MOTOR_IN2  = 26;   // DRV8871 IN2 (PWM, reverse)
constexpr uint8_t PIN_ENC_A      = 36;   // Hall encoder channel A (input only)
constexpr uint8_t PIN_ENC_B      = 39;   // Hall encoder channel B (input only)
// The emergency stop button is hard-wired to the motor power and is NOT read by the ESP32 (REQ-AST-M06).

// ---------------------------------------------------------------- Strain gauge (REQ-AST-M02, M03)
// Load cell 1.0 mV/V at 3.3 V excitation = 3.3 mV at 50 kg. AD623 gain = 1 + 100k / 110 ohm = about 910,
// so full load is about 3.0 V at the ADC, which is about 3723 counts of 4095.
constexpr float    STRAIN_FULL_LOAD_KG     = 50.0f;
constexpr float    STRAIN_FULL_LOAD_COUNTS = 3723.0f;  // calibrate with a known weight (command: c <kg>)
constexpr uint16_t STRAIN_FAIL_LOW         = 20;       // reading stuck at 0 -> amplifier or wiring failure
constexpr uint16_t STRAIN_FAIL_HIGH        = 4080;     // reading stuck at full scale
constexpr uint32_t STRAIN_FAIL_HOLD_MS     = 2000;     // how long it must stay there
constexpr uint32_t STRAIN_FLAT_MS          = 60000;    // identical raw value for 60 s -> sensor not changing

// ---------------------------------------------------------------- Latch IR sensor (REQ-AST-C05)
constexpr uint8_t  LATCH_OPEN_LEVEL   = HIGH;          // pin level when the latch is open (check with the real sensor)
constexpr uint32_t LATCH_DEBOUNCE_MS  = 50;
constexpr uint32_t LATCH_ALERT_MS     = 5UL * 60UL * 1000UL;  // open for more than 5 min -> alert

// ---------------------------------------------------------------- RFID (REQ-AST-C03, C06)
constexpr uint32_t RFID_POLL_MS       = 200;           // how often the PN532 is asked for a tag
constexpr uint32_t RFID_REPEAT_MS     = 2000;          // ignore the same tag for 2 s after a read

// ---------------------------------------------------------------- BLE scan (REQ-AST-M01, C04)
// Only beacons whose advertised name starts with this prefix are tracked. Program the Fermion beacons with a
// name such as "AST-0001". Use an empty string "" to track every BLE device (useful for bench tests).
#define BEACON_NAME_PREFIX     "AST-"
constexpr uint8_t  BLE_MAX_BEACONS    = 16;
constexpr uint32_t BLE_REPORT_AGE_MS  = 5000;          // a beacon counts as "seen" if heard in the last 5 s

// ---------------------------------------------------------------- Carousel motor (REQ-AST-M04)
constexpr uint8_t  CAROUSEL_SLOTS     = 6;             // number of tool positions (calibrate)
constexpr long     PULSES_PER_SLOT    = 300;           // encoder pulses between two positions (calibrate)
constexpr long     POSITION_TOL       = 4;             // stop within +/- 4 pulses of the setpoint
constexpr float    PID_KP             = 0.8f;          // duty per pulse of error (tune on the real carousel)
constexpr float    PID_KI             = 0.4f;          // duty per pulse-second, helps when a load is added
constexpr float    PID_I_LIMIT        = 120.0f;
constexpr uint8_t  MIN_DUTY           = 60;            // below this the motor does not turn
constexpr uint8_t  MAX_DUTY           = 255;
constexpr uint32_t CONTROL_PERIOD_MS  = 10;
constexpr uint32_t MOVE_TIMEOUT_MS    = 5000;          // requirement: reach the setpoint within 5 s
constexpr uint32_t STUCK_MS           = 500;           // no encoder pulses for 0.5 s while driven -> stuck
constexpr uint32_t PWM_FREQ_HZ        = 20000;

// ---------------------------------------------------------------- Battery (REQ-AST-C08)
constexpr float    BATT_DIVIDER       = 2.0f;          // 100k / 100k divider
constexpr float    BATT_LOW_VOLTS     = 3.4f;          // below this: flush the SD card and stop the motor

// ---------------------------------------------------------------- LoRa (REQ-AST-M05)
constexpr long     LORA_FREQUENCY     = 915E6;         // 915 MHz (North America)
constexpr int      LORA_TX_POWER_DBM  = 20;
constexpr int      LORA_SF            = 7;
constexpr long     LORA_BANDWIDTH     = 125E3;
