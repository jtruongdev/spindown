#pragma once
#include <lvgl.h>

// Extra counters opened from the menu, each on its own screen.
enum Tool { TOOL_NONE, TOOL_MANA, TOOL_SCUTE, TOOL_TOKENS };

// Creates the (hidden) tool screens on `parent`. Call before creating anything that must
// stay on top of them, such as the centre button.
void tools_ui_init(lv_obj_t *parent);

void tools_ui_open(Tool tool);
void tools_ui_close();
Tool tools_ui_current();

// Knob clicks for the open tool.
void tools_ui_adjust(int delta);

// Sets the open tool's counts back to 0.
void tools_ui_reset();

// Sets every tool's counts back to 0 (a new game of Magic).
void tools_ui_reset_all();
