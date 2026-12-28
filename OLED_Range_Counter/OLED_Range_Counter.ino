#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <rotary.h> // Master-Rotary Library

// --- การกำหนดขาพิน (Pin Definitions) ---
// OLED Display (SH1106 ผ่าน I2C)
#define OLED_SDA    8  // ขา SDA 
#define OLED_SCL    9  // ขา SCL 

// Rotary Encoder EC11
#define ENCODER_PIN_A 1  // Pin A
#define ENCODER_PIN_B 2  // Pin B
#define START_STOP_BUTTON 3 // เปลี่ยนชื่อเป็นปุ่ม Start/Stop (ปุ่มกดของ Encoder)

// --- การกำหนดค่าช่วงตัวเลข (Range Configuration) ---
const int numRanges = 4;
// { Start, End }
int ranges[numRanges][2] = {
    {1, 5},
    {5, 10},
    {10, 15},
    {15, 20}
};

// --- การสร้าง Object ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1 
// สร้าง Object สำหรับ OLED
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// สร้าง Object สำหรับ Rotary Encoder
Rotary rotary = Rotary(ENCODER_PIN_A, ENCODER_PIN_B); 

// --- ตัวแปรสถานะ (State Variables) ---
int selectedRangeIndex = 0; 
bool isCounting = false;
int currentCount = 0; 
unsigned long lastUpdateTime = 0;
const long updateInterval = 1000; // นับทุก 1 วินาที

// ตัวแปรสำหรับสถานะข้อความชั่วคราว
bool showStatus = false;
String statusMessage = "";
unsigned long statusDisplayStartTime = 0;
const long statusDisplayDuration = 2000; // แสดงสถานะ 2 วินาที

// --- Prototypes ---
void updateDisplay();
void showTemporaryStatus(String message);
void handleStartStopButton(); // ฟังก์ชันใหม่สำหรับปุ่ม Pin 3

// --- Setup ---
void setup() {
    // 1. ตั้งค่า OLED
    Serial.begin(115200);
    Wire.begin(OLED_SDA, OLED_SCL);
    if (!display.begin(0x3C, true)) {
        Serial.println("OLED not found at 0x3C");
        while (true) delay(1000);
    }
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);

    // 2. ตั้งค่าปุ่มกด
    // ใช้ Pin 3 เป็นปุ่ม Start/Stop
    pinMode(START_STOP_BUTTON, INPUT_PULLUP); 

    // ไม่ใช้ Interrupt แต่จะตรวจสอบสถานะปุ่มใน loop() เพื่อจัดการ debounce ได้ง่ายขึ้น
    
    // 3. ตั้งค่าขา Encoder
    pinMode(ENCODER_PIN_A, INPUT_PULLUP);
    pinMode(ENCODER_PIN_B, INPUT_PULLUP);

    updateDisplay();
}

// --- Loop ---
void loop() {
    // 1. จัดการการหมุน Encoder (การเลือกช่วง)
    unsigned char result = rotary.process();

    if (result == rotary.clockwise() || result == rotary.counterClockwise()) {
        if (!isCounting) {
            if (result == rotary.clockwise()) {
                selectedRangeIndex++;
            } else {
                selectedRangeIndex--;
            }
            // จำกัดค่า Index
            selectedRangeIndex = constrain(selectedRangeIndex, 0, numRanges - 1);
            
            showStatus = false; 
            updateDisplay();
        }
    }

    // 2. จัดการการกดปุ่ม Encoder (Start/Stop Counting)
    handleStartStopButton();

    // 3. จัดการการนับ (เมื่อ isCounting เป็น true)
    if (isCounting) {
        int endVal = ranges[selectedRangeIndex][1];

        if (millis() - lastUpdateTime >= updateInterval) {
            currentCount++;
            lastUpdateTime = millis();

            if (currentCount > endVal) {
                isCounting = false;
                showTemporaryStatus("COUNTING FINISHED!"); // แสดงผลเมื่อนับเสร็จ
            }

            updateDisplay();
        }
    }
    
    // 4. จัดการการแสดงสถานะชั่วคราว
    if (showStatus && (millis() - statusDisplayStartTime > statusDisplayDuration)) {
        showStatus = false;
        updateDisplay(); // กลับไปแสดงผลตามสถานะหลัก
    }
}

// --- ฟังก์ชันจัดการปุ่ม Start/Stop (Pin 3) ---
void handleStartStopButton() {
    // ใช้ static ตัวแปรสำหรับการ Debounce
    static unsigned long lastButtonPressTime = 0;
    static int lastState = HIGH;
    const unsigned long debounceDelay = 200;

    // ทำงานเฉพาะจังหวะที่เริ่มกด กดค้างไว้จึงไม่สลับสถานะไปมา
    int state = digitalRead(START_STOP_BUTTON);
    bool pressed = (state == LOW && lastState == HIGH);
    lastState = state;

    if (pressed) {
        if (millis() - lastButtonPressTime > debounceDelay) {
            lastButtonPressTime = millis();
            
            if (!isCounting) {
                // เริ่มการนับ
                isCounting = true;
                currentCount = ranges[selectedRangeIndex][0] - 1; // ตั้งค่าให้เริ่มนับจากค่าเริ่มต้น - 1
                lastUpdateTime = millis(); 
                showTemporaryStatus("START Counting!");
            } else {
                // หยุดการนับ
                isCounting = false;
                showTemporaryStatus("STOPPED!");
            }
            // เรียก updateDisplay ทันทีเพื่ออัปเดตสถานะชั่วคราว
            // (Note: showTemporaryStatus() จะเรียก display อยู่แล้ว)
        }
    }
}

// --- ฟังก์ชันแสดงผลสถานะชั่วคราวบน OLED ---
void showTemporaryStatus(String message) {
    statusMessage = message;
    statusDisplayStartTime = millis();
    showStatus = true;
    
    display.clearDisplay();
    display.setCursor(0, 20); 
    display.setTextSize(2);
    display.println("STATUS:");
    display.setTextSize(1);
    display.println(statusMessage);
    display.display();
}

// --- ฟังก์ชันแสดงผลบน OLED (สถานะหลัก) ---
void updateDisplay() {
    if (showStatus) {
        return; 
    }

    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1); 

    int startVal = ranges[selectedRangeIndex][0];
    int endVal = ranges[selectedRangeIndex][1];

    if (!isCounting) {
        // หน้าจอเลือกช่วง
        display.println("<< SELECT RANGE >>");
        display.setTextSize(2);
        display.print(startVal);
        display.print(" - ");
        display.println(endVal);
        display.setTextSize(1);
        display.println("\n (Rotate to Change)");
        display.println(" (Press ENCODER to START)"); // เปลี่ยนข้อความแจ้งผู้ใช้
    } else {
        // หน้าจอแสดงการนับ
        display.println("--- COUNTING ---");
        display.setTextSize(2);
        display.print("RANGE: ");
        display.print(startVal);
        display.print("-");
        display.println(endVal);
        display.println(" ");
        display.print("COUNT: ");
        display.println(currentCount);
    }
    
    display.display();
}
