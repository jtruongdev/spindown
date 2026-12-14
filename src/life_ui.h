#pragma once

// Four players around a table, one per quarter of the screen.
static const int PLAYER_COUNT = 4;
static const int STARTING_LIFE = 40;
static const int LIFE_MAX = 999;  // three digits is all that fits in a quarter
static const int COMMANDER_LETHAL = 21;  // commander damage from one player that knocks you out
static const int COMMANDER_MAX = 99;
static const int POISON_LETHAL = 10;
static const int POISON_MAX = 99;

void life_ui_init();

// Knob clicks: changes the selected quarter's number: life, poison in the poison view, or in
// the commander view the commander damage taken from that player (which also changes life).
// Does nothing with no quarter selected or while the menu is open.
void life_ui_adjust(int delta);
