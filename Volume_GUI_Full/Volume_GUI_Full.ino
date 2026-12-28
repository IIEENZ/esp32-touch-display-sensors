#include <TFT_eSPI.h>
#include <FT6236.h>
#include <Wire.h>
#include <esp_task_wdt.h>
#include "gui_manager.h"

FT6236 ts = FT6236();

#define TOUCH_SDA 21
#define TOUCH_SCL 22
#define TFT_HOR_RES 320
#define TFT_VER_RES 480
#define DRAW_BUF_SIZE (TFT_HOR_RES * TFT_VER_RES / 10 * (LV_COLOR_DEPTH / 8))
static uint8_t draw_buf_1[DRAW_BUF_SIZE]; 

void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
    if (ts.touched()) {
        TS_Point p = ts.getPoint();
        data->point.x = p.x; 
        data->point.y = p.y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void setup() {
    Serial.begin(115200);
    lv_init();

    // ตั้งค่า Watchdog (กันเครื่องค้าง) สำหรับ ESP32 Core 3.0+
    esp_task_wdt_config_t wdt_config = {
        .timeout_ms = 5000, 
        .idle_core_mask = 0, 
        .trigger_panic = true 
    };
    // Core 3.x เปิด Watchdog ไว้ให้แล้ว ถ้า init ซ้ำจะล้มเหลว จึงตั้งค่าใหม่แทน
    if (esp_task_wdt_reconfigure(&wdt_config) != ESP_OK) {
        esp_task_wdt_init(&wdt_config);
    }
    esp_task_wdt_add(NULL); 

    lv_tft_espi_create(TFT_HOR_RES, TFT_VER_RES, draw_buf_1, sizeof(draw_buf_1));
    Wire.begin(TOUCH_SDA, TOUCH_SCL);
    if (!ts.begin(40)) {
        Serial.println("FT6236 touch controller not found");
    }

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    gui_init();
}

void loop() {
    esp_task_wdt_reset(); // ป้อนอาหาร Watchdog
    static uint32_t last_tick = 0;
    if (millis() - last_tick > 5) {
        lv_tick_inc(millis() - last_tick);
        last_tick = millis();
    }
    lv_task_handler();
    gui_save_if_changed();
    delay(5);
}
