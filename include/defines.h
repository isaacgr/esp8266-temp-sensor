#ifndef DEFINES_H
#define DEFINES_H

#define MQTT_SERVER "homeassistant-mqtt.local"

#define WIFI_SSID "VIRGIN559"
#define WIFI_PASS "412C7934"

#define DHT_TYPE DHT22
#define DHT_PIN 13
typedef enum {
    DHT_UP = 0,
    DHT_ERR = -1,
} dht_status_t;

#endif
