#include "Arduino.h"
#include <PubSubClient.h>
#include <ESP8266WiFi.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include "RcSwitch/RCSwitch.h"
#include "Constants.h"
#include "Adafruit_NeoPixel.h"
#include "ArduinoJson.h"

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
JsonDocument jsonPayload;
RCSwitch receiver = RCSwitch();
Adafruit_NeoPixel led(1, LED_PIN, NEO_GRB);

void connectWifi() {
  delay(10);
  Serial.printf("Connecting to %s\n", WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nWiFi connected with IP address: ");
  Serial.println(WiFi.localIP());
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);
}

void connectMqtt() {
  while (!mqttClient.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (mqttClient.connect(DEVICE_NAME)) {
      Serial.println("MQTT connected");
      mqttClient.subscribe(MODE_TOPIC);
      Serial.printf("Topic %s subscribed\n", MODE_TOPIC);
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 3 seconds");   // Wait 5 seconds before retrying
      delay(3000);
    }
  }
}

uint32_t startLedTime = millis();
void callback(char* topicP, byte* payload, unsigned int length) {
  String topic(topicP);
  if(topic == MODE_TOPIC) {
    Serial.printf("Received a mode event");
    deserializeJson(jsonPayload, payload);
    String mode = jsonPayload["Mode"].as<String>();
    if(mode == "NextSong")
    {
        startLedTime = millis();
        led.setPixelColor(0, Adafruit_NeoPixel::Color(0, 255, 0));
        led.show();
    }
    else if(mode == "PlayPause")
    {
        startLedTime = millis();
        led.setPixelColor(0, Adafruit_NeoPixel::Color(0, 0, 255));
        led.show();
    }
    else if(mode == "Playlist")
    {
        startLedTime = millis();
        led.setPixelColor(0, Adafruit_NeoPixel::Color(255, 0, 0));
        led.show();
    }
    else 
    {
      Serial.print("Received an unknown mode ");
      Serial.println(mode);
    }
  } else {
    Serial.print("Received an unknown topic ");
    Serial.println(topic);
  }
}

void initRemote()
{
  Serial.println("Starting remote init phase");
  receiver.enableTransmit(TRANSMITER_PIN);
  receiver.setPulseLength(PULSE_LENGTH);
  ELECHOUSE_cc1101.SetTx();
  for (int i = 1; i <= 4; i++)
  {
    uint32_t code = BASE_CODE + i;
    for (int j = 0; j < 10; j++)
    {
      Serial.printf("Send code %ld try %d\n", code, j);
      receiver.send(code, 24);
      delay(1000);
    }
  }
  receiver.disableTransmit();
}

void initLed() {
  led.begin();
  led.setPixelColor(0, Adafruit_NeoPixel::Color(0, 0, 255));
  led.show();
  delay(3000);
  led.clear();
  led.show();
}

void setup()
{
  Serial.begin(115200);
  while (!Serial)
  {
    delay(1);
  }
  Serial.println();

  if (ELECHOUSE_cc1101.getCC1101()){       // Check the CC1101 Spi connection.
    Serial.println("CC1101 connected");
  } else {
    Serial.println("CC1101 not available");
  }

  ELECHOUSE_cc1101.Init();            // must be set to initialize the cc1101!
  ELECHOUSE_cc1101.setMHZ(433.92); 

  if (INIT_REMOTE)
  {
    initRemote();
  }

  connectWifi();

  mqttClient.setServer(WiFi.gatewayIP(), MQTT_PORT);
  mqttClient.setCallback(callback);
  connectMqtt();

  Serial.println("Setuping 433MHz receiver");
  receiver.enableReceive(RECEIVER_PIN);
  receiver.setPulseLength(PULSE_LENGTH);
  ELECHOUSE_cc1101.SetRx();
  Serial.println("Receiver setupped");

  Serial.println("Setupping LED");
  initLed();
  Serial.println("LED Setupped");

  mqttClient.publish(INIT_TOPIC, INIT_PAYLOAD);
  Serial.println("Device setuped");
}

void loop()
{
  if (!mqttClient.connected())
  {
    connectMqtt();
  }
  mqttClient.loop();

  if(millis() - 5000 > startLedTime) {
    led.clear();
    led.show();
  }

  if (receiver.available())
  {
    uint32_t receivedValue = receiver.getReceivedValue();
    if (receivedValue < BASE_CODE + 1 || receivedValue > BASE_CODE + 4)
    {
      Serial.printf("Received unknown value : %d\n", receivedValue);
    }
    else
    {
      char buttonCode = 64 + (receivedValue - BASE_CODE);
      char payload[100];
      sprintf(payload, "{\"StatType\":\"ButtonPressed\",\"StatValues\":{\"Button\":\"%c\"}}", buttonCode);
      mqttClient.publish(STATS_TOPIC, payload);
      Serial.printf("Button %c pressed and published over MQTT\n", buttonCode);
    }
    delay(1000);
    receiver.resetAvailable();
  }
}