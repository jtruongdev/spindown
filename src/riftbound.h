#pragma once
#include <lvgl.h>

// Riftbound 1v1 points: the first player to the victory score wins.
static const int RIFT_VICTORY = 8;
static const int RIFT_MAX = 20;

// Builds the counter on `screen`, a full-screen object owned by the caller.
void riftbound_build(lv_obj_t *screen);

// Knob clicks for the selected player.
void riftbound_adjust(int delta);

// Both players back to 0.
void riftbound_reset();

// Clears the selection (when the menu opens or the game is left).
void riftbound_deselect();
