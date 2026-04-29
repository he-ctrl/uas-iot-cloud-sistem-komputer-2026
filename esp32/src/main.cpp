#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "DHT.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Wi-Fi credentials
const char* ssid = "q";
const char* password = "hendryk1723";

// MQTT broker details
const char* mqtt_broker = "87ae4ca4620347a089f34d34a94cc951.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_username = "Sistem_komputer_angkatan_2023";
const char* mqtt_password = "Halodunia1";

// MQTT topic
const char* topic_publish_temp = "temp";
const char* topic_publish_hum = "hum";
const char* topic_subscribe = "led";

// DHT11 setup
#define DHTPIN 5
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// LCD I2C (alamat umum 0x27 atau 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Create instances  
WiFiClientSecure wifiClient;
PubSubClient mqttClient(wifiClient);

// Timing
long previous_time = 0;
bool blink_condition = false;
void blinkd2(int times) {
  if(blink_condition) {
    digitalWrite(2, HIGH);
    delay(times);
    digitalWrite(2, LOW);
    delay(times);
    return;
  }
 
}

// Callback function to handle incoming messages
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("]: ");
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);

  // Handle the message, e.g., turn on/off an LED based on message
  if (message == "1") {
    Serial.println("Turning on LED");
    blink_condition = true;
  } else if (message == "2") {
    Serial.println("Turning off LED");
    blink_condition = false;
  }
}

void setupMQTT() {
  mqttClient.setServer(mqtt_broker, mqtt_port);
  mqttClient.setCallback(mqttCallback);
}

void reconnect() {
  Serial.println("Connecting to MQTT Broker...");
  while (!mqttClient.connected()) {
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (mqttClient.connect(clientId.c_str(), mqtt_username, mqtt_password)) {
      Serial.println("Connected to MQTT Broker.");
      mqttClient.subscribe(topic_subscribe);
    } else {
      Serial.print("Failed, rc=");
      Serial.print(mqttClient.state());
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(2, OUTPUT);
  // DHT
  dht.begin();

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Connecting WiFi");

  // WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected to Wi-Fi");
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("WiFi Connected");
  wifiClient.setInsecure();

  setupMQTT();
}

void loop() {
  if (!mqttClient.connected()) {
    reconnect();
  }
  mqttClient.loop();
  blinkd2(100);
  long now = millis();
  if (now - previous_time > 3000) {
    previous_time = now;

    float suhu = dht.readTemperature();
    float kelembaban = dht.readHumidity();
    
    if (isnan(suhu) || isnan(kelembaban)) {
      Serial.println("Gagal membaca DHT11");

      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("DHT Error!");
      return;
    }

    // Serial Monitor
    Serial.print("Suhu: ");
    Serial.print(suhu);
    Serial.print(" C | Hum: ");
    Serial.print(kelembaban);
    Serial.println(" %");

    // LCD Display
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Suhu: ");
    lcd.print(suhu);
    lcd.print(" C");

    lcd.setCursor(0,1);
    lcd.print("Hum : ");
    lcd.print(kelembaban);
    lcd.print(" %");

    // // MQTT JSON
    // String payload = "{";
    // payload += "\"suhu\":" + String(suhu) + ",";
    // payload += "\"kelembaban\":" + String(kelembaban);
    // payload += "}";
    mqttClient.publish(topic_publish_temp, String(suhu).c_str());
    mqttClient.publish(topic_publish_hum, String(kelembaban).c_str());

  }
}

