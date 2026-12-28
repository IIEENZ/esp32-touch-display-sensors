#ifndef GUI_MANAGER_H
#define GUI_MANAGER_H

#include <lvgl.h>

/* ประกาศ Subjects เพื่อให้ไฟล์อื่นเข้าถึงค่าได้ */
extern lv_subject_t current_tab_subject;
extern lv_subject_t volume_subject;
extern lv_subject_t level_subject;

/* ฟังก์ชันเริ่มต้น UI */
void gui_init(void);

#endif