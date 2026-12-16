// LVGL 8.4 configuration. Unset options use LVGL's defaults (see lv_conf_template.h).
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH          16
#define LV_COLOR_16_SWAP        1
#define LV_COLOR_SCREEN_TRANSP  0

#define LV_MEM_CUSTOM           0
#define LV_MEM_SIZE             (128U * 1024U)  /* peak is about 99 KB, with the 60-row life history open */

#define LV_TICK_CUSTOM               1
#define LV_TICK_CUSTOM_INCLUDE       "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

#define LV_DISP_DEF_REFR_PERIOD  16
#define LV_INDEV_DEF_READ_PERIOD 20

#define LV_USE_LOG     1
#define LV_LOG_LEVEL   LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF  0

#define LV_FONT_MONTSERRAT_14  1
#define LV_FONT_MONTSERRAT_20  1
#define LV_FONT_DEFAULT        &lv_font_montserrat_14

#endif
