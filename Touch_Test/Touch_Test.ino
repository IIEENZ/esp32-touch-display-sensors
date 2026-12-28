#include <lvgl.h>
#include <TFT_eSPI.h>
#include <FT6236.h>
#include <Wire.h>
#include <examples/lv_examples.h>

#define SDA_FT6236 21
#define SCL_FT6236 22
FT6236 ts = FT6236();

#define TFT_HOR_RES 320
#define TFT_VER_RES 480

void *draw_buf_1;
static lv_display_t *disp;
#define DRAW_BUF_SIZE (TFT_HOR_RES * TFT_VER_RES / 10 * (LV_COLOR_DEPTH / 8))

void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
    // บังคับความเร็ว I2C ใหม่ทุกครั้ง เผื่อ TFT_eSPI ไปเปลี่ยนมัน
    Wire.setClock(100000); 
    
    if (ts.touched()) {
        TS_Point p = ts.getPoint();
        
        // ลองสลับแกนให้ตรงกับหน้าจอ (320x480)
        // ถ้ากดแล้วตำแหน่งไม่ตรง ให้มาแก้ที่ 2 บรรทัดนี้
        data->point.x = p.x; 
        data->point.y = p.y;

        data->state = LV_INDEV_STATE_PRESSED;
        Serial.printf("Touch Detected! X:%d, Y:%d\n", data->point.x, data->point.y);
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("Starting...");

    // 1. เริ่ม LVGL ก่อน
    lv_init();

    // 2. เริ่มจอ (TFT_eSPI)
    draw_buf_1 = heap_caps_malloc(DRAW_BUF_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (draw_buf_1 == NULL) {
      Serial.println("Not enough memory for the draw buffer");
      while (true) delay(1000);
    }
    disp = lv_tft_espi_create(TFT_HOR_RES, TFT_VER_RES, draw_buf_1, DRAW_BUF_SIZE);

    // 3. เริ่ม I2C และ Touch (ทำหลังเริ่มจอ เพื่อป้องกันจอไปทับคำสั่ง I2C)
    Wire.begin(SDA_FT6236, SCL_FT6236, 100000); 
    if (!ts.begin(40)) {
        Serial.println("FT6236 Touch Screen Error!");
    } else {
        Serial.println("FT6236 Touch Screen Ready!");
    }

    // 4. ตั้งค่า Input Device
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    // 5. รันตัวอย่างปุ่มกด
    lv_example_observer_4();
}

void loop() {
    static uint32_t last_tick = 0;
    if (millis() - last_tick > 5) {
        lv_tick_inc(millis() - last_tick);
        last_tick = millis();
    }
    lv_task_handler();
    delay(5);
}
