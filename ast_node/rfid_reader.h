// rfid_reader.h - PN532 (13.56 MHz, SPI) reader for the passive tags on tools and workers.
#pragma once
#include <Arduino.h>

class RfidReader {
 public:
  bool begin();                       // false if the PN532 is not found
  bool poll(String &tagId);           // true when a NEW tag was read; tagId = 8 hex characters
  bool present() const { return _ok; }
 private:
  bool     _ok = false;
  uint32_t _lastPoll = 0;
  uint32_t _lastRead = 0;
  String   _lastId;
};
