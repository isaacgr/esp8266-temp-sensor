#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PicoMQTT.h>
#include <WiFiClient.h>
#include <cstdio>
#include <cstring>
#include <defines.h>
#include <temp.h>

DHT dht(DHT_PIN, DHT_TYPE);
PicoMQTT::Client mqtt(MQTT_SERVER, 1883);

/*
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
uint8_t check[8] = {0x0, 0x1, 0x3, 0x16, 0x1c, 0x8, 0x0};
uint8_t thermometer[8] = {0x04, 0x0A, 0x0A, 0x0A, 0x0E, 0x1F, 0x1F, 0x0E};
uint8_t waterDrop[8] = {0x04, 0x04, 0x0A, 0x0A, 0x11, 0x11, 0x11, 0x0E};

int POLL_COUNTER = 0;
int WIFI_POLL_CTR = 0;

int POLL_PERIOD = 60;
int WIFI_POLL_PERIOD = 20;

bool CHECK = false;

void check_wifi(void)
{
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Wifi not connected.");
        lcd.setCursor(11, 1);
        lcd.print("WIFI");
        lcd.print("x");
    } else {
        Serial.printf(
            "\nWiFi connected, IP: %s\n", WiFi.localIP().toString().c_str()
        );
        lcd.setCursor(11, 1);
        lcd.print("WIFI");
        lcd.print(char(0));
    }
}

void IRAM_ATTR poll_params(void)
{
    POLL_COUNTER++;
    WIFI_POLL_CTR++;

    if (POLL_COUNTER == POLL_PERIOD) {
        CHECK = true;
        POLL_COUNTER = 0;
    }

    if (WIFI_POLL_CTR == WIFI_POLL_PERIOD) {
        check_wifi();
        WIFI_POLL_CTR = 0;
    }
}

void reconnect()
{
    Serial.print("Attempting MQTT connection...");

    if (mqtt.connect(MQTT_SERVER, 1883)) {
        Serial.println("connected");
    } else {
        Serial.println("failed. rc=?. trying again in 5 seconds");
        delay(5000);
    }
}

void setup()
{
    Serial.begin(115200);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    lcd.begin(16, 2);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.createChar(0, check);
    lcd.createChar(1, thermometer);
    lcd.createChar(2, waterDrop);

    check_wifi();

    mqtt.begin();

    dht.begin();

    noInterrupts();
    timer1_attachInterrupt(poll_params);
    timer1_isr_init();
    timer1_enable(TIM_DIV256, TIM_EDGE, TIM_LOOP);
    timer1_write(312500); // 80MHz == 1sec
    interrupts();

    CHECK = true;
}

payload readingToPayload(float reading)
{
    payload p;
    p.size = sizeof(p.data);
    snprintf(p.data, p.size, "%d", (int)reading);

    return p;
};

void loop()
{
    if (!mqtt.connected()) {
        reconnect();
    }

    mqtt.loop();

    if (CHECK == true) {
        CHECK = false;

        Serial.println("Reading DHT sensor...");

        float t = dht.readTemperature();
        float t_f = dht.readTemperature(true);
        float h = dht.readHumidity();

        Serial.printf("%fC,%fF,%f%%\n", t, t_f, h);

        displayTempHumid(t, h, t_f);

        payload temp = readingToPayload(t);
        payload temp_f = readingToPayload(t_f);
        payload humid = readingToPayload(h);

        mqtt.publish(
            "home/basement/cellar/temperature",
            (const void *)temp.data,
            temp.size
        );
        mqtt.publish(
            "home/basement/cellar/temperatureF",
            (const void *)temp_f.data,
            temp_f.size
        );
        mqtt.publish(
            "home/basement/cellar/humidity",
            (const void *)humid.data,
            humid.size
        );
    }
}
