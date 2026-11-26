#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "driver/gpio.h"
#include "driver/rtc_io.h"

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* OTA_PASSWORD = "YOUR_OTA_PASSWORD";

const char* MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char* TOPIC_DATA = "skillnexis/week4/farm/data";
const char* TOPIC_CMD = "skillnexis/week4/farm/cmd";

const int SOIL_PIN = 34;
const int TEMP_PIN = 35;
const int LDR_PIN = 32;
const int BUTTON_PIN = 33;
const int RELAY_PIN = 26;

const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

const int SOIL_DRY_RAW = 3200;
const int SOIL_WET_RAW = 1400;
const int MOISTURE_LOW = 30;
const int MOISTURE_HIGH = 60;

const unsigned long MAX_PUMP_MS = 30000;
const unsigned long PUMP_COOLDOWN_MS = 60000;
const unsigned long AWAKE_MS = 90000;
const unsigned long PUBLISH_MS = 5000;
const uint64_t SLEEP_US = 10ULL * 60ULL * 1000000ULL;

enum PumpMode { MODE_AUTO, MODE_ON, MODE_OFF };

struct SensorData {
  int moisture;
  float tempC;
  int light;
};

Adafruit_SSD1306 display(128, 64, &Wire, -1);
WiFiClient wifiClient;
PubSubClient client(wifiClient);

SensorData shared = {0, 0, 0};
SemaphoreHandle_t dataMutex;

volatile PumpMode pumpMode = MODE_AUTO;
volatile bool pumpOn = false;
volatile bool mqttOk = false;
volatile bool sleeping = false;
bool otaStarted = false;

int readAverage(int pin) {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return sum / 10;
}

SensorData readSensors() {
  SensorData d;
  int soilRaw = readAverage(SOIL_PIN);
  d.moisture = constrain(map(soilRaw, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100), 0, 100);
  d.tempC = readAverage(TEMP_PIN) * 3.3 / 4095.0 * 100.0;
  d.light = map(readAverage(LDR_PIN), 0, 4095, 0, 100);
  return d;
}

SensorData getData() {
  SensorData d;
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  d = shared;
  xSemaphoreGive(dataMutex);
  return d;
}

const char* modeName() {
  switch (pumpMode) {
    case MODE_ON: return "MANUAL ON";
    case MODE_OFF: return "MANUAL OFF";
    default: return "AUTO";
  }
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();
  msg.toUpperCase();

  if (msg == "PUMP_ON") pumpMode = MODE_ON;
  else if (msg == "PUMP_OFF") pumpMode = MODE_OFF;
  else if (msg == "AUTO") pumpMode = MODE_AUTO;
}

void publishData() {
  SensorData d = getData();
  char payload[128];
  snprintf(payload, sizeof(payload),
           "{\"moisture\":%d,\"temp\":%.1f,\"light\":%d,\"pump\":%d,\"mode\":\"%s\"}",
           d.moisture, d.tempC, d.light, pumpOn ? 1 : 0, modeName());
  client.publish(TOPIC_DATA, payload);
  Serial.println(payload);
}

void startOta() {
  ArduinoOTA.setHostname("smart-farm");
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    pumpMode = MODE_OFF;
    digitalWrite(RELAY_PIN, RELAY_OFF);
    pumpOn = false;
  });
  ArduinoOTA.begin();
  otaStarted = true;
}

void sensorTask(void* param) {
  for (;;) {
    SensorData d = readSensors();
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    shared = d;
    xSemaphoreGive(dataMutex);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void irrigationTask(void* param) {
  unsigned long pumpStart = 0;
  unsigned long lastStop = 0;
  bool hasStopped = false;

  for (;;) {
    SensorData d = getData();
    bool want = pumpOn;

    if (pumpMode == MODE_ON) {
      want = true;
    } else if (pumpMode == MODE_OFF) {
      want = false;
    } else {
      bool cooledDown = !hasStopped || (millis() - lastStop > PUMP_COOLDOWN_MS);
      if (!pumpOn && d.moisture < MOISTURE_LOW && cooledDown) want = true;
      else if (pumpOn && d.moisture >= MOISTURE_HIGH) want = false;
    }

    if (pumpOn && millis() - pumpStart > MAX_PUMP_MS) {
      want = false;
      pumpMode = MODE_AUTO;
    }

    if (want != pumpOn) {
      pumpOn = want;
      digitalWrite(RELAY_PIN, want ? RELAY_ON : RELAY_OFF);
      if (want) {
        pumpStart = millis();
      } else {
        lastStop = millis();
        hasStopped = true;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void displayTask(void* param) {
  for (;;) {
    if (sleeping) {
      display.clearDisplay();
      display.display();
      display.ssd1306_command(SSD1306_DISPLAYOFF);
      vTaskSuspend(NULL);
    }

    SensorData d = getData();
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("SMART AGRICULTURE");
    display.println("-----------------");
    display.print("Soil:  ");
    display.print(d.moisture);
    display.println(" %");
    display.print("Temp:  ");
    display.print(d.tempC, 1);
    display.println(" C");
    display.print("Light: ");
    display.print(d.light);
    display.println(" %");
    display.print("Pump:  ");
    display.print(pumpOn ? "ON " : "OFF ");
    display.println(modeName());
    display.print("WiFi:");
    display.print(WiFi.status() == WL_CONNECTED ? "OK " : "-- ");
    display.print("MQTT:");
    display.println(mqttOk ? "OK" : "--");
    display.display();

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void networkTask(void* param) {
  unsigned long lastPublish = 0;
  unsigned long lastTry = 0;

  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!otaStarted) startOta();

      if (!client.connected()) {
        mqttOk = false;
        if (millis() - lastTry > 5000) {
          lastTry = millis();
          String clientId = "farm-" + String(random(0xffff), HEX);
          if (client.connect(clientId.c_str())) {
            client.subscribe(TOPIC_CMD);
          }
        }
      }

      if (client.connected()) {
        mqttOk = true;
        client.loop();
        if (millis() - lastPublish >= PUBLISH_MS) {
          lastPublish = millis();
          publishData();
        }
      }

      ArduinoOTA.handle();
    } else {
      mqttOk = false;
      if (millis() - lastTry > 10000) {
        lastTry = millis();
        WiFi.reconnect();
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void goToSleep() {
  sleeping = true;
  vTaskDelay(pdMS_TO_TICKS(600));

  digitalWrite(RELAY_PIN, RELAY_OFF);
  gpio_hold_en((gpio_num_t)RELAY_PIN);
  gpio_deep_sleep_hold_en();

  esp_sleep_enable_timer_wakeup(SLEEP_US);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)BUTTON_PIN, 0);
  rtc_gpio_pullup_en((gpio_num_t)BUTTON_PIN);
  rtc_gpio_pulldown_dis((gpio_num_t)BUTTON_PIN);

  Serial.println("Entering deep sleep");
  Serial.flush();
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);

  gpio_hold_dis((gpio_num_t)RELAY_PIN);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  Wire.begin();
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Starting...");
    display.display();
  } else {
    Serial.println("OLED not found");
  }

  dataMutex = xSemaphoreCreateMutex();
  shared = readSensors();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
  }

  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(onMessage);

  xTaskCreatePinnedToCore(sensorTask, "sensor", 4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(irrigationTask, "irrigation", 4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(displayTask, "display", 4096, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(networkTask, "network", 8192, NULL, 1, NULL, 0);
}

void loop() {
  if (!pumpOn && millis() > AWAKE_MS) {
    goToSleep();
  }
  vTaskDelay(pdMS_TO_TICKS(1000));
}
