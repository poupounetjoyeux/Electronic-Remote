#ifndef HEADER_CONSTANTS
#define HEADER_CONSTANTS

#define MQTT_PORT 1883

#define WIFI_SSID "Mariage"
#define WIFI_PASS "MorganeQuentin73"

#define DEVICE_NAME "Remote"
#define STATS_TOPIC DEVICE_NAME"/stats"
#define INIT_TOPIC DEVICE_NAME"/init"
#define MODE_TOPIC DEVICE_NAME"/mode"

#define INIT_PAYLOAD "{\"DeviceType\":\"Remote\"}"

// Tranceiver options
#define INIT_REMOTE false
#define TRANSMITER_PIN   D1
#define RECEIVER_PIN   D2
#define PULSE_LENGTH 150
#define BASE_CODE 2906240

// LED pin
#define LED_PIN D4

#endif