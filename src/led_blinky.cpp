#include "led_blinky.h"

void led_blinky(void *pvParameters){
  
  pinMode(LED_GPIO, OUTPUT);

  while(1) {  
    if (xSemaphoreTake(xBinarySemaphoreTempHigh, portMAX_DELAY) == pdTRUE) {
      while (1) {
        digitalWrite(LED_GPIO, HIGH);
        vTaskDelay(pdMS_TO_TICKS(100));  // Fast blink
        digitalWrite(LED_GPIO, LOW);
        vTaskDelay(pdMS_TO_TICKS(100));

        if (xSemaphoreTake(xBinarySemaphoreTempMedium, 0) || xSemaphoreTake(xBinarySemaphoreTempLow, 0)) {
          break;
        }
      }
      continue;
    }
    
    if (xSemaphoreTake(xBinarySemaphoreTempMedium, portMAX_DELAY) == pdTRUE) {
      while (1) {
        digitalWrite(LED_GPIO, HIGH);
        vTaskDelay(pdMS_TO_TICKS(500));  // Normal blink
        digitalWrite(LED_GPIO, LOW);
        vTaskDelay(pdMS_TO_TICKS(500));

        if (xSemaphoreTake(xBinarySemaphoreTempHigh, 0) || xSemaphoreTake(xBinarySemaphoreTempLow, 0)) {
          break;
        }
      }
      continue;
    }

    if (xSemaphoreTake(xBinarySemaphoreTempLow, portMAX_DELAY) == pdTRUE) {
      while (1) {
        digitalWrite(LED_GPIO, HIGH);
        vTaskDelay(pdMS_TO_TICKS(1000));  // Slow blink
        digitalWrite(LED_GPIO, LOW);
        vTaskDelay(pdMS_TO_TICKS(1000));

        if (xSemaphoreTake(xBinarySemaphoreTempHigh, 0) || xSemaphoreTake(xBinarySemaphoreTempMedium, 0)) {
          break;
        }
      }
      continue;
    }
  }
}