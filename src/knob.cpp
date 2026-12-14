#include "knob.h"
#include <Arduino.h>
#include "board_pins.h"

// The knob pulses line A when turned one way and line B the other way.
// Both lines are polled every 3 ms; a debounced rising edge counts as one click.

struct KnobLine {
    uint8_t pin;
    int8_t dir;
    uint8_t prev;
    uint8_t low_ticks;
};

static KnobLine lines[2] = {{PIN_KNOB_A, +1, 1, 0}, {PIN_KNOB_B, -1, 1, 0}};
static volatile int32_t steps = 0;
static int32_t taken = 0;

static void poll(void *) {
    for (auto &l : lines) {
        uint8_t lvl = digitalRead(l.pin);
        if (lvl == 0) {
            l.low_ticks = (lvl != l.prev) ? 0 : l.low_ticks + 1;
        } else {
            if (lvl != l.prev && ++l.low_ticks >= 2) steps += l.dir;
            l.low_ticks = 0;
        }
        l.prev = lvl;
    }
}

void knob_init() {
    for (auto &l : lines) {
        pinMode(l.pin, INPUT_PULLUP);
        l.prev = digitalRead(l.pin);
    }
    const esp_timer_create_args_t args = {.callback = poll, .name = "knob"};
    esp_timer_handle_t timer;
    esp_timer_create(&args, &timer);
    esp_timer_start_periodic(timer, 3000);
}

int32_t knob_take_steps() {
    int32_t now = steps;
    int32_t delta = now - taken;
    taken = now;
    return delta;
}
