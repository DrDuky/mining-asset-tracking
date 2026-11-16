// sd_logger.h - keeps the last 7 days of records on the microSD card (one CSV file per day).
#pragma once
#include <Arduino.h>

class SdLogger {
 public:
  bool begin();
  bool append(const String &line, bool timeValid);   // false if the card is missing or the write failed
  void flush();                                       // close the file so nothing is lost on power loss
  bool ok() const { return _ok; }
 private:
  void prune();                                       // delete the oldest files beyond 7 days
  bool   _ok = false;
  String _lastDay;
};
