# Underground Mining Asset & Material Tracking (AST) Node

ESP32 firmware for the Asset & Material Tracking subsystem of an underground mining complex: a team design project
for Dawson College, Electrical Engineering Technology. The node keeps track of tagged tools, workers and equipment,
weighs an equipment carousel, watches the explosives magazine latch, and reports everything over LoRa so that nothing
goes missing or is left behind underground.

> **Status:** design report finished, firmware written. The code has **not been tested on hardware yet**. Pin numbers,
> carousel size, PID gains and sensor calibration values in `config.h` are starting points that must be measured on
> the built node.

![Block diagram](docs/block_diagram.png)

## What one node does

| Function | Hardware | Code |
|---|---|---|
| Identify tagged tools and workers (tag-in / tag-out) | PN532 RFID reader, 13.56 MHz, SPI | `rfid_reader.cpp` |
| Detect beacons on cap lamps, self-rescuers, tools and ramp vehicles | ESP32 BLE scan | `ble_scanner.cpp` |
| Weigh the equipment carousel (0 to 50 kg) | strain gauge, AD623 amplifier (gain about 910), 50 Hz low-pass filter, 12-bit ADC | `strain_gauge.cpp` |
| Check whether the explosives magazine latch is closed | IR sensor | `latch_sensor.cpp` |
| Move the carousel to the next tool position | DC motor with Hall encoder, DRV8871 driver, PI position loop | `carousel.cpp` |
| Keep 7 days of records without a network | microSD card | `sd_logger.cpp` |
| Send records to the sub-server | RFM95W LoRa module, 915 MHz | `lora_link.cpp` |
| Hard-wired emergency stop | push-button cutting the motor power, not read by the ESP32 | (hardware only) |

The node sends one CSV record every 5 seconds, or immediately on an event (tag scan, latch change, status change):

```
timestamp,node_id,weight_kg,tag_id,beacon_id,latch_state,carousel_pos,status,crc16
2026-12-31 14:05:10,AST-01,12.40,3A9F01C7,AST-0004,CLOSED,600,OK,B2E1
```

The sub-server answers `ACK,AST-01` (optionally `ACK,AST-01,<unix time>` to set the node's clock).

### Status values and fail-safes

| Status | Cause | What the node does |
|---|---|---|
| `OK` | normal | records every 5 s |
| `LINK_LOST` | no acknowledgement for 2 minutes | keeps working and logs to the SD card |
| `SENSOR_FAIL` | strain gauge stuck at 0 or full scale, or not changing | reports the last good weight |
| `OVERRIDE` | carousel stuck, too slow (more than 5 s), or motor power cut by the emergency button | motor stops, alert is sent |
| `LATCH_OPEN` | latch open for more than 5 minutes | alert is sent |
| `LOW_BATT` | LiPo below 3.4 V | stops the motor, no more carousel moves |

A 5-second watchdog reboots the ESP32 if the main loop freezes. The emergency button works even then, because it is
wired to the motor power and not to the microcontroller.

## Physical layout

![Physical diagram](docs/physical_diagram.png)

## Pins (ESP32-32E)

All pins are set in `ast_node/config.h`. LoRa, microSD and PN532 share the SPI bus (SCK 18, MISO 19, MOSI 23).

| Signal | GPIO | Signal | GPIO |
|---|---|---|---|
| LoRa CS / RST / DIO0 | 5 / 17 / 16 | Strain gauge ADC | 34 |
| microSD CS | 13 | Battery voltage ADC (1:2 divider) | 35 |
| PN532 SS | 27 | Latch IR sensor | 32 |
| Motor DRV8871 IN1 / IN2 | 25 / 26 | Select push-button | 33 |
| Encoder A / B | 36 / 39 | | |

## Build

1. Arduino IDE with the **ESP32 board package** (2.x or 3.x). Select *ESP32 Dev Module*.
2. Install from the Library Manager: **Adafruit PN532** (and its dependency Adafruit BusIO), **LoRa** by Sandeep Mistry,
   and **NimBLE-Arduino 1.4.x**. `SD`, `SPI` and `Preferences` come with the board package.
3. Open `ast_node/ast_node.ino`, select the board and port, and upload.
4. Set the PN532 to **SPI mode** with its DIP switches. Program each BLE beacon with a name starting with `AST-`
   (see `BEACON_NAME_PREFIX`), or set the prefix to `""` to track every BLE device while testing.

## Bench testing, one sensor at a time

Open the serial monitor at 115200 baud and type:

| Command | Action |
|---|---|
| `s` | status of every part (PN532, microSD, LoRa found or missing) |
| `w` | raw ADC counts and weight in kg |
| `t` | tare the empty carousel |
| `c 5` | calibrate the scale with a 5 kg weight on it (after `t`) |
| `l` | latch open or closed |
| `b` | table of BLE beacons heard, with signal strength |
| `m` | move the carousel to the next position |
| `x` | clear a carousel fault |
| `v` | battery voltage |
| `r` | send a record now |

Scanning an RFID tag prints a record with its `tag_id` automatically.

### Calibration checklist

1. Strain gauge: empty carousel, `t`; then a known weight, `c <kg>`. Check 0 kg and about 50 kg.
2. Latch: set `LATCH_OPEN_LEVEL` so `l` matches the real door.
3. Carousel: set `PULSES_PER_SLOT` and `CAROUSEL_SLOTS`, then tune `PID_KP` and `PID_KI` until it stops within 5 s,
   also with a load.
4. Battery: compare `v` with a multimeter and adjust `BATT_DIVIDER`.

## Repository layout

```
ast_node/   Arduino sketch: ast_node.ino plus one module per sensor or function, and config.h
docs/       block diagram and physical diagram from the design report
```
