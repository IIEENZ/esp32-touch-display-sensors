#include <lvgl.h>
#include <TFT_eSPI.h>
#include <FT6236.h>
#include <Wire.h>
#include "gui_manager.h"

#define TOUCH_SDA 21
#define TOUCH_SCL 22

FT6236 ts = FT6236();

#define TFT_HOR_RES 320
#define TFT_VER_RES 480

/*LVGL draw into this buffer, 1/10 screen size usually works well. The size is in bytes*/
void *draw_buf_1;

static lv_display_t *disp;

#define DRAW_BUF_SIZE (TFT_HOR_RES * TFT_VER_RES / 10 * (LV_COLOR_DEPTH / 8))

void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
  Wire.setClock(100000);
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    
    // ลองส่งค่าตรงๆ แบบที่โค้ดตัวอย่างทำได้
    data->point.x = p.x; 
    data->point.y = p.y;
    
    data->state = LV_INDEV_STATE_PRESSED;
    Serial.printf("LVGL Touch -> X: %d, Y: %d\n", p.x, p.y);
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}
void setup() {
  Serial.begin(115200);


  lv_init();

  draw_buf_1 = heap_caps_malloc(DRAW_BUF_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (draw_buf_1 == NULL) {
    Serial.println("Not enough memory for the draw buffer");
    while (true) delay(1000);
  }
  disp = lv_tft_espi_create(TFT_HOR_RES, TFT_VER_RES, draw_buf_1, DRAW_BUF_SIZE);

  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  if (!ts.begin(40)) {
    Serial.println("Unable to start the capacitive touch Screen.");
  } else {
    Serial.println("Touch Started!");
  }

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER); /*Touchpad should have POINTER type*/
  lv_indev_set_read_cb(indev, my_touchpad_read);

  String LVGL_Arduino = "Hello Arduino!\n";
  LVGL_Arduino += String('V') + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();
  Serial.println(LVGL_Arduino);

  gui_init();
}

void loop() {
  // ส่งค่า Tick ให้ LVGL ทุกๆ 5ms
  static uint32_t last_tick = 0;
  if (millis() - last_tick > 5) {
    lv_tick_inc(millis() - last_tick);
    last_tick = millis();
  }

  // ให้ LVGL ทำงาน
  lv_task_handler();
  
  delay(5); // พักการทำงานสั้นๆ
}
