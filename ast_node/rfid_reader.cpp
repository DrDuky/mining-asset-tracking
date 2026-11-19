#include "rfid_reader.h"
#include "config.h"
#include <SPI.h>
#include <Adafruit_PN532.h>

static Adafruit_PN532 nfc(PIN_PN532_SS, &SPI);   // hardware SPI, shared with the SD card and the LoRa radio

bool RfidReader::begin() {
  nfc.begin();
  uint32_t version = nfc.getFirmwareVersion();
  if (!version) return false;                     // check the DIP switches (SPI mode) and the wiring
  nfc.SAMConfig();                                // normal mode: read passive targets
  _ok = true;
  return true;
}

bool RfidReader::poll(String &tagId) {
  if (!_ok) return false;
  uint32_t now = millis();
  if (now - _lastPoll < RFID_POLL_MS) return false;
  _lastPoll = now;

  uint8_t uid[7];
  uint8_t len = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &len, 30)) return false;   // 30 ms timeout, no tag

  // 8 hex characters = 4 bytes. A 7-byte UID is shortened to its last 4 bytes.
  uint8_t start = (len > 4) ? (len - 4) : 0;
  char hex[9];
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t b = (start + i < len) ? uid[start + i] : 0;
    snprintf(hex + i * 2, 3, "%02X", b);
  }
  String id(hex);

  if (id == _lastId && (now - _lastRead) < RFID_REPEAT_MS) { _lastRead = now; return false; }   // same tag still on the reader
  _lastId = id;
  _lastRead = now;
  tagId = id;
  return true;
}
