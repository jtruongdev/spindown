#include "game_fonts.h"
#include <stdio.h>
#include "flipped_font.h"

lv_font_t flipped_150, flipped_75, flipped_54, flipped_42, flipped_30, flipped_20, flipped_drop;

void game_fonts_init() {
    flipped_font_init(&flipped_150, &font_memory_150);
    flipped_font_init(&flipped_75, &font_life_75);
    flipped_font_init(&flipped_54, &font_life_54);
    flipped_font_init(&flipped_42, &font_life_42);
    flipped_font_init(&flipped_30, &font_life_30);
    flipped_font_init(&flipped_20, &lv_font_montserrat_20);
    flipped_font_init(&flipped_drop, &font_drop_20);
    flipped_drop.fallback = &flipped_20;
}

const lv_font_t *game_font(const lv_font_t *font, bool flipped) {
    if (!flipped) return font;
    if (font == &font_memory_150) return &flipped_150;
    if (font == &font_life_75) return &flipped_75;
    if (font == &font_life_54) return &flipped_54;
    if (font == &font_life_42) return &flipped_42;
    if (font == &font_life_30) return &flipped_30;
    if (font == &font_drop_20) return &flipped_drop;
    return &flipped_20;  // Montserrat 20
}

void set_text(lv_obj_t *label, bool flipped, const char *fmt, int value) {
    char buf[16];
    snprintf(buf, sizeof buf, fmt, value);
    if (flipped) flipped_font_reverse(buf);
    lv_label_set_text(label, buf);
}
