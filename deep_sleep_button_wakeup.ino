#include "driver/rtc_io.h"

const gpio_num_t WAKE_PIN = GPIO_NUM_33;
const int LED_PIN = 2;

RTC_DATA_ATTR int bootCount = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  bootCount++;
  Serial.print("Boot number: ");
  Serial.println(bootCount);

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  switch (cause) {
    case ESP_SLEEP_WAKEUP_EXT0:
      Serial.println("Woke up by button press");
      break;
    case ESP_SLEEP_WAKEUP_TIMER:
      Serial.println("Woke up by timer");
      break;
    default:
      Serial.println("Power-on or reset");
      break;
  }

  pinMode(LED_PIN, OUTPUT);
  for (int i = 0; i < 10; i++) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(500);
  }
  digitalWrite(LED_PIN, LOW);

  esp_sleep_enable_ext0_wakeup(WAKE_PIN, 0);
  rtc_gpio_pullup_en(WAKE_PIN);
  rtc_gpio_pulldown_dis(WAKE_PIN);

  Serial.println("Going to deep sleep. Press the button to wake up.");
  Serial.flush();
  esp_deep_sleep_start();
}

void loop() {
}
