// lora_link.h - RFM95W (SX1276) radio link to the AST sub-server, through the access points.
// The node sends one CSV record. The sub-server answers "ACK,<node_id>[,<unix_time>]".
// The optional unix time sets the node's clock (the ESP32 has no battery-backed clock).
#pragma once
#include <Arduino.h>

class LoraLink {
 public:
  bool begin();
  void send(const String &line);
  void poll();                       // call every loop: reads acknowledgements
  bool linkLost() const;             // no acknowledgement for more than 2 minutes
  bool timeValid() const { return _timeSet; }
  bool ok() const { return _ok; }
 private:
  bool     _ok = false;
  bool     _timeSet = false;
  uint32_t _lastAck = 0;
};
