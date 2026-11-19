// ble_scanner.h - listens for the BLE beacons on tracked items (tools, cap lamps, self-rescuers, ramp vehicles).
// Uses the NimBLE-Arduino library, version 1.4.x.
#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "config.h"

struct BeaconSighting {
  String   id;          // advertised name (or address when the beacon sends no name)
  int      rssi = 0;    // signal strength in dBm
  uint32_t lastSeenMs = 0;
  bool     used = false;
};

class BleScanner : public NimBLEAdvertisedDeviceCallbacks {
 public:
  void begin();
  // Strongest beacon heard in the last BLE_REPORT_AGE_MS. Returns false if none.
  bool strongest(String &id, int &rssi);
  uint8_t count();                       // beacons heard recently
  void printTable(Stream &out);          // for bench tests
  void onResult(NimBLEAdvertisedDevice *device) override;

 private:
  BeaconSighting _table[BLE_MAX_BEACONS];
  SemaphoreHandle_t _mutex = nullptr;   // the callback runs in the BLE task, the main loop reads the table
};
