# IoT & C Embedded Programming Internship - Week 4

RTOS, low power, OTA and the major project.

## Contents
| Folder | Task |
|---|---|
| `01_freertos_two_tasks` | Two FreeRTOS tasks: sensor reading and OLED update |
| `02_deep_sleep_button_wakeup` | ESP32 deep sleep with wake-up on button press |
| `03_ota_update` | OTA firmware update over WiFi |
| `major_project_smart_agriculture` | Complete smart agriculture system (firmware and documentation) |

The documentation with circuit diagram, flowchart, PCB plan and enclosure plan is in `major_project_smart_agriculture/docs/DOCUMENTATION.md`.

## Libraries
`Adafruit SSD1306`, `Adafruit GFX Library`, `PubSubClient`. FreeRTOS, ArduinoOTA and WiFi come with the ESP32 board package.

## Wiring summary
- OLED: SDA GPIO21, SCL GPIO22
- Task 1: LM35 on GPIO34
- Task 2: button between GPIO33 and GND, LED on GPIO2
- Major project: soil GPIO34, LM35 GPIO35, LDR GPIO32, button GPIO33, relay GPIO26

Replace the WiFi and OTA placeholders before testing, and put the placeholders back before pushing to GitHub.

## Author
Paluru Santhosh - Skill Nexis Internship
