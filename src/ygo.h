#pragma once
#include <lvgl.h>

// Yu-Gi-Oh!, two players: Life Points, half the screen each, the top half upside down.
static const int YGO_START_LP = 8000;
static const int YGO_MAX_LP = 99999;
static const int YGO_SMALL_STEP = 100;   // LP per knob click
static const int YGO_BIG_STEP = 1000;    // after tapping the Step button

void ygo_build(lv_obj_t *screen);

// Knob clicks: the selected player's LP, by the current step per click.
void ygo_adjust(int delta);

void ygo_new_game();
void ygo_deselect();

// Opens the LP history screen.
void ygo_show_history();
