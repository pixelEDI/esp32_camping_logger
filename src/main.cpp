
/*
        _          _ ______ _____ _____
       (_)        | |  ____|  __ \_   _|
  _ __  ___  _____| | |__  | |  | || |
 | '_ \| \ \/ / _ \ |  __| | |  | || |
 | |_) | |>  <  __/ | |____| |__| || |_
 | .__/|_/_/\_\___|_|______|_____/_____|
 | |
 |_|

https://links.pixeledi.eu
Camping Log mit Temp und Hum ESP32 | 08.2024

- Datei bootcount.txt mit Inhalt 1 manuell auf sd card zu Beginn also 1 mal
anlegen
- Andere Files werden via Code angelegt
- u8g2 fonts: https://github.com/olikraus/u8g2/wiki/fntlistall
*/

#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include "esp_sleep.h"
#include "sdcard.h"
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

enum Startup { BTN, TIMER, NORMAL };
Startup startup = NORMAL;

float Vbattf = 0;
bool showValues = false;
Adafruit_BME280 bme;
U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE);

void showValuesOnOled(float temp, float hum, float Vbattf) {
  u8g2.clearBuffer();

  u8g2.setFont(u8g2_font_scrum_tr);
  u8g2.setCursor(0, 8);
  char buf[16];
  snprintf(buf, sizeof(buf), "%.1fC", temp);
  u8g2.print(buf);

  u8g2.setFont(u8g2_font_scrum_tr);
  u8g2.setCursor(0, 22);
  snprintf(buf, sizeof(buf), "%.1f%%", hum);
  u8g2.print(buf);

  u8g2.setFont(u8g2_font_5x8_tf);
  u8g2.setCursor(0, 32);
  u8g2.printf("bcnt: %d", readBootCount());
  u8g2.sendBuffer();
  delay(1000);

  u8g2.sendBuffer();
  delay(3000);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.setCursor(0, 10);
  snprintf(buf, sizeof(buf), "Tmin %.1fC", minTemp);
  u8g2.print(buf);

  u8g2.setCursor(0, 22);
  snprintf(buf, sizeof(buf), "Tmax %.1fC", maxTemp);
  u8g2.print(buf);

  u8g2.setCursor(0, 34);
  snprintf(buf, sizeof(buf), "Batt %.2fV", Vbattf);
  u8g2.print(buf);

  u8g2.sendBuffer();
  delay(3000);
}

float measureBatteryStatus() {
  uint32_t Vbatt = 0;
  for (int i = 0; i < 16; i++) {
    Vbatt = Vbatt + analogReadMilliVolts(bat_pin); // ADC with correction
  }
  Vbattf = 2 * Vbatt / 16 / 1000.0; // attenuation ratio 1/2, mV --> V
  return Vbattf;
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(bat_pin, INPUT);
  pinMode(gate_pin, OUTPUT);
  pinMode(D1, INPUT_PULLUP);
  digitalWrite(gate_pin, HIGH);

  checkSDCard();

  esp_deep_sleep_enable_gpio_wakeup(BIT(D1), ESP_GPIO_WAKEUP_GPIO_LOW);

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  if (cause == ESP_SLEEP_WAKEUP_GPIO) {
    Serial.println("Aufgewacht durch Button");
    // showValues = true;
    startup = BTN;
  } else if (cause == ESP_SLEEP_WAKEUP_TIMER) {
    Serial.println("Aufgewacht durch Timer");
    // showValues = false;
    startup = TIMER;
  } else {
    Serial.println("Normaler Start");
    startup = NORMAL;
    incrementBootCount();
    // showValues = false;
  }

  if (!bme.begin(0x76)) {
    Serial.println("BME280 sensor not found!");
    while (1)
      delay(10);
  }

  u8g2.begin();
  u8g2.setContrast(255);
}

void loop() {
  float temp = bme.readTemperature();
  float hum = bme.readHumidity();
  float Vbat = measureBatteryStatus();
  char buffer[64];
  snprintf(buffer, sizeof(buffer), "%.2f,%.2f,%.2f\n", temp, hum, Vbat);

  appendFile(SD, filename, buffer);
  readFile(SD, filename);

  switch (startup) {
  case BTN:
    Serial.println("Startup: BTN");
    analyzeCSV();
    showValuesOnOled(temp, hum, Vbat);
    break;
  case TIMER:
    Serial.println("Startup: TIMER");
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_5x8_tf);
    u8g2.setCursor(0, 10);
    u8g2.printf("Temp: %.1fC", temp);
    u8g2.sendBuffer();
    delay(1000);
    break;
  case NORMAL:
    Serial.println("Startup: NORMAL");
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_5x8_tf);
    u8g2.setCursor(0, 10);
    u8g2.printf("bcnt: %d", readBootCount());
    u8g2.sendBuffer();
    delay(1000);
    break;
  }

  // Abschalten von BME + OLED + sd card via gate_pin
  digitalWrite(gate_pin, LOW);
  delay(100); // kurz warten, damit Geräte abschalten

  // Deep Sleep für x
  esp_sleep_enable_timer_wakeup(5 * 60 * 1000000ULL);
  // esp_sleep_enable_timer_wakeup(5 * 1000000ULL);
  esp_deep_sleep_start();
}
