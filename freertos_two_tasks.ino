#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int SENSOR_PIN = 34;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
QueueHandle_t tempQueue;

void sensorTask(void* param) {
  for (;;) {
    int raw = analogRead(SENSOR_PIN);
    float tempC = raw * 3.3 / 4095.0 * 100.0;
    xQueueOverwrite(tempQueue, &tempC);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void displayTask(void* param) {
  float tempC = 0;
  for (;;) {
    if (xQueueReceive(tempQueue, &tempC, pdMS_TO_TICKS(2000)) == pdTRUE) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("FreeRTOS demo");
      display.setCursor(0, 24);
      display.setTextSize(2);
      display.print(tempC, 1);
      display.println(" C");
      display.setTextSize(1);
      display.display();

      Serial.print("Temperature: ");
      Serial.println(tempC, 1);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (true) delay(1000);
  }
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  tempQueue = xQueueCreate(1, sizeof(float));

  xTaskCreatePinnedToCore(sensorTask, "sensor", 2048, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(displayTask, "display", 4096, NULL, 1, NULL, 1);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
