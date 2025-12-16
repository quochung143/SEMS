#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "device_control.h"
#include "sensor_control.h"
#include "wifi_handler.h"
#include "mqtt_handler.h"

static const char *TAG = "MAIN";

// Ngưỡng cảnh báo
#define TEMP_THRESHOLD          30.0    // °C
#define HUMIDITY_THRESHOLD      80.0    // %
#define CO2_THRESHOLD           1000.0  // ppm

void control_logic_task(void *pvParameters)
{
    int count = 0;
    
    while(1) {
        sensor_data_t data = read_all_sensors();
        
        if (data.is_valid) {
            count++;
            
            ESP_LOGI(TAG, "=================================");
            ESP_LOGI(TAG, "Reading #%d", count);
            ESP_LOGI(TAG, "  Temperature : %.1f C", data.temperature);
            ESP_LOGI(TAG, "  Humidity    : %.1f %%", data.humidity);
            ESP_LOGI(TAG, "  CO2 Raw     : %d", data.co2_level);
            ESP_LOGI(TAG, "  CO2 Level   : %.1f ppm", data.co2_ppm);
            ESP_LOGI(TAG, "=================================");
            
            // 1. Điều khiển quạt theo nhiệt độ
            if (data.temperature > 35.0) {
                fan_speed(100);
            } else if (data.temperature > 32.0) {
                fan_speed(80);
            } else if (data.temperature > 30.0) {
                fan_speed(60);
            } else if (data.temperature > 28.0) {
                fan_speed(40);
            } else {
                fan_off();
            }
            
            // 2. Bật đèn cảnh báo khi độ ẩm cao
            if (data.humidity > HUMIDITY_THRESHOLD) {
                led_on();
                ESP_LOGW(TAG, "WARNING: High Humidity!");
            } else {
                led_off();
            }
            
            // 3. Cảnh báo khi nồng độ CO2 cao
            if (data.co2_ppm > CO2_THRESHOLD) {
                ESP_LOGE(TAG, "DANGER: High CO2 Level!");
                buzzer_beep(5);
                led_on();
            } else if (data.co2_ppm > CO2_THRESHOLD * 0.8) {
                ESP_LOGW(TAG, "WARNING: CO2 level increasing");
                buzzer_beep(2);
            }
            
        } else {
            ESP_LOGE(TAG, "Failed to read sensors!");
            buzzer_beep(1);
        }
        
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "   SMART ENVIRONMENTAL MONITORING");
    ESP_LOGI(TAG, "         SYSTEM v1.0");
    ESP_LOGI(TAG, "   Sensors: SHT31 + MQ-9");
    ESP_LOGI(TAG, "   Devices: Fan + LED + Buzzer");
    ESP_LOGI(TAG, "========================================");
    
    ESP_LOGI(TAG, "Initializing hardware...");
    device_init();
    sensor_init();
    
    ESP_LOGI(TAG, "Testing devices...");
    
    led_on();
    vTaskDelay(300 / portTICK_PERIOD_MS);
    led_off();
    
    buzzer_beep(2);
    
    fan_speed(50);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    fan_off();
    
    ESP_LOGI(TAG, "Starting control task...");
    xTaskCreate(control_logic_task, "control_logic", 8192, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "System started successfully!");
}