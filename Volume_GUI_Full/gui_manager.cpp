#include <Arduino.h>
#include <Preferences.h>
#include "gui_manager.h"

lv_subject_t current_tab_subject;
lv_subject_t volume_subject;
lv_subject_t level_subject;
Preferences prefs;

/* เลื่อนสไลเดอร์หนึ่งครั้งค่าเปลี่ยนหลายสิบรอบ ถ้าเขียน Flash ทุกรอบจะทำให้ Flash เสื่อมเร็ว
   จึงจำเวลาที่ค่าเปลี่ยนล่าสุด แล้วค่อยบันทึกทีเดียวเมื่อหยุดปรับ */
static const uint32_t SAVE_DELAY_MS = 1000;
static bool save_pending = false;
static uint32_t last_change_ms = 0;

static void mark_changed(void) {
    save_pending = true;
    last_change_ms = millis();
}

static void volume_observer_cb(lv_observer_t * observer, lv_subject_t * subject) {
    // TODO: เชื่อมกับลำโพงจริงตรงนี้ ใช้ค่า lv_subject_get_int(subject)
    mark_changed();
}

static void level_observer_cb(lv_observer_t * observer, lv_subject_t * subject) {
    mark_changed();
}

void gui_save_if_changed(void) {
    if (!save_pending || millis() - last_change_ms < SAVE_DELAY_MS) return;
    save_pending = false;
    int vol = lv_subject_get_int(&volume_subject);
    int lvl = lv_subject_get_int(&level_subject);
    if (prefs.getInt("last_vol", 0) != vol) prefs.putInt("last_vol", vol);
    if (prefs.getInt("last_lvl", 0) != lvl) prefs.putInt("last_lvl", lvl);
    Serial.printf("[SAVE] Volume: %d | Level: %d\n", vol, lvl);
}

static void cont_observer_cb(lv_observer_t * obs, lv_subject_t * sub);
static void btn_create(lv_obj_t * parent, const char * text, uint32_t index);
static void indicator_cb(lv_observer_t * obs, lv_subject_t * sub);
static void secret_reset_cb(lv_event_t * e);

void gui_init(void) {
    prefs.begin("app_data", false);
    
    // โหลดค่าล่าสุด ถ้าเปิดครั้งแรกให้เริ่มที่ 0
    int32_t v = prefs.getInt("last_vol", 0);
    int32_t l = prefs.getInt("last_lvl", 0);

    lv_subject_init_int(&current_tab_subject, 0);
    lv_subject_init_int(&volume_subject, v);
    lv_subject_init_int(&level_subject, l);

    lv_subject_add_observer(&volume_subject, volume_observer_cb, NULL);
    lv_subject_add_observer(&level_subject, level_observer_cb, NULL);
    save_pending = false; // observer ถูกเรียกทันทีตอนผูก ยังไม่มีอะไรเปลี่ยน

    lv_obj_t * main_cont = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(main_cont);
    lv_obj_set_size(main_cont, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_flow(main_cont, LV_FLEX_FLOW_COLUMN);

    lv_obj_t * cont = lv_obj_create(main_cont);
    lv_obj_remove_style_all(cont);
    lv_obj_set_flex_grow(cont, 1);
    lv_obj_set_width(cont, lv_pct(100));
    lv_obj_set_style_pad_all(cont, 20, 0);
    lv_subject_add_observer_obj(&current_tab_subject, cont_observer_cb, cont, NULL);

    lv_obj_t * footer = lv_obj_create(main_cont);
    lv_obj_set_size(footer, lv_pct(100), 70);
    lv_obj_set_flex_flow(footer, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_bg_color(footer, lv_color_hex(0xf0f0f0), 0);
    
    btn_create(footer, "Volume", 0);
    btn_create(footer, "Levels", 1);

    lv_obj_t * indicator = lv_obj_create(footer);
    lv_obj_set_size(indicator, 160, 4);
    lv_obj_set_style_bg_color(indicator, lv_palette_main(LV_PALETTE_BLUE), 0);
    lv_obj_add_flag(indicator, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(indicator, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_subject_add_observer_obj(&current_tab_subject, indicator_cb, indicator, NULL);

    lv_subject_notify(&current_tab_subject);
}

static void secret_reset_cb(lv_event_t * e) {
    if(lv_event_get_code(e) == LV_EVENT_LONG_PRESSED) {
        Serial.println("Secret Reset! Rebooting...");
        prefs.end();
        ESP.restart();
    }
}

static void cont_observer_cb(lv_observer_t * observer, lv_subject_t * subject) {
    lv_obj_t * cont = (lv_obj_t *) lv_observer_get_target(observer);
    int32_t tab_idx = lv_subject_get_int(subject);
    lv_obj_clean(cont);

    // แสดงค่าล่าสุดใน Serial ทันทีที่เปลี่ยนหน้า
    Serial.printf("\n--- Switch to Tab %d ---\n", (int)tab_idx);
    Serial.printf("Latest Data -> Vol: %d | Level: %d\n", 
                  (int)lv_subject_get_int(&volume_subject),
                  (int)lv_subject_get_int(&level_subject));

    if(tab_idx == 0) { 
        lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_gap(cont, 15, 0);

        lv_obj_t * l = lv_label_create(cont);
        lv_label_set_text(l, "Volume");
        lv_obj_add_flag(l, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(l, secret_reset_cb, LV_EVENT_LONG_PRESSED, NULL);

        lv_obj_t * s = lv_slider_create(cont);
        lv_obj_set_flex_grow(s, 1);
        lv_slider_bind_value(s, &volume_subject);

        lv_obj_t * v = lv_label_create(cont);
        lv_label_bind_text(v, &volume_subject, "%d");
    } 
    else { 
        lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_gap(cont, 20, 0);

        lv_obj_t * l = lv_label_create(cont);
        lv_label_set_text(l, "Levels");
        lv_obj_add_flag(l, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(l, secret_reset_cb, LV_EVENT_LONG_PRESSED, NULL);

        lv_obj_t * s = lv_slider_create(cont);
        lv_obj_set_size(s, 35, 250);
        lv_slider_bind_value(s, &level_subject);

        lv_obj_t * v = lv_label_create(cont);
        lv_label_bind_text(v, &level_subject, "%d %%");
    }
}

static void btn_create(lv_obj_t * parent, const char * text, uint32_t index) {
    lv_obj_t * btn = lv_button_create(parent);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, lv_pct(100));
    lv_obj_set_style_radius(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xffffff), 0);
    lv_obj_add_event_cb(btn, [](lv_event_t * e){
        uintptr_t idx = (uintptr_t)lv_event_get_user_data(e);
        lv_subject_set_int(&current_tab_subject, (int32_t)idx);
    }, LV_EVENT_CLICKED, (void*)(uintptr_t)index);
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_center(label);
}

static void indicator_cb(lv_observer_t * observer, lv_subject_t * subject) {
    lv_obj_t * indicator = (lv_obj_t *) lv_observer_get_target(observer);
    int32_t cur_v = lv_subject_get_int(subject);
    lv_obj_t * btn_act = lv_obj_get_child(lv_obj_get_parent(indicator), cur_v);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, indicator);
    lv_anim_set_duration(&a, 250);
    lv_anim_set_exec_cb(&a, [](void * var, int32_t v){ lv_obj_set_x((lv_obj_t *)var, v); });
    lv_anim_set_values(&a, lv_obj_get_x(indicator), lv_obj_get_x(btn_act));
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}
