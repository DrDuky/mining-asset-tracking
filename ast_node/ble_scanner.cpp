#include "ble_scanner.h"

void BleScanner::begin() {
  _mutex = xSemaphoreCreateMutex();
  NimBLEDevice::init("");
  NimBLEScan *scan = NimBLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(this, true);   // true: call back for every advertisement (fresh RSSI)
  scan->setActiveScan(false);                       // passive scan saves power
  scan->setInterval(160);
  scan->setWindow(80);
  scan->setMaxResults(0);                           // do not store results, we keep our own table
  scan->start(0, nullptr, false);                   // scan forever in the background
}

void BleScanner::onResult(NimBLEAdvertisedDevice *device) {
  if (!_mutex) return;
  String id;
  if (device->haveName()) id = String(device->getName().c_str());
  else                    id = String(device->getAddress().toString().c_str());

  const String prefix(BEACON_NAME_PREFIX);
  if (prefix.length() > 0 && !id.startsWith(prefix)) return;   // not one of our beacons

  int rssi = device->getRSSI();
  uint32_t now = millis();

  xSemaphoreTake(_mutex, portMAX_DELAY);
  int slot = -1, oldest = 0;
  for (int i = 0; i < BLE_MAX_BEACONS; i++) {
    if (_table[i].used && _table[i].id == id) { slot = i; break; }
    if (!_table[i].used) { if (slot < 0) slot = i; }
    else if (_table[i].lastSeenMs < _table[oldest].lastSeenMs) oldest = i;
  }
  if (slot < 0) slot = oldest;                      // table full: replace the beacon seen longest ago
  _table[slot].id = id;
  _table[slot].rssi = rssi;
  _table[slot].lastSeenMs = now;
  _table[slot].used = true;
  xSemaphoreGive(_mutex);
}

bool BleScanner::strongest(String &id, int &rssi) {
  bool found = false;
  uint32_t now = millis();
  xSemaphoreTake(_mutex, portMAX_DELAY);
  for (int i = 0; i < BLE_MAX_BEACONS; i++) {
    if (!_table[i].used || (now - _table[i].lastSeenMs) > BLE_REPORT_AGE_MS) continue;
    if (!found || _table[i].rssi > rssi) { id = _table[i].id; rssi = _table[i].rssi; found = true; }
  }
  xSemaphoreGive(_mutex);
  return found;
}

uint8_t BleScanner::count() {
  uint8_t n = 0;
  uint32_t now = millis();
  xSemaphoreTake(_mutex, portMAX_DELAY);
  for (int i = 0; i < BLE_MAX_BEACONS; i++)
    if (_table[i].used && (now - _table[i].lastSeenMs) <= BLE_REPORT_AGE_MS) n++;
  xSemaphoreGive(_mutex);
  return n;
}

void BleScanner::printTable(Stream &out) {
  uint32_t now = millis();
  BeaconSighting copy[BLE_MAX_BEACONS];
  xSemaphoreTake(_mutex, portMAX_DELAY);
  for (int i = 0; i < BLE_MAX_BEACONS; i++) copy[i] = _table[i];
  xSemaphoreGive(_mutex);
  bool any = false;
  for (int i = 0; i < BLE_MAX_BEACONS; i++) {
    if (!copy[i].used) continue;
    any = true;
    out.printf("  %-20s RSSI %4d dBm  seen %lu ms ago\n", copy[i].id.c_str(), copy[i].rssi,
               (unsigned long)(now - copy[i].lastSeenMs));
  }
  if (!any) out.println("  (no beacons heard)");
}
