#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- CẤU HÌNH WI-FI ---
const char* ssid = "HUIT_SV";
const char* password = "";

// --- CẤU HÌNH MQTT BROKER ---
const char* mqtt_server = "192.168.10.10"; 
const int mqtt_port = 1883;

// --- ĐỊNH NGHĨA TOPIC & CHÂN PHẦN CỨNG ---
const char* control_topic = "home/living_room/control";
const int RELAY_PIN = 13;

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Đang kết nối tới Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("Đã kết nối Wi-Fi thành công!");
}

// Hàm callback xử lý tin nhắn nhận từ broker
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Đã nhận tin nhắn từ Topic: ");
  Serial.println(topic);

  // 1. Chuyển đổi mảng byte payload thành chuỗi ký tự (String)
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("Nội dung JSON nhận được: ");
  Serial.println(message);

  // 2. Sử dụng ArduinoJson để giải mã (Parse) chuỗi JSON
  // Khai báo StaticJsonDocument (cấp phát dung lượng 200 bytes)
  StaticJsonDocument<200> doc;
  
  // Tiến hành giải mã chuỗi JSON
  DeserializationError error = deserializeJson(doc, message);

  // Kiểm tra xem quá trình giải mã có lỗi hay không
  if (error) {
    Serial.print("Lỗi giải mã JSON: ");
    Serial.println(error.c_str());
    return;
  }

  // 3. Trích xuất dữ liệu từ đối tượng JSON
  const char* device = doc["device"]; // Lấy giá trị trường "device"
  const char* state = doc["state"];   // Lấy giá trị trường "state"

  // Kiểm tra nếu các trường dữ liệu tồn tại
  if (device != nullptr && state != nullptr) {
    // 4. Viết câu lệnh điều kiện theo yêu cầu bài lab
    if (strcmp(device, "relay_1") == 0) {
      if (strcmp(state, "ON") == 0) {
        digitalWrite(RELAY_PIN, HIGH); // Bật thiết bị
        Serial.println("-> Thiết bị relay_1: ĐÃ BẬT (ON)");
      } 
      else if (strcmp(state, "OFF") == 0) {
        digitalWrite(RELAY_PIN, LOW);  // Tắt thiết bị
        Serial.println("-> Thiết bị relay_1: ĐÃ TẮT (OFF)");
      } else {
        Serial.println("-> Trạng thái (state) không hợp lệ!");
      }
    } else {
      Serial.println("-> Không đúng tên thiết bị (device) yêu cầu!");
    }
  } else {
    Serial.println("-> Cấu trúc JSON thiếu trường 'device' hoặc 'state'!");
  }
  
  Serial.println("-----------------------------------");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối tới MQTT Broker...");
    
    String clientId = "ESP32Client-Parse-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("đã kết nối!");
      
      // Đăng ký lại topic điều khiển sau khi kết nối
      client.subscribe(control_topic);
      Serial.print("Đã Subscribe topic: ");
      Serial.println(control_topic);
      
    } else {
      Serial.print("thất bại, rc=");
      Serial.print(client.state());
      Serial.println(" thử lại sau 5 giây...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // Cấu hình chân GPIO điều khiển thiết bị ở chế độ OUTPUT
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Mặc định ban đầu tắt thiết bị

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