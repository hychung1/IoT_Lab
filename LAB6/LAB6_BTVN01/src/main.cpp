#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// --- CẤU HÌNH WI-FI ---
const char* ssid = "HUIT_SV";
const char* password = "";

// --- CẤU HÌNH MQTT BROKER ---
const char* mqtt_server = "192.168.1.11"; // Đổi lại đúng IP Broker hiện tại của bạn
const int mqtt_port = 1883;

// --- ĐỊNH NGHĨA TOPIC & CHÂN CẢM BIẾN ---
const char* sensor_topic = "vnhome/sensor/data"; // Topic theo yêu cầu BTVN Bài 1
#define DHTPIN 15
#define DHTTYPE DHT11
const int LDR_PIN = 2; // Chân ADC1 đọc giá trị analog ánh sáng

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublishMillis = 0;
const unsigned long publishInterval = 10000; // Mỗi 10 giây gửi một lần theo yêu cầu

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Dang ket noi Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Da ket noi Wi-Fi thanh cong!");
  Serial.print("IP cua ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Dang ket noi MQTT Broker...");
    String clientId = "ESP32Client-Env-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("thanh cong!");
    } else {
      Serial.print("that bai, rc=");
      Serial.print(client.state());
      Serial.println(" -> thu lai sau 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Cấu hình độ phân giải ADC 12-bit (0 - 4095) cho ESP32
  analogReadResolution(12);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastPublishMillis >= publishInterval) {
    lastPublishMillis = now;

    // 1. Đọc dữ liệu từ DHT11, LDR và RSSI
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature(); // Độ C
    int lightAnalog = analogRead(LDR_PIN);     // Giá trị analog (0 - 4095)
    int rssi = WiFi.RSSI();                    // Cường độ tín hiệu Wi-Fi (dBm)

    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("Loi doc cam bien DHT11! Kiem tra lai day DATA/VCC/GND.");
      return;
    }

    // 2. Đóng gói vào cấu trúc JSON duy nhất
    StaticJsonDocument<256> doc;
    doc["device_id"]   = "ESP32_Env_01";
    doc["temperature"] = temperature;
    doc["humidity"]    = humidity;
    doc["light"]       = lightAnalog;
    doc["rssi"]        = rssi;
    doc["timestamp"]   = millis();

    String jsonString;
    serializeJson(doc, jsonString);

    // 3. Publish lên topic riêng
    client.publish(sensor_topic, jsonString.c_str());
    Serial.print("[PUBLISH] ");
    Serial.print(sensor_topic);
    Serial.print(" -> ");
    Serial.println(jsonString);
  }
}