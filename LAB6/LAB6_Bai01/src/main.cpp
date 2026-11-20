#include <Arduino.h>
#include <ArduinoJson.h>

void setup() {
  // Khởi tạo giao tiếp Serial ở tốc độ 115200
  Serial.begin(115200);
  while (!Serial) continue;
}

void loop() {
  // 1. Khai báo StaticJsonDocument với dung lượng 200 bytes
  StaticJsonDocument<200> doc;

  // 2. Đưa các trường dữ liệu vào đối tượng JSON (giả lập dữ liệu cảm biến)
  doc["device_id"] = "ESP32_01";
  doc["temperature"] = 28.5;
  doc["humidity"] = 65;
  doc["timestamp"] = millis(); // Dùng thời gian chạy (ms) làm timestamp giả lập

  // 3. Chuyển đổi object JSON thành chuỗi (String)
  String jsonString;
  serializeJson(doc, jsonString);

  // 4. In chuỗi JSON ra Serial Monitor
  Serial.println("Chuỗi JSON dạng thu gọn (Compact):");
  Serial.println(jsonString);

  // (Tùy chọn) In định dạng đẹp để dễ nhìn trên Serial Monitor
  Serial.println("Chuỗi JSON dạng dễ đọc (Pretty):");
  serializeJsonPretty(doc, Serial);
  Serial.println("\n-----------------------------------");

  // Chờ 5 giây trước khi lặp lại
  delay(5000);
}