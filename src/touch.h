#pragma once
#include <lvgl.h>

void touch_init();
void touch_register(lv_disp_t *disp, uint32_t long_press_ms);
