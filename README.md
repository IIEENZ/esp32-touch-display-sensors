# ESP32 Touch Display and Sensors

โค้ด Arduino สำหรับทดสอบจอสัมผัสและเซนเซอร์กับ ESP32

| โฟลเดอร์ | ทำอะไร | อุปกรณ์ |
|---|---|---|
| `Touch_Test` | ทดสอบจอและการสัมผัสด้วยตัวอย่างของ LVGL | จอ TFT 320x480, FT6236 |
| `Volume_GUI_Basic` | หน้าจอปรับ Volume และ Level สองแท็บ | จอ TFT 320x480, FT6236 |
| `Volume_GUI_Full` | เหมือน Basic แต่จำค่าไว้ใน Flash และมี Watchdog กันค้าง | จอ TFT 320x480, FT6236 |
| `Radar_LD2410` | ตรวจจับคนที่อยู่นิ่งและเคลื่อนไหว แสดงระยะทาง | เรดาร์ LD2410 |
| `OLED_Range_Counter` | เลือกช่วงตัวเลขด้วย Encoder แล้วนับ | OLED SH1106, EC11 |

## ขาที่ใช้

| โฟลเดอร์ | การต่อ |
|---|---|
| จอสัมผัสทั้ง 3 ตัว | FT6236 SDA 21, SCL 22 ส่วนขาจอ TFT ตั้งใน `User_Setup.h` ของ TFT_eSPI |
| `Radar_LD2410` | TX ของเรดาร์ต่อ GPIO 16, RX ของเรดาร์ต่อ GPIO 17 |
| `OLED_Range_Counter` | OLED SDA 8, SCL 9 / EC11 A 1, B 2, ปุ่ม 3 (เลขขานี้สำหรับบอร์ดอย่าง ESP32-S3 ถ้าใช้ ESP32 รุ่นแรกให้เปลี่ยนขา) |

## ไลบรารี

ติดตั้งผ่าน Library Manager: `lvgl` 9.x, `TFT_eSPI`, `FT6236`, `ld2410`, `Adafruit SH110X`, `Adafruit GFX`
และไลบรารี `Rotary` สำหรับ `OLED_Range_Counter`

- LVGL ต้องมีไฟล์ `lv_conf.h` และเปิด `LV_USE_TFT_ESPI`
- `Touch_Test` ต้องย้ายโฟลเดอร์ `examples` ของ lvgl เข้าไปไว้ใน `src`
- `Volume_GUI_Full` เขียนสำหรับ ESP32 Arduino Core 3.x
