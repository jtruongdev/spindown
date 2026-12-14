#pragma once
#include <stdint.h>

void knob_init();

// Clicks since the last call: positive = clockwise.
int32_t knob_take_steps();
