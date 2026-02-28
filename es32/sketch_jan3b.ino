#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#define BTN_PIN 12

// 1. ตั้งค่า WiFi
const char* WIFI_NAME = "server";
const char* WIFI_PASS = "1234567890";

// 2. ใส่ Channel Access Token ของคุณที่นี่ (ยาวๆ)
const String LINE_TOKEN = "Bs4WDA1b4WP5R2R4uCbC+QrGB6rfPeS4Di05V2Sdvl0IfnwUWT5moUD7SeAvlc5EhRPSo0WiaTH7jnXTbrULayukSNpCo12M8MmsvZevwpQEAzSs4tyvRprnt/VRqCmGIJ2HUc/0GY9zs7Qjpodx6gdB04t89/1O/w1cDnyilFU="; 

WiFiClientSecure client;

bool lastBtn = HIGH;
unsigned long lastSend = 0;

void sendLineBroadcast() {
  client.setInsecure(); // จำเป็นสำหรับ HTTPS บน ESP32
  HTTPClient http;
  
  // ยิงตรงไปที่ Server ของ LINE (Broadcast คือส่งหาทุกคนที่แอด Bot)
  String url = "https://api.line.me/v2/bot/message/broadcast";
  
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " + LINE_TOKEN);

    // รูปแบบข้อความ JSON ที่ LINE กำหนด
    String body = "{\"messages\":[{\"type\":\"text\",\"text\":\"🖊 มีคนมาซื้อปากกาแล้วจ้า!\"}]}";
    
    int httpResponseCode = http.POST(body);
    
    if (httpResponseCode > 0) {
      Serial.printf("ส่งสำเร็จ! Response: %d\n", httpResponseCode);
    } else {
      Serial.printf("ส่งพลาด! Error: %s\n", http.errorToString(httpResponseCode).c_str());
    }
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected! ESP32 Ready.");
}

void loop() {
  bool btn = digitalRead(BTN_PIN);

  // ตรวจสอบการกดปุ่ม (ทำงานเมื่อปุ่มถูกกด)
  if (lastBtn == HIGH && btn == LOW) {
    // ป้องกันการส่งซ้ำ (Cooldown 3 วินาที)
    if (millis() - lastSend > 3000) {
      Serial.println("Button Pressed! Sending LINE...");
      sendLineBroadcast();
      lastSend = millis();
    }
  }

  lastBtn = btn;
}