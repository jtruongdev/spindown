#pragma once
#include <lvgl.h>

// Magic, four players around the table (Commander): one quarter of the screen each.

void mtg4_build(lv_obj_t *screen);

// Knob clicks: changes the selected quarter's number: life, poison in the poison view, or in
// the commander view the commander damage taken from that player (which also changes life).
void mtg4_adjust(int delta);

void mtg4_new_game();

// Ends any selection and change indicator (when the menu opens or the mode is left).
void mtg4_deselect();

// The poison view; mtg4_back returns to life totals from it and from a commander view.
void mtg4_show_poison();
bool mtg4_in_subview();
void mtg4_back();
