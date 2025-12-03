#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

extern const float TEMP_HIGH_THRESHOLD;
extern const float TEMP_MEDIUM_THRESHOLD;
extern const float TEMP_LOW_THRESHOLD;

extern const float HUMIDITY_HIGH_THRESHOLD;
extern const float HUMIDITY_MEDIUM_THRESHOLD;
extern const float HUMIDITY_LOW_THRESHOLD;

extern float glob_temperature;
extern float glob_humidity;

extern String WIFI_SSID;
extern String WIFI_PASS;
extern String CORE_IOT_TOKEN;
extern String CORE_IOT_SERVER;
extern String CORE_IOT_PORT;
  
extern boolean isWifiConnected;
extern SemaphoreHandle_t xBinarySemaphoreInternet;
extern SemaphoreHandle_t xBinarySemaphoreTempHigh;
extern SemaphoreHandle_t xBinarySemaphoreTempMedium;
extern SemaphoreHandle_t xBinarySemaphoreTempLow;
extern SemaphoreHandle_t xBinarySemaphoreHumidityHigh;
extern SemaphoreHandle_t xBinarySemaphoreHumidityLow;
extern SemaphoreHandle_t xBinarySemaphoreHumidityMedium;

#endif