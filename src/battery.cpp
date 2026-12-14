#include "battery.h"
#include <Arduino.h>
#include "board_pins.h"

// Charging is inferred from the battery voltage: the board's charge-status
// signal isn't documented as reaching the ESP32-S3.
static const float CHARGE_JUMP_V = 0.06f;   // step between samples when plugging in/out
static const float CHARGE_TREND_V = 0.04f;  // slow rise/fall that flips the state
static const float CHARGER_ONLY_V = 4.25f;  // above any resting cell voltage

static float volts = 0;
static bool charging = false;
static float trend_min, trend_max;  // since the last state change

static float read_volts() {
    uint32_t mv = 0;
    for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
    return (mv / 16) * 2.0f / 1000.0f;
}

static void set_charging(bool c, float v) {
    charging = c;
    trend_min = trend_max = v;
}

void battery_init() {
    analogReadResolution(12);
    volts = read_volts();
    set_charging(volts >= CHARGER_ONLY_V, volts);
}

void battery_update() {
    float last = volts;
    volts = read_volts();
    trend_min = min(trend_min, volts);
    trend_max = max(trend_max, volts);

    if (volts >= CHARGER_ONLY_V || volts - last >= CHARGE_JUMP_V) {
        if (!charging) set_charging(true, volts);
    } else if (last - volts >= CHARGE_JUMP_V) {
        if (charging) set_charging(false, volts);
    } else if (!charging && volts - trend_min >= CHARGE_TREND_V) {
        set_charging(true, volts);
    } else if (charging && trend_max - volts >= CHARGE_TREND_V) {
        set_charging(false, volts);
    }
}

bool battery_charging() {
    return charging;
}

// Approximate single-cell Li-ion discharge curve.
int battery_percent() {
    static const float curve_v[] = {3.30f, 3.40f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int pct[]       = {0,     5,     10,    20,    35,    50,    65,    80,    90,    100};
    float v = volts;
    if (v <= curve_v[0]) return 0;
    for (int i = 1; i < 10; i++) {
        if (v <= curve_v[i]) {
            float t = (v - curve_v[i - 1]) / (curve_v[i] - curve_v[i - 1]);
            return pct[i - 1] + (int)(t * (pct[i] - pct[i - 1]));
        }
    }
    return 100;
}
