#include "neo_blinky.h"


void neo_blinky(void *pvParameters){


    Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
    strip.begin();
    // Set all pixels to off to start
    strip.clear();
    strip.show();

    while(1) {

        if(xSemaphoreTake(xBinarySemaphoreTempHigh, portMAX_DELAY) == pdTRUE) {
            // High temperature detected, set NeoPixel to red
            while(1) {
                strip.setPixelColor(0, strip.Color(255, 0, 0)); // Red
                strip.show();
                vTaskDelay(pdMS_TO_TICKS(100));  // Fast blink
                strip.setPixelColor(0, strip.Color(0, 0, 0)); // Turn off
                strip.show();
                vTaskDelay(pdMS_TO_TICKS(100));

                // If temperature drops below the high threshold, break and check for the next temperature state
                if (xSemaphoreTake(xBinarySemaphoreTempMedium, 0) || xSemaphoreTake(xBinarySemaphoreTempLow, 0)) {
                    break;  // Exit fast blink and check temperature again
                }
            }
            continue;
        }

        if(xSemaphoreTake(xBinarySemaphoreTempMedium, portMAX_DELAY) == pdTRUE) {
            // Medium temperature detected, set NeoPixel to yellow
            while(1) {
                strip.setPixelColor(0, strip.Color(255, 255, 0)); // Yellow
                strip.show();
                vTaskDelay(pdMS_TO_TICKS(500));  // Normal blink
                strip.setPixelColor(0, strip.Color(0, 0, 0)); // Turn off
                strip.show();
                vTaskDelay(pdMS_TO_TICKS(500));

                // If temperature goes higher or lower, break and adjust blinking time
                if (xSemaphoreTake(xBinarySemaphoreTempHigh, 0) || xSemaphoreTake(xBinarySemaphoreTempLow, 0)) {
                    break;  // Exit normal blink and check temperature again
                }
            }
            continue;
        }
        if(xSemaphoreTake(xBinarySemaphoreTempLow, portMAX_DELAY) == pdTRUE) {
            // Low temperature detected, set NeoPixel to blue
            while(1) {
                strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue
                strip.show();
                vTaskDelay(pdMS_TO_TICKS(1000));  // Slow blink
                strip.setPixelColor(0, strip.Color(0, 0, 0)); // Turn off
                strip.show();
                vTaskDelay(pdMS_TO_TICKS(1000));

                // If temperature goes higher, break and adjust blinking time
                if (xSemaphoreTake(xBinarySemaphoreTempHigh, 0) || xSemaphoreTake(xBinarySemaphoreTempMedium, 0)) {
                    break;  // Exit slow blink and check temperature again
                }
            }
            continue;
        }
        /*
        strip.setPixelColor(0, strip.Color(255, 0, 0)); // Set pixel 0 to red
        strip.show(); // Update the strip

        // Wait for 500 milliseconds
        vTaskDelay(500);

        // Set the pixel to off
        strip.setPixelColor(0, strip.Color(0, 0, 0)); // Turn pixel 0 off
        strip.show(); // Update the strip

        // Wait for another 500 milliseconds
        vTaskDelay(500);
        */
    }
}