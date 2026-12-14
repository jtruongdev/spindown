#include <Arduino.h>
#include <lvgl.h>
#include "board_pins.h"
#include "lcd/display.h"
#include "touch.h"
#include "knob.h"
#include "battery.h"
#include "life_ui.h"

// Set to -1 to reverse the knob direction.
static const int KNOB_DIRECTION = +1;

void setup() {
    Serial.begin(115200);

    ledcAttach(PIN_LCD_BL, 50000, 8);
    ledcWrite(PIN_LCD_BL, 0);

    touch_init();
    knob_init();
    battery_init();

    lv_disp_t *disp = display_init();
    lv_log_register_print_cb([](const char *msg) { Serial.print(msg); });
    touch_register(disp);

    life_ui_init();
    lv_timer_handler();
    ledcWrite(PIN_LCD_BL, 255);
}

void loop() {
    int32_t steps = knob_take_steps();
    if (steps) life_ui_adjust(KNOB_DIRECTION * steps);
    lv_timer_handler();
    delay(5);
}
