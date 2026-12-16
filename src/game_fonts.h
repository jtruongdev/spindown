#pragma once
#include <lvgl.h>

// Digit fonts (Montserrat Bold) and their upside-down copies, for players who sit across the
// table and read the screen the other way up.

LV_FONT_DECLARE(font_memory_150);  // up to two digits on a full or half screen
LV_FONT_DECLARE(font_life_75);
LV_FONT_DECLARE(font_life_54);
LV_FONT_DECLARE(font_life_42);
LV_FONT_DECLARE(font_life_30);
LV_FONT_DECLARE(font_drop_20);     // the poison drop; everything else falls back to Montserrat 20
#define POISON_DROP "\xEE\x80\x80"  // U+E000 in font_drop_20

extern lv_font_t flipped_150, flipped_75, flipped_54, flipped_42, flipped_30, flipped_20, flipped_drop;

// Call once before building any screen.
void game_fonts_init();

// The upside-down copy of `font` when `flipped`, otherwise `font` itself.
const lv_font_t *game_font(const lv_font_t *font, bool flipped);

// Sets a label's text, reversed for a reader on the other side of the table. Set the label's
// font with game_font first.
void set_text(lv_obj_t *label, bool flipped, const char *fmt, int value);
