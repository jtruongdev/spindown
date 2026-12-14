#pragma once
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DISPLAY_H_RES 360
#define DISPLAY_V_RES 360

// Initializes the panel and LVGL, and registers the display.
lv_disp_t *display_init(void);

#ifdef __cplusplus
}
#endif
