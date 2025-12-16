#include "mqtt_handler.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "MQTT";
static esp_mqtt_client_handle_t client = NULL;
static bool is_connected = false;

// Callback khi có sự kiện MQTT
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, 
                               int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT Connected!");
            is_connected = true;
            
            // Subscribe topic điều khiển
            esp_mqtt_client_subscribe(client, MQTT_TOPIC_CONTROL, 0);
            ESP_LOGI(TAG, "Subscribed to: %s", MQTT_TOPIC_CONTROL);
            break;
            
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "MQTT Disconnected");
            is_connected = false;
            break;
            
        case MQTT_EVENT_PUBLISHED:
            ESP_LOGI(TAG, "Message published successfully");
            break;
            
        case MQTT_EVENT_DATA:
            ESP_LOGI(TAG, "MQTT_EVENT_DATA");
            ESP_LOGI(TAG, "Topic: %.*s", event->topic_len, event->topic);
            ESP_LOGI(TAG, "Data: %.*s", event->data_len, event->data);
            
            // Xử lý lệnh điều khiển từ Firebase
            // TODO: Parse JSON và điều khiển thiết bị
            break;
            
        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT Error");
            break;
            
        default:
            break;
    }
}

void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .broker.address.port = MQTT_PORT,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
    };
    
    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
    
    ESP_LOGI(TAG, "MQTT client started");
}

void mqtt_publish_sensor_data(sensor_data_t data)
{
    if (!is_connected) {
        ESP_LOGW(TAG, "MQTT not connected, cannot publish");
        return;
    }
    
    // Tạo JSON payload
    char payload[256];
    snprintf(payload, sizeof(payload),
             "{\"temperature\":%.1f,\"humidity\":%.1f,\"co2_raw\":%d,\"co2_ppm\":%.1f,\"timestamp\":%lld}",
             data.temperature, data.humidity, data.co2_level, data.co2_ppm,
             (long long)(esp_timer_get_time() / 1000000));
    
    int msg_id = esp_mqtt_client_publish(client, MQTT_TOPIC_SENSOR, payload, 0, 1, 0);
    
    if (msg_id >= 0) {
        ESP_LOGI(TAG, "Published: %s", payload);
    } else {
        ESP_LOGE(TAG, "Publish failed");
    }
}

bool mqtt_is_connected(void)
{
    return is_connected;
}