#ifndef GUI_MANAGER_H
#define GUI_MANAGER_H

#include <lvgl.h>

extern lv_subject_t current_tab_subject;
extern lv_subject_t volume_subject;
extern lv_subject_t level_subject;

void gui_init(void);

/* เรียกใน loop(): บันทึกค่าลง Flash หลังหยุดปรับ 1 วินาที */
void gui_save_if_changed(void);

#endif
