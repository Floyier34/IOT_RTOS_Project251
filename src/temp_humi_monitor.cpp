#include "temp_humi_monitor.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include "task_check_info.h"
#include "task_webserver.h"
#include "task_core_iot.h"
DHT20 dht20;
LiquidCrystal_I2C lcd(33,16,2);

#define TEMP_HIGH_THRESHOLD 30.0f
#define TEMP_MEDIUM_THRESHOLD 20.0f
#define TEMP_LOW_THRESHOLD 10.0f

#define HUMIDITY_HIGH_THRESHOLD 70.0f
#define HUMIDITY_MEDIUM_THRESHOLD 40.0f
#define HUMIDITY_LOW_THRESHOLD 20.0f

void temp_humi_monitor(void *pvParameters){

    //vTaskDelay(pdMS_TO_TICKS(500));

    Wire.begin(11, 12);  // Wire initialization only once
    Serial.begin(115200);
    dht20.begin();
    lcd.begin();

    while (1) {
        dht20.read();
        // Reading temperature in Celsius
        float temperature = dht20.getTemperature();
        // Reading humidity
        float humidity = dht20.getHumidity();

        // Check if any reads failed
        if (isnan(temperature) || isnan(humidity)) {
            Serial.println("Failed to read from DHT sensor!");
            temperature = humidity =  -1;
        }

        glob_temperature = temperature;
        glob_humidity = humidity;

        static uint32_t lastCoreIoTSend = 0;
        const uint32_t publishIntervalMs = 5000;

        const bool canPublishToCloud = hasValidConnectivityIds() &&
                                       WiFi.getMode() == WIFI_STA &&
                                       WiFi.status() == WL_CONNECTED &&
                                       (millis() - lastCoreIoTSend) >= publishIntervalMs;

        if (hasValidConnectivityIds())
        {
            StaticJsonDocument<192> telemetryDoc;
            telemetryDoc["page"] = "telemetry";
            telemetryDoc["mode"] = "live";
            JsonObject value = telemetryDoc.createNestedObject("value");
            value["temperature"] = temperature;
            value["humidity"] = humidity;

            String payload;
            serializeJson(telemetryDoc, payload);
            Webserver_sendata(payload);
        }

        if (canPublishToCloud)
        {
            CORE_IOT_sendata("telemetry", "temperature", String(temperature, 2));
            CORE_IOT_sendata("telemetry", "humidity", String(humidity, 2));
            lastCoreIoTSend = millis();
        }


        if (temperature >= TEMP_HIGH_THRESHOLD) {
            xSemaphoreGive(xBinarySemaphoreTempHigh);
        } else if (temperature >= TEMP_MEDIUM_THRESHOLD && temperature < TEMP_HIGH_THRESHOLD) {
            xSemaphoreGive(xBinarySemaphoreTempMedium);
        } else if (temperature < TEMP_MEDIUM_THRESHOLD) {
            xSemaphoreGive(xBinarySemaphoreTempLow);
        }

        if (humidity >= HUMIDITY_HIGH_THRESHOLD) {
            xSemaphoreGive(xBinarySemaphoreHumidityHigh);
        } else if (humidity >= HUMIDITY_MEDIUM_THRESHOLD && humidity < HUMIDITY_HIGH_THRESHOLD) {
            xSemaphoreGive(xBinarySemaphoreHumidityMedium);
        } else if (humidity < HUMIDITY_MEDIUM_THRESHOLD) {
            xSemaphoreGive(xBinarySemaphoreHumidityLow);
        }

        // Print the results to the serial monitor
        Serial.print("Humidity: ");
        Serial.print(humidity);
        Serial.print("%  Temperature: ");
        Serial.print(temperature);
        Serial.println("°C");

        // Update LCD Display
        lcd.clear();  // Clear the screen (optional, you can remove this if flickering is an issue)
        lcd.backlight();  // Ensure the backlight is on
        lcd.setCursor(0, 0);  // Position for temperature
        lcd.print("T:");
        lcd.print(temperature);
        lcd.print("C");

        lcd.setCursor(0, 1);  // Position for humidity
        lcd.print("H:");
        lcd.print(humidity);
        lcd.print("%");

        // Display temperature status on the second part of the screen
        lcd.setCursor(8, 0);  // Start from position 8, 0 (right side of the temperature value)
        if (temperature >= TEMP_MEDIUM_THRESHOLD - 5 && temperature <= TEMP_MEDIUM_THRESHOLD + 5) {
            lcd.print("NORMAL");
        } else if ((temperature >= TEMP_LOW_THRESHOLD && temperature < TEMP_MEDIUM_THRESHOLD - 5) ||
                   (temperature > TEMP_MEDIUM_THRESHOLD + 5 && temperature < TEMP_HIGH_THRESHOLD)) {
            lcd.print("WARNING");
        } else {
            lcd.print("CRITICAL");
        }

        // Display humidity status on the second part of the screen
        lcd.setCursor(8, 1);  // Start from position 8, 1 (right side of the humidity value)
        if (humidity >= HUMIDITY_MEDIUM_THRESHOLD - 5 && humidity <= HUMIDITY_MEDIUM_THRESHOLD + 5) {
            lcd.print("NORMAL");
        } else if ((humidity >= HUMIDITY_LOW_THRESHOLD && humidity < HUMIDITY_MEDIUM_THRESHOLD - 5) ||
                   (humidity > HUMIDITY_MEDIUM_THRESHOLD + 5 && humidity < HUMIDITY_HIGH_THRESHOLD)) {
            lcd.print("WARNING");
        } else {
            lcd.print("CRITICAL");
        }

        vTaskDelay(500 / portTICK_PERIOD_MS);  // Delay for 0.5 seconds
    }
}
