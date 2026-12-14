#pragma once
#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Makes `out` an upside-down (rotated 180°) copy of `base`, drawn pixel for pixel with no
// image transform. Text set in it must be reversed (see flipped_font_reverse) so it reads
// correctly for someone sitting on the other side of the screen. `out` must stay alive as
// long as it is in use. `base`'s own fallback is not followed: give `out` a flipped
// fallback of its own instead (out->fallback = &flipped_copy_of_that_font).
void flipped_font_init(lv_font_t *out, const lv_font_t *base);

// Reverses a UTF-8 string in place, character by character.
void flipped_font_reverse(char *text);

#ifdef __cplusplus
}
#endif
