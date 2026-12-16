#include "battery.h"
#include <Arduino.h>
#include <string.h>
#include "board_pins.h"

// The board's charge-status signal isn't documented as reaching the ESP32-S3, so charging is
// worked out from two things:
// - USB from a computer: the ESP32-S3 sees the host, so the battery is certainly charging.
// - The battery voltage: plugging in a charger lifts it by a step, and charging makes it climb.
// Readings are smoothed first: a single noisy reading must not look like a charger.

static const int ADC_SAMPLES = 64;          // ADC reads averaged into one reading
static const int WINDOW = 24;               // smoothed readings kept: 2 minutes at one per 5 s
static const float STEP_V = 0.08f;          // plugging in or out moves the voltage this much at once
static const float TREND_V = 0.08f;         // a steady rise or fall this big over the window
static const float CHARGER_ONLY_V = 4.25f;  // above any resting cell voltage
static const float DEFAULT_LIFT_V = 0.08f;  // charger's lift on the voltage, when no step was seen
static const float MAX_LIFT_V = 0.25f;

static float recent[3];  // the last three readings, for a median that drops single spikes
static int recent_count = 0;
static float window[WINDOW];  // smoothed readings since the last change of state, oldest first
static int window_count = 0;
static float smooth = 0;
static bool charging = false;
static bool usb_host = false;
static float lift = 0;  // how far charging lifts the voltage above the battery's own

static float read_volts() {
    uint32_t mv = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
    return (mv / (float)ADC_SAMPLES) * 2.0f / 1000.0f;  // the battery is read through a 1:2 divider
}

static float median3(float a, float b, float c) {
    return max(min(a, b), min(max(a, b), c));
}

static void push_window(float v) {
    if (window_count == WINDOW) {
        memmove(window, window + 1, (WINDOW - 1) * sizeof window[0]);
        window_count--;
    }
    window[window_count++] = v;
}

static void set_charging(bool c, float step) {
    if (c && !charging) lift = (step >= STEP_V) ? min(step, MAX_LIFT_V) : DEFAULT_LIFT_V;
    if (c != charging) Serial.printf("battery: %s (%.3f V, step %.3f V)\n", c ? "charging" : "not charging", smooth, step);
    charging = c;
    window_count = 0;  // trends are measured from the change
    push_window(smooth);
}

void battery_init() {
    analogReadResolution(12);
    float v = read_volts();
    for (float &r : recent) r = v;
    recent_count = 3;
    smooth = v;
    usb_host = Serial.isPlugged();
    set_charging(usb_host || v >= CHARGER_ONLY_V, 0);
}

void battery_update() {
    recent[0] = recent[1];
    recent[1] = recent[2];
    recent[2] = read_volts();
    smooth = median3(recent[0], recent[1], recent[2]);
    push_window(smooth);

    // Change over the last two readings (10 s): the median needs two readings to follow a step.
    float step = window_count >= 3 ? smooth - window[window_count - 3] : 0;
    float lo = smooth, hi = smooth;
    for (int i = 0; i < window_count; i++) {
        lo = min(lo, window[i]);
        hi = max(hi, window[i]);
    }

    bool was_usb = usb_host;
    usb_host = Serial.isPlugged();
    if (usb_host || smooth >= CHARGER_ONLY_V) {
        if (!charging) set_charging(true, step);
    } else if (was_usb) {
        set_charging(false, step);  // unplugged from the computer
    } else if (!charging && (step >= STEP_V || (window_count == WINDOW && smooth - lo >= TREND_V))) {
        set_charging(true, step);
    } else if (charging && (-step >= STEP_V || hi - smooth >= TREND_V)) {
        set_charging(false, step);
    }
}

bool battery_charging() {
    return charging;
}

// Approximate single-cell Li-ion discharge curve. While charging, the charger's lift is taken
// off first, so the percentage stays close to the battery's real charge.
int battery_percent() {
    static const float curve_v[] = {3.30f, 3.40f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int pct[]       = {0,     5,     10,    20,    35,    50,    65,    80,    90,    100};
    float v = charging ? smooth - lift : smooth;
    if (v <= curve_v[0]) return 0;
    for (int i = 1; i < 10; i++) {
        if (v <= curve_v[i]) {
            float t = (v - curve_v[i - 1]) / (curve_v[i] - curve_v[i - 1]);
            return pct[i - 1] + (int)(t * (pct[i] - pct[i - 1]));
        }
    }
    return 100;
}
