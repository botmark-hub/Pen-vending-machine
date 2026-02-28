#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// กำหนดพินอุปกรณ์
#define COIN_PIN 2
#define BTN_PIN 3
#define SERVO_PIN 4
#define LED_RED 5
#define LED_GREEN 6

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo motor;

volatile int pulseCount = 0;
unsigned long lastPulseTime = 0;

int totalMoney = 0;
const int PRICE = 5;

bool lastBtn = HIGH;   // สำหรับตรวจจับการกดครั้งเดียว
bool vending = false;  // ล็อกไม่ให้กดซ้ำขณะทำงาน

// ฟังก์ชัน Interrupt เมื่อเหรียญหยอดลงมา
void coinISR() {
  pulseCount++;
  lastPulseTime = millis();
}

// ฟังก์ชันเปิดไฟแดง (หยุดรอ/เครื่องทำงาน)
void setRed() {
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, HIGH);
}

// ฟังก์ชันเปิดไฟเขียว (พร้อมกดซื้อ)
void setGreen() {
  digitalWrite(LED_RED, HIGH);
  digitalWrite(LED_GREEN, LOW);
}

// ฟังก์ชันแสดงผลบนหน้าจอ LCD
void show() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Money: ");
  lcd.print(totalMoney);
  lcd.print(" Baht");
  lcd.setCursor(0, 1);
  lcd.print("Items: ");
  lcd.print(totalMoney / PRICE);
}

void setup() {
  Serial.begin(9600);

  pinMode(COIN_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

  motor.attach(SERVO_PIN);
  motor.write(180); // *** เปลี่ยนจุดเริ่มต้นให้ไปรอที่ 180 องศา ***

  lcd.init();
  lcd.backlight();

  // ตั้งค่า Interrupt ให้ขา Pin 2 (รับสัญญาณจากเครื่องรับเหรียญ)
  attachInterrupt(digitalPinToInterrupt(COIN_PIN), coinISR, FALLING);

  setRed();
  lcd.setCursor(0, 0);
  lcd.print("  Insert Coin");
  lcd.setCursor(0, 1);
  lcd.print("  Price 5 Baht");
}

void loop() {

  // ===== ส่วนของการรับเหรียญ =====
  if (pulseCount > 0 && millis() - lastPulseTime > 300) {
    int c = pulseCount;
    pulseCount = 0;
    totalMoney += c; 
    show();
  }

  int canVend = totalMoney / PRICE;

  // ===== แสดงสถานะไฟและข้อความบน LCD =====
  if (!vending) {
    if (canVend <= 0) {
      setRed();
      lcd.setCursor(0, 1);
      lcd.print("Add Coin...     ");
    } else {
      setGreen();
      lcd.setCursor(0, 1);
      lcd.print("Press Button!   ");
    }
  }

  // ===== ตรวจสอบการกดปุ่ม (ทำงานครั้งเดียวเมื่อกดลง) =====
  bool btn = digitalRead(BTN_PIN);

  if (!vending && lastBtn == HIGH && btn == LOW) {
    if (canVend > 0) {
      vending = true; // ล็อกระบบ
      setRed();       

      // วนลูปจ่ายของตามจำนวนที่เงินพอ
      for (int i = 0; i < canVend; i++) {
        lcd.setCursor(0, 1);
        lcd.print("Vending item: ");
        lcd.print(i + 1);

        motor.write(180);      // *** หมุนมาที่ 0 องศา เพื่อจ่ายของ ***
        delay(2000);         // หน่วงเวลา 2 วินาทีให้ของหล่น
        
        motor.write(0);    // *** หมุนกลับไปรอที่ 180 องศา ***
        delay(1000);         // หน่วงเวลาให้กลไกนิ่ง
      }

      totalMoney = 0;        // รีเซ็ตเงิน (จ่ายหมดเกลี้ยงตามยอดที่มี)
      show();
      Serial.println("BUY_EVENT_COMPLETE");

      vending = false; // ปลดล็อกระบบ
    }
  }

  lastBtn = btn; 
}