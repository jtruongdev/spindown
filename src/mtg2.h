#pragma once
#include <lvgl.h>

// Magic, two players (1v1, 20 life): half the screen each, the top half upside down.

void mtg2_build(lv_obj_t *screen);

// Knob clicks: the selected player's life, or their poison in the poison view.
void mtg2_adjust(int delta);

void mtg2_new_game();
void mtg2_deselect();

void mtg2_show_poison();
bool mtg2_in_subview();
void mtg2_back();

// Opens the life history screen.
void mtg2_show_history();
