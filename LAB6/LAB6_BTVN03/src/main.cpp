#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- CẤU HÌNH WI-FI ---
const char* ssid = "Lab_Router/AP";
const char* password = "";

// --- CẤU HÌNH MQTT BROKER ---
const char* mqtt_server = "192.168.10.3"; // Đổi lại đúng IP Broker hiện tại của bạn
const int mqtt_port = 1883;

// --- ĐỊNH NGHĨA TOPIC & CHÂN RELAY (TRÁNH GPIO 12) ---
const char* cmd_topic    = "home/device/cmd";
const char* status_topic = "home/device/status";

const int LIGHT_RELAY_PIN = 25; // Relay 1 - Đèn (Active-LOW)
const int FAN_RELAY_PIN   = 26; // Relay 2 - Quạt (Active-LOW)

bool lightState = false; // false = OFF, true = ON
bool fanState   = false; // false = OFF, true = ON

WiFiClient espClient;
PubSubClient client(espClient);

void applyRelays() {
  // Relay Active-LOW: LOW = Bật (ON), HIGH = Tắt (OFF)
  digitalWrite(LIGHT_RELAY_PIN, lightState ? LOW : HIGH);
  digitalWrite(FAN_RELAY_PIN,   fanState   ? LOW : HIGH);
}

void publishAck(const char* deviceName, bool isOn, const char* msg = "Execution successful") {
  StaticJsonDocument<256> ackDoc;
  ackDoc["device"]    = deviceName;
  ackDoc["status"]    = isOn ? "ON" : "OFF";
  ackDoc["timestamp"] = millis();
  ackDoc["message"]   = msg;

  String ackPayload;
  serializeJson(ackDoc, ackPayload);

  bool ok = client.publish(status_topic, ackPayload.c_str());
  Serial.print("[ACK PUBLISH ");
  Serial.print(ok ? "OK" : "FAIL");
  Serial.print("] ");
  Serial.print(status_topic);
  Serial.print(" -> ");
  Serial.println(ackPayload);
}

void callback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, payload, length);
  if (err) {
    Serial.print("Loi parse JSON: ");
    Serial.println(err.c_str());
    return;
  }

  const char* target = doc["target"] | doc["device"] | "";
  const char* action = doc["action"] | doc["state"]  | "";

  if (strcmp(target, "light") == 0) {
    if (strcasecmp(action, "toggle") == 0) {
      lightState = !lightState;
    } else if (strcasecmp(action, "on") == 0 || strcmp(action, "1") == 0) {
      lightState = true;
    } else if (strcasecmp(action, "off") == 0 || strcmp(action, "0") == 0) {
      lightState = false;
    }
    applyRelays();
    Serial.print("[LIGHT] Trang thai: ");
    Serial.println(lightState ? "ON" : "OFF");
    publishAck("light", lightState);
  }
  else if (strcmp(target, "fan") == 0) {
    if (doc.containsKey("speed")) {
      int speedVal = doc["speed"].as<int>();
      fanState = (speedVal > 0);
    } else if (strcasecmp(action, "toggle") == 0) {
      fanState = !fanState;
    } else if (strcasecmp(action, "on") == 0 || strcmp(action, "1") == 0) {
      fanState = true;
    } else if (strcasecmp(action, "off") == 0 || strcmp(action, "0") == 0) {
      fanState = false;
    }
    applyRelays();
    Serial.print("[FAN] Trang thai: ");
    Serial.println(fanState ? "ON" : "OFF");
    publishAck("fan", fanState);
  }
  else {
    Serial.print("Khong ro target: ");
    Serial.println(target);
  }
}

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
    String clientId = "ESP32Client-Ack-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("thanh cong!");
      client.subscribe(cmd_topic);
      Serial.print("Da subscribe topic: ");
      Serial.println(cmd_topic);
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

  pinMode(LIGHT_RELAY_PIN, OUTPUT);
  pinMode(FAN_RELAY_PIN, OUTPUT);
  applyRelays(); // Tắt cả 2 relay khi khởi động

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
}