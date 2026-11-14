#include "record.h"
#include "config.h"
#include <time.h>

const char *RECORD_HEADER = "timestamp,node_id,weight_kg,tag_id,beacon_id,latch_state,carousel_pos,status,crc16";

uint16_t crc16Ccitt(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= (uint16_t)data[i] << 8;
    for (uint8_t b = 0; b < 8; b++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1);
  }
  return crc;
}

String formatTimestamp(bool timeValid) {
  if (!timeValid) return "UNSET";
  time_t now = time(nullptr);
  struct tm t;
  gmtime_r(&now, &t);
  char buf[24];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
  return String(buf);
}

String buildRecord(bool timeValid, float weightKg, const String &tagId, const String &beaconId,
                   bool latchOpen, long carouselPos, const char *status) {
  String line = formatTimestamp(timeValid);
  line += ',';  line += NODE_ID;
  line += ',';  line += String(weightKg, 2);
  line += ',';  line += tagId;
  line += ',';  line += beaconId;
  line += ',';  line += latchOpen ? "OPEN" : "CLOSED";
  line += ',';  line += String(carouselPos);
  line += ',';  line += status;
  uint16_t crc = crc16Ccitt((const uint8_t *)line.c_str(), line.length());
  char hex[6];
  snprintf(hex, sizeof(hex), ",%04X", crc);
  line += hex;
  return line;
}
