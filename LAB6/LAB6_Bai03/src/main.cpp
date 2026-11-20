#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

// --- CẤU HÌNH WI-FI ---
const char* ssid = "HUIT_SV";
const char* password = "";

// --- CẤU HÌNH MQTT BROKER ---
const char* mqtt_server = "192.168.10.10"; 
const int mqtt_port = 1883;

// --- ĐỊNH NGHĨA TOPIC ---
const char* control_topic = "home/living_room/control";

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

// Hàm callback: Được gọi tự động mỗi khi có tin nhắn gửi đến các topic mà ESP32 đã đăng ký (subscribe)
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Đã nhận tin nhắn từ Topic: ");
  Serial.println(topic);

  // Chuyển đổi mảng byte payload thành chuỗi ký tự (String)
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("Nội dung lệnh nhận được: ");
  Serial.println(message);
  Serial.println("-----------------------------------");
}

void reconnect() {
  // Lặp lại cho đến khi kết nối được MQTT Broker thành công
  while (!client.connected()) {
    Serial.print("Đang kết nối tới MQTT Broker...");
    
    // Tạo một client ID ngẫu nhiên
    String clientId = "ESP32Client-Sub-";
    clientId += String(random(0xffff), HEX);
    
    // Thử kết nối
    if (client.connect(clientId.c_str())) {
      Serial.println("đã kết nối!");
      
      // Đăng ký (Subscribe) topic điều khiển ngay sau khi kết nối thành công
      client.subscribe(control_topic);
      Serial.print("Đã Subscribe thành công topic: ");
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
  setup_wifi();
  
  // Thiết lập server MQTT và gán hàm callback xử lý tin nhắn nhận về
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  // Đảm bảo kết nối MQTT luôn duy trì
  if (!client.connected()) {
    reconnect();
  }
  // Duy trì vòng lặp MQTT để liên tục lắng nghe sự kiện (rất quan trọng cho callback)
  client.loop();
}