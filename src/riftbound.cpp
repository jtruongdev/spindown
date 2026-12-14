#include "riftbound.h"
#include <Arduino.h>
#include <stdio.h>
#include "flipped_font.h"
#include "ui_common.h"

LV_FONT_DECLARE(font_memory_150);

static const lv_color_t COLOR_VICTORY = lv_color_hex(0xFFD23F);
static const lv_coord_t NUMBER_Y = 88;  // from the screen centre, away from the centre button
static const lv_coord_t HALF_H = (SCREEN - 4) / 2;  // a 4px gap holds the divider

// Top player sits across the table and reads everything upside down.
struct Side {
    lv_color_t accent;
    lv_align_t align;
    int sy;               // -1 top, +1 bottom
    bool flipped;
    int ring_from;        // where the first point's segment starts, degrees, filling counter-clockwise
};

static const Side SIDES[2] = {
    {lv_color_hex(0xF28C28), LV_ALIGN_TOP_MID, -1, true, 360},    // top: fills from its left (screen right)
    {lv_color_hex(0x4C8DF6), LV_ALIGN_BOTTOM_MID, +1, false, 180}, // bottom: fills from its left
};

static lv_font_t flipped_150;
static int points[2];
static int selected = -1;
static lv_obj_t *bgs[2];
static lv_obj_t *numbers[2];
static lv_obj_t *segments[2][RIFT_VICTORY];

static bool won(int i) {
    return points[i] >= RIFT_VICTORY && points[i] > points[1 - i];
}

static void render() {
    for (int i = 0; i < 2; i++) {
        const Side &s = SIDES[i];
        lv_obj_set_style_bg_color(bgs[i], selected == i ? COLOR_SELECTED : COLOR_BG, 0);

        char buf[8];
        snprintf(buf, sizeof buf, "%d", points[i]);
        if (s.flipped) flipped_font_reverse(buf);
        lv_label_set_text(numbers[i], buf);
        lv_obj_set_style_text_color(numbers[i], won(i) ? COLOR_VICTORY : lv_color_white(), 0);

        // One ring segment per point toward victory; all gold once that player has won.
        for (int k = 0; k < RIFT_VICTORY; k++) {
            lv_color_t c = won(i) ? COLOR_VICTORY : k < points[i] ? s.accent : COLOR_DIVIDER;
            lv_obj_set_style_arc_color(segments[i][k], c, LV_PART_MAIN);
        }
    }
}

static void on_half_clicked(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    selected = (selected == i) ? -1 : i;
    Serial.printf("riftbound tap: player %d, selected %d\n", i, selected);
    render();
}

void riftbound_build(lv_obj_t *screen) {
    flipped_font_init(&flipped_150, &font_memory_150);

    for (int i = 0; i < 2; i++) {
        const Side &s = SIDES[i];
        bgs[i] = make_box(screen);
        lv_obj_set_size(bgs[i], SCREEN, HALF_H);
        lv_obj_align(bgs[i], s.align, 0, 0);
        lv_obj_set_style_bg_opa(bgs[i], LV_OPA_COVER, 0);
        lv_obj_add_flag(bgs[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(bgs[i], on_half_clicked, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
    }

    lv_obj_t *divider = make_box(screen);
    lv_obj_set_size(divider, SCREEN, 2);
    lv_obj_center(divider);
    lv_obj_set_style_bg_color(divider, COLOR_DIVIDER, 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);

    for (int i = 0; i < 2; i++) {
        const Side &s = SIDES[i];
        // Half the ring split into equal segments, with small gaps between them.
        for (int k = 0; k < RIFT_VICTORY; k++) {
            int a0 = s.ring_from - 180 * (k + 1) / RIFT_VICTORY;
            int a1 = s.ring_from - 180 * k / RIFT_VICTORY;
            segments[i][k] = make_arc(screen, RING_SIZE, RING_WIDTH, a0 + 1, a1 - 1, COLOR_DIVIDER);
        }
        numbers[i] = make_label(screen, s.flipped ? &flipped_150 : &font_memory_150, lv_color_white());
        lv_obj_align(numbers[i], LV_ALIGN_CENTER, 0, s.sy * NUMBER_Y);
    }
    render();
}

void riftbound_adjust(int delta) {
    if (selected < 0) return;
    points[selected] = constrain(points[selected] + delta, 0, RIFT_MAX);
    render();
}

void riftbound_reset() {
    points[0] = points[1] = 0;
    selected = -1;
    render();
}

void riftbound_deselect() {
    selected = -1;
    render();
}
