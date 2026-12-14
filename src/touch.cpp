#include "touch.h"
#include <Arduino.h>
#include <Wire.h>
#include "board_pins.h"
#include "lcd/display.h"

static bool cst816_read(uint16_t *x, uint16_t *y) {
    uint8_t d[7];
    Wire.beginTransmission(CST816_ADDR);
    Wire.write(0x00);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)CST816_ADDR, (uint8_t)7) != 7) return false;
    for (int i = 0; i < 7; i++) d[i] = Wire.read();
    if (d[2] == 0) return false;
    *x = ((d[3] & 0x0F) << 8) | d[4];
    *y = ((d[5] & 0x0F) << 8) | d[6];
    return true;
}

static void read_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
    uint16_t x, y;
    if (cst816_read(&x, &y)) {
        data->point.x = min<uint16_t>(x, DISPLAY_H_RES - 1);
        data->point.y = min<uint16_t>(y, DISPLAY_V_RES - 1);
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void touch_init() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 300000);
    Wire.beginTransmission(CST816_ADDR);
    Wire.write(0x00);
    Wire.write(0x00);
    Wire.endTransmission();
}

void touch_register(lv_disp_t *disp) {
    static lv_indev_drv_t drv;
    lv_indev_drv_init(&drv);
    drv.type = LV_INDEV_TYPE_POINTER;
    drv.disp = disp;
    drv.read_cb = read_cb;
    lv_indev_drv_register(&drv);
}
