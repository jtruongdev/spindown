#pragma once
#include <lvgl.h>

// Extra counters opened from the menu, each on its own screen.
enum Tool { TOOL_NONE, TOOL_MANA, TOOL_SCUTE, TOOL_TOKENS, TOOL_MEMORY, TOOL_RIFTBOUND };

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

// Sets every Magic tool's counts back to 0 (new game). The Digimon and Riftbound counters
// are for other games, so they keep their state.
void tools_ui_reset_all();

// Sets the Digimon and Riftbound counters back to the start (their own new game).
void tools_ui_reset_other_games();

// True for the tools opened from the Other page.
bool tools_ui_is_other_game(Tool tool);
