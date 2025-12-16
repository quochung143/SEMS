#ifndef MQTT_HANDLER_H
#define MQTT_HANDLER_H

#include "sensor_control.h"

// Cấu hình MQTT
#define MQTT_BROKER_URI     "mqtt://broker.hivemq.com"  // Hoặc broker của bạn
#define MQTT_PORT           1883
#define MQTT_USERNAME       ""  // Nếu có
#define MQTT_PASSWORD       ""  // Nếu có

// Topics
#define MQTT_TOPIC_SENSOR   "sems/sensor/data"
#define MQTT_TOPIC_CONTROL  "sems/control/command"

// Khởi tạo MQTT
void mqtt_app_start(void);

// Publish dữ liệu sensor
void mqtt_publish_sensor_data(sensor_data_t data);

// Kiểm tra kết nối
bool mqtt_is_connected(void);

#endif