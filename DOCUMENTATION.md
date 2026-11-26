# IoT Smart Agriculture System - Project Documentation

## 1. Overview
An ESP32-based system that monitors soil moisture, air temperature and light, waters the plant automatically through a relay-controlled pump, shows live status on an OLED, reports to an MQTT broker, accepts remote commands, supports OTA firmware updates and sleeps between cycles to save battery.

## 2. Features
- Soil moisture, temperature and light monitoring
- Automatic irrigation with start and stop thresholds, a cooldown, and a maximum pump run time
- Manual override from MQTT (`PUMP_ON`, `PUMP_OFF`, `AUTO`)
- OLED status display
- WiFi and MQTT cloud reporting every 5 seconds while awake
- FreeRTOS multitasking (four tasks)
- Deep sleep for 10 minutes, with button wake-up
- OTA updates with a password

## 3. Circuit diagram
![Circuit diagram](circuit_diagram.svg)

## 4. Pin map
| Function | ESP32 pin | Notes |
|---|---|---|
| Soil moisture (analog) | GPIO34 | ADC1, input only |
| LM35 temperature | GPIO35 | ADC1, input only, sensor powered from 5V |
| LDR divider | GPIO32 | ADC1 |
| Wake button | GPIO33 | to GND, internal pull-up, RTC pin |
| Relay IN | GPIO26 | active LOW module |
| OLED SDA / SCL | GPIO21 / GPIO22 | I2C address 0x3C |

## 5. Components
| Part | Qty |
|---|---|
| ESP32 DevKit (30 or 38 pin) | 1 |
| Capacitive soil moisture sensor v1.2 | 1 |
| LM35 temperature sensor | 1 |
| LDR and 10k resistor | 1 each |
| 0.96" SSD1306 I2C OLED | 1 |
| 5V relay module (active LOW) | 1 |
| 12V mini water pump and tubing | 1 |
| 1N4007 diode (across pump) | 1 |
| 12V supply for pump, 5V supply or battery pack with regulator for the ESP32 | 1 each |
| Push button | 1 |
| Screw terminals, headers, wires, PCB, enclosure | as needed |

## 6. Software flowchart
![Flowchart](flowchart.svg)

## 7. Software architecture
| FreeRTOS task | Core | Period | Job |
|---|---|---|---|
| sensorTask | 1 | 1 s | Read and average the three sensors, store in shared data (mutex protected) |
| irrigationTask | 1 | 1 s | Decide pump state and drive the relay |
| displayTask | 1 | 0.5 s | Update the OLED |
| networkTask | 0 | 50 ms | MQTT connect, publish, receive commands, OTA handling |

`loop()` acts as the power manager: after the awake window (90 s) and with the pump off, it puts the ESP32 into deep sleep.

Irrigation rules (auto mode):
- Pump starts when moisture is below 30 % and the 60 s cooldown has passed
- Pump stops when moisture reaches 60 %
- Pump never runs longer than 30 s in a row, in any mode

## 8. MQTT
| Topic | Direction | Payload |
|---|---|---|
| `skillnexis/week4/farm/data` | ESP32 to broker | `{"moisture":45,"temp":28.4,"light":72,"pump":0,"mode":"AUTO"}` |
| `skillnexis/week4/farm/cmd` | broker to ESP32 | `PUMP_ON`, `PUMP_OFF` or `AUTO` |

The default broker is the public HiveMQ broker, which anyone can read. Change the topic prefix to something unique.

## 9. Calibration
1. Open the Serial Monitor and note the raw soil reading with the sensor in dry air. Put that number in `SOIL_DRY_RAW`.
2. Do the same with the sensor in a glass of water for `SOIL_WET_RAW`.
3. Adjust `MOISTURE_LOW` and `MOISTURE_HIGH` for your plant.

## 10. Power management
- Deep sleep current of the bare ESP32 is in the microamp range, but a DevKit board's USB chip and regulator draw much more. For real battery use, power a bare module or a low-quiescent-current board.
- The relay pin is held OFF during sleep with `gpio_hold_en` so the pump cannot switch on by accident.
- The OLED is switched off before sleep.
- OTA and MQTT are only available during the awake window. Press the wake button to reopen it.

## 11. OTA update procedure
1. Flash the firmware once over USB with your WiFi and OTA password set.
2. Wake the board (press the button) and wait for WiFi to connect.
3. In Arduino IDE choose Tools, Port, and select the network port `smart-farm`.
4. Upload as usual and enter the OTA password. The pump is switched off when an update starts.

## 12. PCB design plan
The schematic and board layout are to be drawn in KiCad using this plan; add exported images to this folder.
- 2-layer FR4, about 100 x 70 mm, mounting holes 3.2 mm at the corners
- ESP32 DevKit on female headers so it can be replaced
- Screw terminals: soil sensor (3), LM35 (3), LDR (2), pump out (2), 12V in (2), 5V in (2), button (2)
- OLED on a 4-pin header
- 10k LDR divider resistor and 100 nF capacitors close to the analog inputs, 10 uF bulk capacitor near the 5V input
- 1N4007 diode across the pump terminals (cathode to positive)
- 2 A fuse on the 12V pump input
- Keep the pump and relay traces at least 1 mm wide and away from the analog traces; use a solid ground pour on the bottom layer
- Keep analog sensor traces short and away from the WiFi antenna end of the ESP32

## 13. 3D-printed enclosure plan
- Material: PETG or ASA (outdoor use); 0.2 mm layers, 4 walls, 30 % infill
- Internal size about 120 x 90 x 60 mm, with a lid sealed by a silicone gasket
- Four M3 brass-insert standoffs for the PCB
- OLED window of 28 x 16 mm cut in the lid, covered with a clear acrylic or PETG sheet
- Four PG7 cable glands: soil sensor, pump, power, spare
- LDR behind a small clear window on the top face; LM35 on a short lead outside the box in a shaded spot
- Waterproof push button on the side for wake-up
- Vent slot covered with a hydrophobic membrane to avoid condensation
- Mount the box on a stake, keeping the soil probe and tubing outside

## 14. Test checklist
- [ ] Sensor values change when the probe is dried and wetted
- [ ] OLED shows all values and the pump state
- [ ] Pump turns on below the low threshold and off at the high threshold
- [ ] Pump stops after 30 s even if the soil stays dry
- [ ] MQTT data arrives at the broker and commands change the mode
- [ ] Board sleeps after the awake window and wakes on the button and the timer
- [ ] Relay stays OFF during sleep
- [ ] OTA upload works over WiFi

## 15. Possible improvements
- Web dashboard (reuse the Week 3 dashboard)
- Water tank level sensor and dry-run protection
- Solar panel and battery charger
- Secure MQTT (TLS) with a private broker
