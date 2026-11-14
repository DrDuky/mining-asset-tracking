// record.h - builds the CSV record sent by LoRa and stored on the SD card.
// Fields (same as the ast_log database table): timestamp,node_id,weight_kg,tag_id,beacon_id,latch_state,carousel_pos,status,crc16
#pragma once
#include <Arduino.h>

uint16_t crc16Ccitt(const uint8_t *data, size_t len);   // CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF)
String   formatTimestamp(bool timeValid);                // "YYYY-MM-DD HH:MM:SS" (UTC) or "UNSET"
String   buildRecord(bool timeValid, float weightKg, const String &tagId, const String &beaconId,
                     bool latchOpen, long carouselPos, const char *status);
extern const char *RECORD_HEADER;
