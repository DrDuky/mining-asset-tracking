#include "lora_link.h"
#include "config.h"
#include <SPI.h>
#include <LoRa.h>          // library "LoRa" by Sandeep Mistry
#include <sys/time.h>

bool LoraLink::begin() {
  LoRa.setPins(PIN_LORA_CS, PIN_LORA_RST, PIN_LORA_DIO0);
  _ok = LoRa.begin(LORA_FREQUENCY);
  if (!_ok) return false;
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BANDWIDTH);
  LoRa.setTxPower(LORA_TX_POWER_DBM);
  LoRa.enableCrc();
  _lastAck = millis();               // start the 2-minute link timer from boot
  return true;
}

void LoraLink::send(const String &line) {
  if (!_ok) return;
  LoRa.beginPacket();
  LoRa.print(line);
  LoRa.endPacket();                  // blocks until the packet is sent (a few tens of ms at SF7)
  LoRa.receive();                    // go back to listening for the acknowledgement
}

void LoraLink::poll() {
  if (!_ok) return;
  int size = LoRa.parsePacket();
  if (size <= 0) return;
  String msg;
  while (LoRa.available()) msg += (char)LoRa.read();
  msg.trim();

  String prefix = String("ACK,") + NODE_ID;
  if (!msg.startsWith(prefix)) return;           // not for this node
  _lastAck = millis();

  int comma = msg.indexOf(',', prefix.length());
  if (comma > 0) {                               // "ACK,AST-01,1767225600" carries the current time
    long epoch = msg.substring(comma + 1).toInt();
    if (epoch > 1700000000L) {
      struct timeval tv = { (time_t)epoch, 0 };
      settimeofday(&tv, nullptr);
      _timeSet = true;
    }
  }
}

bool LoraLink::linkLost() const {
  return (millis() - _lastAck) > LINK_LOST_MS;
}
