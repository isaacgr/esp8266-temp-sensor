#ifndef TEMP_H
#define TEMP_H

#include <Wire.h>

int displayTempHumid(float temp, float humidity, float temp_f);
int postTemperature(float temp, float humidity, float temp_f);

#endif
