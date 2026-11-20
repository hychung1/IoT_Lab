#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- CẤU HÌNH WI-FI ---
const char* ssid = "HUIT_SV"; 
const char* password = "";

// --- CẤU HÌNH MQTT BROKER ---
const char* mqtt_server = "192.168.1.11"; 
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

// Biến lưu thời điểm gửi tin nhắn trước đó
unsigned long lastMsgTime = 0;
const long interval = 5000; // 5 giây gửi 1 lần

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Đang kết nối tới Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    attempts++;
    // Nếu kết nối quá lâu (hơn 20 giây), tiến hành khởi động lại vòng lặp thử kết nối
    if (attempts > 40) {
      Serial.println("\nKhông thể kết nối Wi-Fi, đang thử lại từ đầu...");
      WiFi.begin(ssid, password);
      attempts = 0;
    }
  }

  Serial.println("");
  Serial.println("Đã kết nối Wi-Fi thành công!");
  Serial.print("Địa chỉ IP của ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  // Lặp lại cho đến khi kết nối được MQTT Broker thành công
  while (!client.connected()) {
    Serial.print("Đang kết nối tới MQTT Broker tại ");
    Serial.print(mqtt_server);
    Serial.print("...");
    
    // Tạo một client ID ngẫu nhiên để tránh xung đột
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    // Thử kết nối
    if (client.connect(clientId.c_str())) {
      Serial.println("đã kết nối thành công!");
    } else {
      Serial.print("thất bại, rc=");
      Serial.print(client.state());
      Serial.println(" (Kiểm tra lại IP broker hoặc tường lửa). Thử lại sau 5 giây...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  
  // Thiết lập server MQTT
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  // Kiểm tra nếu mất kết nối Wi-Fi thì gọi lại hàm kết nối
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Mất kết nối Wi-Fi, đang kết nối lại...");
    setup_wifi();
  }

  // Đảm bảo kết nối MQTT luôn duy trì
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Kiểm tra thời gian: Cứ sau 5 giây sẽ thực hiện đo và gửi dữ liệu
  unsigned long now = millis();
  if (now - lastMsgTime > interval) {
    lastMsgTime = now;

    // 1. Tạo đối tượng StaticJsonDocument (tăng lên 250 bytes cho rộng rãi)
    StaticJsonDocument<250> doc;

    // 2. Đưa dữ liệu cảm biến giả lập vào đối tượng JSON
    doc["device_id"] = "ESP32_01";
    doc["temperature"] = random(20, 35) + 0.5; // Nhiệt độ từ 20 - 35 độ C
    doc["humidity"] = random(50, 90);           // Độ ẩm từ 50% - 90%
    doc["timestamp"] = millis();

    // 3. Chuyển đổi object JSON thành chuỗi ký tự (String)
    String jsonString;
    serializeJson(doc, jsonString);

    // 4. Publish chuỗi JSON lên MQTT Topic theo yêu cầu của bài lab
    const char* topic = "home/living_room/sensor";
    
    Serial.print("Publishing message to topic ");
    Serial.print(topic);
    Serial.print(": ");
    Serial.println(jsonString);

    // Gửi bản tin lên broker
    if (client.publish(topic, jsonString.c_str())) {
      Serial.println("-> Gửi bản tin MQTT thành công!");
    } else {
      Serial.println("-> Gửi bản tin MQTT thất bại!");
    }
    Serial.println("-----------------------------------");
  }
}