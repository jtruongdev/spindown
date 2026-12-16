#pragma once
#include <lvgl.h>

// Magic: The Gathering rules and limits shared by the 1, 2 and 4 player modes.
static const int COMMANDER_LIFE = 40;   // 1 and 4 players
static const int STANDARD_LIFE = 20;    // 2 players
static const int LIFE_MAX = 999;        // three digits is all that fits
static const int COMMANDER_LETHAL = 21;  // commander damage from one player that knocks you out
static const int COMMANDER_MAX = 99;
static const int POISON_LETHAL = 10;
static const int POISON_MAX = 99;

// Player colours, shared so a player keeps theirs between modes.
static const lv_color_t COLOR_YELLOW = lv_color_hex(0xFFD23F);
static const lv_color_t COLOR_TEAL = lv_color_hex(0x2EC4B6);
static const lv_color_t COLOR_PURPLE = lv_color_hex(0x9B5DE5);
static const lv_color_t COLOR_PINK = lv_color_hex(0xFF6FB5);
