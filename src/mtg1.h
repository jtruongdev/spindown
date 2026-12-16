#pragma once
#include <lvgl.h>

// Magic, one player (Commander, 40 life): your own life, with tiles under it for the commander
// damage taken from each of four commanders (yours included) and, once added, poison.

void mtg1_build(lv_obj_t *screen);

// Knob clicks: life, or the selected tile (commander damage, which also changes life, or poison).
void mtg1_adjust(int delta);

void mtg1_new_game();
void mtg1_deselect();

// Shows the poison tile and selects it, so the knob adds poison.
void mtg1_show_poison();

// Opens the life history screen.
void mtg1_show_history();
