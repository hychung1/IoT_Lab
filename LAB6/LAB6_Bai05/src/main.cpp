#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- CẤU HÌNH WI-FI ---
const char* ssid = "HUIT_SV";
const char* password = "";

// --- CẤU HÌNH MQTT BROKER ---
const char* mqtt_server = "192.168.1.11"; // Đổi lại đúng IP hiện tại của máy ảo Linux nếu cần
const int mqtt_port = 1883;

// --- ĐỊNH NGHĨA TOPIC & CHÂN PHẦN CỨNG ---
const char* sensor_topic  = "home/living_room/sensor";  // Topic gửi dữ liệu cảm biến
const char* control_topic = "home/living_room/control"; // Topic nhận lệnh điều khiển
const int RELAY_PIN = 13;                               // Relay trên GPIO 13

// Relay Active-LOW: LOW = Bật (ON), HIGH = Tắt (OFF)
const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastSensorMillis = 0;
const unsigned long sensorInterval = 5000; // Gửi dữ liệu mỗi 5 giây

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

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Nhan tin nhan tu topic: ");
  Serial.println(topic);

  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("Payload nhan duoc: ");
  Serial.println(message);

  StaticJsonDocument<200> doc;
  DeserializationError error = deserializeJson(doc, message);

  if (error) {
    Serial.print("Loi giai ma JSON: ");
    Serial.println(error.c_str());
    return;
  }

  const char* device = doc["device"];
  const char* state  = doc["state"];

  if (device != nullptr && state != nullptr) {
    if (strcmp(device, "relay_1") == 0) {
      if (strcmp(state, "ON") == 0) {
        digitalWrite(RELAY_PIN, RELAY_ON);
        Serial.println("-> relay_1: ON");
      } else if (strcmp(state, "OFF") == 0) {
        digitalWrite(RELAY_PIN, RELAY_OFF);
        Serial.println("-> relay_1: OFF");
      } else {
        Serial.println("-> Trang thai 'state' khong hop le!");
      }
    } else {
      Serial.println("-> Ten 'device' khong khop!");
    }
  } else {
    Serial.println("-> Thieu truong 'device' hoac 'state'!");
  }
  Serial.println("-----------------------------------");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Dang ket noi MQTT Broker...");
    String clientId = "ESP32Client-Lab5-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("thanh cong!");
      client.subscribe(control_topic);
      Serial.print("Da Subscribe: ");
      Serial.println(control_topic);
    } else {
      Serial.print("that bai, rc=");
      Serial.print(client.state());
      Serial.println(" -> thu lai sau 5s");
      delay(5000);
    }
  }
}

void publishSensorData() {
  StaticJsonDocument<200> doc;
  doc["device_id"]   = "ESP32_LivingRoom_01";
  doc["temperature"] = random(240, 330) / 10.0; // Ví dụ 24.0 - 33.0
  doc["humidity"]    = random(55, 85);
  doc["timestamp"]   = millis();

  String jsonString;
  serializeJson(doc, jsonString);

  client.publish(sensor_topic, jsonString.c_str());
  Serial.print("[PUBLISH] ");
  Serial.print(sensor_topic);
  Serial.print(" -> ");
  Serial.println(jsonString);
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF); // Khởi động ở trạng thái TẮT (OFF) an toàn

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  // Duy trì kết nối MQTT và xử lý bản tin đến ngay lập tức
  client.loop();

  // Gửi dữ liệu cảm biến định kỳ 5 giây mà không chặn vòng lặp bằng delay()
  unsigned long now = millis();
  if (now - lastSensorMillis >= sensorInterval) {
    lastSensorMillis = now;
    publishSensorData();
  }
}