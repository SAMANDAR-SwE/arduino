#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define RELAY_PIN 27
#define TEMP_LIMIT 30.0

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

float lastTemp = 0, lastHum = 0;
unsigned long lastSend = 0, lastRecv = 0;
bool alertState = false;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17); // RX=16, TX=17 (halqa uchun)

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  dht.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
}

void loop() {
  // 1. Yuboruvchi mantiq (issiqxona tomoni)
  if (millis() - lastSend > 2000) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      Serial2.print("T:");
      Serial2.print(t);
      Serial2.print(",H:");
      Serial2.println(h);
    }
    lastSend = millis();
  }

  // 2. Qabul qiluvchi mantiq (uy tomoni)
  if (Serial2.available()) {
    String msg = Serial2.readStringUntil('\n');
    int ti = msg.indexOf("T:");
    int hi = msg.indexOf(",H:");
    if (ti >= 0 && hi > ti) {
      lastTemp = msg.substring(ti + 2, hi).toFloat();
      lastHum  = msg.substring(hi + 3).toFloat();
      lastRecv = millis();
    }
  }

  // 3. Rele boshqaruvi
  if (lastTemp > TEMP_LIMIT) {
    digitalWrite(RELAY_PIN, HIGH);
    alertState = true;
  } else {
    digitalWrite(RELAY_PIN, LOW);
    alertState = false;
  }

  // 4. OLED displey (doim haroratni ko'rsatadi)
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("ISSIQXONA");

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print("T: ");
  display.print(lastTemp, 1);
  display.print(" C");

  display.setTextSize(1);
  display.setCursor(0, 36);
  display.print("Namlik: ");
  display.print(lastHum, 1);
  display.print(" %");

  display.setCursor(0, 48);
  display.print(alertState ? "!!! SIGNAL !!!" : "Holat: NORMAL");

  if (lastRecv != 0 && millis() - lastRecv > 10000) {
    display.setCursor(0, 56);
    display.print("Aloqa yo'q!");
  }
  display.display();
}