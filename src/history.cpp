#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui_common.h"

static const lv_coord_t LIST_W = 248;
static const lv_coord_t LIST_H = 232;
static const lv_coord_t LIST_Y = 16;     // list centre below the screen centre
static const lv_coord_t ROW_H = 30;
static const lv_coord_t COLUMN_GAP = 34;  // each column stops this far from the centre, clear of the centre button

void history_clear(History &h) {
    h.count = 0;
    h.open = false;
}

void history_add(History &h, int player, int change, int total) {
    if (change == 0) return;
    if (h.open && h.count > 0 && h.entries[h.count - 1].player == player) {
        HistoryEntry &e = h.entries[h.count - 1];
        e.change += change;
        e.total = total;
        if (e.change == 0) {  // turned back to where it started: nothing happened
            h.count--;
            h.open = false;
        }
        return;
    }
    if (h.count == HISTORY_MAX) {
        memmove(h.entries, h.entries + 1, (HISTORY_MAX - 1) * sizeof h.entries[0]);
        h.count--;
    }
    h.entries[h.count++] = {(int8_t)player, (int32_t)change, (int32_t)total};
    h.open = true;
}

void history_close(History &h) {
    h.open = false;
}

static lv_obj_t *screen;
static lv_obj_t *list;
static lv_obj_t *headers[2];
static lv_obj_t *empty_label;
static int rows;

void history_screen_build(lv_obj_t *parent) {
    screen = make_screen(parent);
    make_title(screen, "LIFE HISTORY", -142);

    for (int i = 0; i < 2; i++) {
        headers[i] = make_label(screen, &lv_font_montserrat_14, lv_color_white());
        lv_obj_set_style_text_letter_space(headers[i], 1, 0);
        lv_label_set_text(headers[i], i == 0 ? "P1" : "P2");
        lv_obj_align(headers[i], LV_ALIGN_CENTER, i == 0 ? -64 : 64, -118);
    }

    list = make_box(screen);
    lv_obj_set_size(list, LIST_W, LIST_H);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, LIST_Y);
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);

    empty_label = make_label(screen, &lv_font_montserrat_20, COLOR_DIM);
    lv_label_set_text(empty_label, "No life changes yet");
    lv_obj_align(empty_label, LV_ALIGN_CENTER, 0, -60);
}

static void hex(char *out, lv_color_t c) {
    uint32_t v = lv_color_to32(c);
    snprintf(out, 7, "%02X%02X%02X", (unsigned)((v >> 16) & 0xFF), (unsigned)((v >> 8) & 0xFF), (unsigned)(v & 0xFF));
}

// Left of the centre button, its right edge `COLUMN_GAP` from the centre.
static void place_left(lv_obj_t *label, lv_coord_t y) {
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -(LIST_W / 2 + COLUMN_GAP), y);
}

static void place_right(lv_obj_t *label, lv_coord_t y) {
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, LIST_W / 2 + COLUMN_GAP, y);
}

void history_screen_show(const History &h, int players, const lv_color_t *colors) {
    lv_obj_clean(list);
    lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);
    rows = h.count;

    // Two players: a column each. One player: the change left of the centre, life right of it.
    for (int i = 0; i < 2; i++) {
        if (players == 2) {
            lv_obj_set_style_text_color(headers[i], colors[i], 0);
            lv_obj_clear_flag(headers[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(headers[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    // Four-digit numbers (Yu-Gi-Oh! Life Points) take the smaller font to fit their column.
    bool wide = false;
    for (int r = 0; r < h.count; r++)
        if (abs(h.entries[r].change) >= 1000 || abs(h.entries[r].total) >= 1000) wide = true;
    const lv_font_t *font = wide ? &lv_font_montserrat_14 : &lv_font_montserrat_20;
    const char *gap = wide ? " " : "   ";

    char dim[7];
    hex(dim, COLOR_DIM);
    for (int r = 0; r < h.count; r++) {
        const HistoryEntry &e = h.entries[h.count - 1 - r];  // newest first
        lv_coord_t y = r * ROW_H;
        if (players == 2) {
            char col[7], text[64];
            hex(col, colors[e.player]);
            // The change sits next to the centre and the life total after it further out.
            if (e.player == 0) snprintf(text, sizeof text, "#%s %d#%s#%s %+d#", dim, (int)e.total, gap, col, (int)e.change);
            else snprintf(text, sizeof text, "#%s %+d#%s#%s %d#", col, (int)e.change, gap, dim, (int)e.total);
            lv_obj_t *label = make_label(list, font, lv_color_white());
            lv_label_set_recolor(label, true);
            lv_label_set_text(label, text);
            if (e.player == 0) place_left(label, y);
            else place_right(label, y);
        } else {
            lv_obj_t *change = make_label(list, font, colors[0]);
            lv_label_set_text_fmt(change, "%+d", (int)e.change);
            place_left(change, y);
            lv_obj_t *total = make_label(list, font, COLOR_DIM);
            lv_label_set_text_fmt(total, "%d", (int)e.total);
            place_right(total, y);
        }
    }
    if (h.count == 0) lv_obj_clear_flag(empty_label, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(empty_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_HIDDEN);
}

void history_screen_hide() {
    lv_obj_add_flag(screen, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clean(list);  // the rows are rebuilt each time the screen opens
    rows = 0;
}

bool history_screen_is_open() {
    return !lv_obj_has_flag(screen, LV_OBJ_FLAG_HIDDEN);
}

void history_screen_scroll(int delta) {
    lv_coord_t max = rows * ROW_H - LIST_H;
    if (max < 0) max = 0;
    lv_coord_t y = lv_obj_get_scroll_y(list) + delta * ROW_H;
    if (y < 0) y = 0;
    if (y > max) y = max;
    lv_obj_scroll_to_y(list, y, LV_ANIM_OFF);
}
