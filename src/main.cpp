#include "Adafruit_LiquidCrystal.h"
#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include <ESP8266WiFi.h>
#include <PicoMQTT.h>
#include <WiFiClient.h>
#include <temp.h>

DHT dht(13, DHT22);
WiFiClient client;
PicoMQTT::Server mqtt;

/*
  The circuit:
 * LCD RS pin to digital pin 12
 * LCD Enable pin to digital pin 14
 * LCD D4 pin to digital pin 5
 * LCD D5 pin to digital pin 4
 * LCD D6 pin to digital pin 0
 * LCD D7 pin to digital pin 2
 * 10K resistor:
 * ends to +5V and ground
 * wiper to LCD VO pin (pin 3)
*/

Adafruit_LiquidCrystal lcd(12, 14, 5, 4, 0, 2);

int POLL_COUNTER = 0;
int POLL_PERIOD = 120;
bool CHECK = false;

void IRAM_ATTR timer1_ISR(void) {
  POLL_COUNTER++;
  if (POLL_COUNTER == POLL_PERIOD) {
    CHECK = true;
    POLL_COUNTER = 0;
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.begin("VIRGIN559", "412C7934");
  lcd.begin(16, 2);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Waiting for connection");
    lcd.setCursor(0, 0);
    lcd.print("Wait for wifi");
    delay(1000);
  }
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connected");
  Serial.printf("WiFi connected, IP: %s\n", WiFi.localIP().toString().c_str());
  dht.begin();

  // Subscribe to a topic pattern and attach a callback
  mqtt.subscribe("esp/environ", [](const char *topic, const char *payload) {
    Serial.printf("Received message in topic '%s': %s\n", topic, payload);
  });

  // Start the broker
  mqtt.begin();
  // Setup interrupts
  noInterrupts();
  timer1_attachInterrupt(timer1_ISR);
  timer1_isr_init();
  timer1_enable(TIM_DIV256, TIM_EDGE, TIM_LOOP);
  timer1_write(312500); // 80MHz == 1sec
  interrupts();

  CHECK = true;
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("No wifi");
    Serial.println("Wifi not connected.");
  } else {
    mqtt.loop();

    if (CHECK == true) {
      CHECK = false;

      Serial.println("Reading DHT sensor...");
      Serial.printf("%f", dht.readTemperature());
      Serial.printf("\n%f", dht.readTemperature(true));
      Serial.printf("\n%f\n", dht.readHumidity());
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.printf("Temp: %dC/%dF", int(dht.readTemperature()),
                 int(dht.readTemperature(true)));
      lcd.setCursor(0, 1);
      lcd.printf("Hum: %d%%", int(dht.readHumidity()));
    }
  }
}
