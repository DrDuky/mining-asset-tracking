// ast_node.ino - Asset & Material Tracking (AST) node for the underground mining complex.
//
// One node reads: an RFID reader (tools and workers), a BLE scan (beacons on tracked items), a strain gauge
// (weight of the equipment carousel), and an IR sensor (explosive magazine latch). It drives the carousel motor
// with a position control loop, logs every record to a microSD card (7 days) and sends it by LoRa.
//
// Serial monitor (115200 baud) bench-test commands: type h for the list.

#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "record.h"
#include "strain_gauge.h"
#include "latch_sensor.h"
#include "rfid_reader.h"
#include "ble_scanner.h"
#include "carousel.h"
#include "sd_logger.h"
#include "lora_link.h"

StrainGauge strain;
LatchSensor latch;
RfidReader  rfid;
BleScanner  ble;
Carousel    carousel;
SdLogger    sdLog;
LoraLink    lora;

static uint32_t lastRecordMs = 0;
static const char *lastStatus = "OK";
static bool lowBattery = false;

// ---------------------------------------------------------------- Battery
static float batteryVolts() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 8; i++) sum += analogRead(PIN_BATT_ADC);
  return (sum / 8.0f) / 4095.0f * 3.3f * BATT_DIVIDER;      // rough value: calibrate against a multimeter
}

// ---------------------------------------------------------------- Status (what the node reports)
static const char *currentStatus() {
  if (strain.failed())      return "SENSOR_FAIL";            // reading stuck or not changing, last good weight kept
  if (carousel.fault())     return "OVERRIDE";               // carousel stuck / too slow / motor power cut by the e-stop
  if (lowBattery)           return "LOW_BATT";
  if (latch.openTooLong())  return "LATCH_OPEN";             // open for more than 5 minutes
  if (lora.ok() && lora.linkLost()) return "LINK_LOST";      // keeps working alone and logs to the SD card
  return "OK";
}

// ---------------------------------------------------------------- Send one record (SD card first, then LoRa)
static void sendRecord(const String &tagId) {
  String beaconId = "";
  int rssi = 0;
  ble.strongest(beaconId, rssi);

  String line = buildRecord(lora.timeValid(), strain.weightKg(), tagId, beaconId, latch.isOpen(),
                            carousel.position(), currentStatus());
  if (!sdLog.append(line, lora.timeValid())) sdLog.begin();   // card problem: try to re-mount for the next record
  lora.send(line);
  Serial.println(line);
  lastRecordMs = millis();
}

// ---------------------------------------------------------------- Bench-test commands over the serial monitor
static void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  switch (cmd[0]) {
    case 'h':
      Serial.println(F("h help | w weight | t tare | c <kg> calibrate with a known weight | l latch | b BLE table"));
      Serial.println(F("m move carousel to the next position | x clear carousel fault | v battery | s status | r send record now"));
      break;
    case 'w': Serial.printf("raw %u counts, %.2f kg%s\n", strain.rawCounts(), strain.weightKg(), strain.failed() ? " (SENSOR FAIL)" : ""); break;
    case 't': strain.tare(); Serial.println(F("tared (empty carousel = 0 kg)")); break;
    case 'c': Serial.println(strain.calibrate(cmd.substring(1).toFloat()) ? F("calibrated") : F("calibration failed: tare first, then add the weight")); break;
    case 'l': Serial.println(latch.isOpen() ? F("latch OPEN") : F("latch CLOSED")); break;
    case 'b': ble.printTable(Serial); break;
    case 'm': carousel.requestNext(); Serial.println(F("moving to the next position")); break;
    case 'x': carousel.clearFault(); Serial.println(F("carousel fault cleared")); break;
    case 'v': Serial.printf("battery %.2f V\n", batteryVolts()); break;
    case 's':
      Serial.printf("status %s | weight %.2f kg | latch %s | carousel slot %u pos %ld | beacons %u | rfid %s | sd %s | lora %s\n",
                    currentStatus(), strain.weightKg(), latch.isOpen() ? "OPEN" : "CLOSED", carousel.slot(),
                    carousel.position(), ble.count(), rfid.present() ? "ok" : "MISSING", sdLog.ok() ? "ok" : "MISSING",
                    lora.ok() ? "ok" : "MISSING");
      break;
    case 'r': sendRecord(""); break;
    default: Serial.println(F("unknown command, type h"));
  }
}

// ---------------------------------------------------------------- Setup
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("AST node starting..."));

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BATT_ADC, ADC_11db);
  pinMode(PIN_SELECT_BTN, INPUT_PULLUP);

  strain.begin();
  latch.begin();
  carousel.begin();
  ble.begin();
  Serial.printf("microSD : %s\n", sdLog.begin() ? "ok" : "NOT FOUND");
  Serial.printf("PN532   : %s\n", rfid.begin() ? "ok" : "NOT FOUND (check SPI mode switches)");
  Serial.printf("LoRa    : %s\n", lora.begin() ? "ok" : "NOT FOUND");

  // Watchdog: if the loop freezes for 5 s the ESP32 reboots. The emergency button still stops the motor.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t wdt = { .timeout_ms = WDT_TIMEOUT_S * 1000, .idle_core_mask = 0, .trigger_panic = true };
  esp_task_wdt_reconfigure(&wdt);
#else
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
#endif
  esp_task_wdt_add(NULL);

  Serial.println(F("ready, type h for the bench-test commands"));
}

// ---------------------------------------------------------------- Main loop
void loop() {
  esp_task_wdt_reset();

  strain.update();
  latch.update();
  carousel.update();
  lora.poll();
  handleSerial();

  // Select button (active low, simple debounce): move the carousel to the next tool position.
  static bool btnWas = false;
  static uint32_t btnAt = 0;
  bool btn = (digitalRead(PIN_SELECT_BTN) == LOW);
  if (btn && !btnWas && (millis() - btnAt) > 200) { carousel.requestNext(); btnAt = millis(); }
  btnWas = btn;

  // Low battery: flush the SD card and stop the motor (checked once a second, with hysteresis).
  static uint32_t battAt = 0;
  if (millis() - battAt > 1000) {
    battAt = millis();
    float v = batteryVolts();
    if (!lowBattery && v < BATT_LOW_VOLTS) { lowBattery = true;  sdLog.flush(); carousel.setDisabled(true); }
    if (lowBattery && v > BATT_LOW_VOLTS + 0.15f) { lowBattery = false; carousel.setDisabled(false); }
  }

  // Events send a record immediately: tag scan, latch change, status change.
  String tagId;
  if (rfid.poll(tagId)) { sendRecord(tagId); return; }
  if (latch.takeChanged()) { sendRecord(""); return; }
  const char *st = currentStatus();
  if (strcmp(st, lastStatus) != 0) { lastStatus = st; sendRecord(""); return; }

  // Otherwise one record every 5 s.
  if (millis() - lastRecordMs >= RECORD_INTERVAL_MS) sendRecord("");
}
