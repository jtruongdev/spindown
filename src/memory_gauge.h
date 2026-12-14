#pragma once
#include <lvgl.h>

// Digimon Card Game memory gauge, from github.com/jtruongdev/memory_gauge.
// Memory: negative = Player 1 (blue), positive = Player 2 (red).
static const int MEMORY_LIMIT = 10;

// Builds the gauge on `screen`, a full-screen object owned by the caller.
void memory_gauge_build(lv_obj_t *screen);

// Knob clicks: counter-clockwise toward Player 1, clockwise toward Player 2.
void memory_gauge_adjust(int delta);

// Memory back to 0 and the turn back to 1.
void memory_gauge_reset();
