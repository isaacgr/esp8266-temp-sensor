#ifndef TEMP_H
#define TEMP_H

#include "Adafruit_LiquidCrystal.h"
#include <DHT.h>
#include <Wire.h>

extern Adafruit_LiquidCrystal lcd;
extern DHT dht;

struct payload {
    char data[16] = "";
    size_t size;
};

payload readingToPayload(float reading);
int displayTempHumid(float temp, float humidity, float temp_f);

#endif
