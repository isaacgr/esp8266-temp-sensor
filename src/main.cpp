#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PicoMQTT.h>
#include <WiFiClient.h>
#include <defines.h>
#include <temp.h>

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient client;
PicoMQTT::Client mqtt(MQTT_BROKER);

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
uint8_t thermometer[8] = {
    0b00100, 0b01010, 0b01010, 0b01010, 0b01110, 0b11111, 0b11111, 0b01110};

uint8_t waterDrop[8] = {
    0b00100, 0b00100, 0b01010, 0b01010, 0b10001, 0b10001, 0b10001, 0b01110};

int POLL_COUNTER = 0;
int WIFI_POLL_CTR = 0;

int POLL_PERIOD = 120;
int WIFI_POLL_PERIOD = 20;

bool CHECK = false;

void check_wifi(void)
{
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Wifi not connected.");
        lcd.setCursor(15, 1);
        lcd.print("X");
    } else {
        Serial.printf(
            "\nWiFi connected, IP: %s\n", WiFi.localIP().toString().c_str());
        lcd.setCursor(15, 1);
        lcd.print(char(0));
    }
}

void IRAM_ATTR poll_dht(void)
{
    POLL_COUNTER++;
    if (POLL_COUNTER == POLL_PERIOD) {
        CHECK = true;
        POLL_COUNTER = 0;
    }
}

void IRAM_ATTR poll_wifi(void)
{
    WIFI_POLL_CTR++;
    if (WIFI_POLL_CTR == WIFI_POLL_PERIOD) {
        check_wifi();
        WIFI_POLL_CTR = 0;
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

    dht.begin();

    mqtt.begin();

    noInterrupts();
    timer1_attachInterrupt(poll_dht);
    timer1_attachInterrupt(poll_wifi);
    timer1_isr_init();
    timer1_enable(TIM_DIV256, TIM_EDGE, TIM_LOOP);
    timer1_write(312500); // 80MHz == 1sec
    interrupts();

    CHECK = true;
}

void loop()
{
    mqtt.loop();

    if (CHECK == true) {
        CHECK = false;

        float t = dht.readTemperature();
        float h = dht.readTemperature(true);
        float t_f = dht.readHumidity();

        Serial.println("Reading DHT sensor...");
        Serial.printf("%fC,%fF,%f%%", t, t_f, h);

        displayTempHumid(t, h, t_f);
    }
}
