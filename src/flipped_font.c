#include "flipped_font.h"
#include <string.h>

// Rotating the text 180° about the centre of its box maps a glyph drawn at pen position p
// to the mirrored spot; drawing the reversed string with the metrics below puts every
// glyph exactly there. LVGL draws a glyph at
//     x = pen + ofs_x,  y = top + (line_height - base_line) - box_h - ofs_y
// so for a rotated glyph:
//     ofs_x' = adv - ofs_x - box_w
//     ofs_y' = line_height - 2 * base_line - box_h - ofs_y
// Kerning of the pair (a, b) belongs to `a` upright; reversed, that pair reads (b, a),
// so it is added to `b`, whose next letter is then `a`.

static uint8_t *s_buf;  // one rotated glyph at a time, as LVGL's own decompressing fonts do
static size_t s_buf_size;

static bool get_dsc(const lv_font_t *font, lv_font_glyph_dsc_t *out, uint32_t letter, uint32_t next) {
    const lv_font_t *base = (const lv_font_t *)font->dsc;
    if (!base->get_glyph_dsc(base, out, letter, 0)) return false;

    int adv = out->adv_w;
    out->ofs_x = adv - out->ofs_x - out->box_w;
    out->ofs_y = base->line_height - 2 * base->base_line - out->box_h - out->ofs_y;

    if (next) {
        lv_font_glyph_dsc_t pair, single;
        if (base->get_glyph_dsc(base, &pair, next, letter) && base->get_glyph_dsc(base, &single, next, 0)) {
            adv += (int)pair.adv_w - (int)single.adv_w;
            out->adv_w = adv < 0 ? 0 : adv;
        }
    }
    return true;
}

static const uint8_t *get_bitmap(const lv_font_t *font, uint32_t letter) {
    const lv_font_t *base = (const lv_font_t *)font->dsc;
    lv_font_glyph_dsc_t g;
    if (!base->get_glyph_dsc(base, &g, letter, 0)) return NULL;
    const uint8_t *src = base->get_glyph_bitmap(base, letter);
    if (!src) return NULL;

    uint32_t bpp = g.bpp == 3 ? 4 : g.bpp;  // LVGL draws 3 bpp glyphs as 4 bpp
    uint32_t n = (uint32_t)g.box_w * g.box_h;
    size_t bytes = (n * bpp + 7) / 8;
    if (bytes > s_buf_size) {
        uint8_t *b = lv_mem_realloc(s_buf, bytes);
        if (!b) return NULL;
        s_buf = b;
        s_buf_size = bytes;
    }
    memset(s_buf, 0, bytes);

    // Pixels are packed row after row, most significant bits first. Rotating 180° is
    // reading them back to front.
    uint32_t mask = (1u << bpp) - 1;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t sbit = (n - 1 - i) * bpp;
        uint32_t v = (src[sbit >> 3] >> (8 - bpp - (sbit & 7))) & mask;
        uint32_t dbit = i * bpp;
        s_buf[dbit >> 3] |= v << (8 - bpp - (dbit & 7));
    }
    return s_buf;
}

void flipped_font_init(lv_font_t *out, const lv_font_t *base) {
    memset(out, 0, sizeof(*out));
    out->get_glyph_dsc = get_dsc;
    out->get_glyph_bitmap = get_bitmap;
    out->line_height = base->line_height;
    out->base_line = base->base_line;
    out->subpx = LV_FONT_SUBPX_NONE;
    out->dsc = base;
}

static void reverse_bytes(char *a, char *b) {  // [a, b)
    for (; a + 1 < b; a++, b--) {
        char t = *a;
        *a = b[-1];
        b[-1] = t;
    }
}

void flipped_font_reverse(char *text) {
    // Reverse each multi-byte character's bytes, then the whole string: the characters end
    // up in reverse order with their bytes back in the right order.
    char *end = text + strlen(text);
    for (char *p = text; p < end;) {
        char *q = p + 1;
        while (q < end && ((unsigned char)*q & 0xC0) == 0x80) q++;
        reverse_bytes(p, q);
        p = q;
    }
    reverse_bytes(text, end);
}
