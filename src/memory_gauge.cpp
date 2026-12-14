#include "memory_gauge.h"
#include <Arduino.h>
#include <stdlib.h>
#include "ui_common.h"

LV_FONT_DECLARE(font_memory_150);

static const lv_color_t COLOR_P1 = lv_color_hex(0x1E6BFF);
static const lv_color_t COLOR_P2 = lv_color_hex(0xFF2D2D);

// The number sits above the centre button, whose turn it is below it.
static const lv_coord_t NUMBER_Y = -78;
static const lv_coord_t PLAYER_Y = 60;
static const lv_coord_t TURN_Y = 84;

// How long the change indicator stays up after the knob stops turning.
static const uint32_t DELTA_HIDE_MS = 2000;

static int memory = 0;
static int pending_delta = 0;  // net change since the knob started turning

// Turn tracking. Whose turn it is follows which side memory is on; 0 means not yet known.
static int active = 0;  // -1 = Player 1, +1 = Player 2
static int turn = 1;    // every turn in the game: 1 = first player's first turn, 2 = second player's first
// One continuous turn of the knob is one action: it can pass the turn at most once.
static bool in_action = false;
static int action_start_active, action_start_turn;

static lv_obj_t *ring_left;
static lv_obj_t *ring_right;
static lv_obj_t *number_label;
static lv_obj_t *delta_label;
static lv_obj_t *player_label;
static lv_obj_t *turn_label;
static lv_timer_t *delta_timer;
static lv_coord_t delta_inner_x;  // distance from centre to the indicator's inner edge

// Full ring in the active player's colour; half blue, half red at 0.
static void render() {
    lv_color_t left = COLOR_P1, right = COLOR_P2;
    if (memory < 0) right = COLOR_P1;
    if (memory > 0) left = COLOR_P2;
    lv_obj_set_style_arc_color(ring_left, left, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ring_right, right, LV_PART_MAIN);
    lv_label_set_text_fmt(number_label, "%d", abs(memory));

    if (active == 0) {
        lv_obj_add_flag(player_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_label_set_text_fmt(player_label, "PLAYER %d", active < 0 ? 1 : 2);
        lv_obj_set_style_text_color(player_label, active < 0 ? COLOR_P1 : COLOR_P2, 0);
        lv_obj_clear_flag(player_label, LV_OBJ_FLAG_HIDDEN);
    }
    // Each player's own turn count: turns 1 and 2 are both players' first turn.
    lv_label_set_text_fmt(turn_label, "TURN %d", (turn + 1) / 2);

    // Change indicator: "+N" right of the number, "-N" left of it.
    if (pending_delta == 0) {
        lv_obj_add_flag(delta_label, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_label_set_text_fmt(delta_label, "%+d", pending_delta);
    // Fixed spot just outside where "10" would be, whatever number is showing.
    lv_obj_update_layout(delta_label);
    lv_coord_t x = delta_inner_x + lv_obj_get_width(delta_label) / 2;
    lv_obj_align(delta_label, LV_ALIGN_CENTER, pending_delta > 0 ? x : -x, NUMBER_Y);
    lv_obj_clear_flag(delta_label, LV_OBJ_FLAG_HIDDEN);
}

static void hide_delta(lv_timer_t *t) {
    lv_timer_pause(t);
    pending_delta = 0;
    in_action = false;
    render();
}

void memory_gauge_build(lv_obj_t *screen) {
    // Left half and right half, meeting at the top and bottom.
    ring_left = make_arc(screen, RING_SIZE, RING_WIDTH, 90, 270, COLOR_P1);
    ring_right = make_arc(screen, RING_SIZE, RING_WIDTH, 270, 450, COLOR_P2);

    number_label = make_label(screen, &font_memory_150, lv_color_white());
    lv_obj_align(number_label, LV_ALIGN_CENTER, 0, NUMBER_Y);

    player_label = make_label(screen, &lv_font_montserrat_20, COLOR_P1);
    lv_obj_set_style_text_letter_space(player_label, 1, 0);
    lv_obj_align(player_label, LV_ALIGN_CENTER, 0, PLAYER_Y);

    turn_label = make_label(screen, &lv_font_montserrat_14, lv_color_white());
    lv_obj_set_style_text_letter_space(turn_label, 1, 0);
    lv_obj_align(turn_label, LV_ALIGN_CENTER, 0, TURN_Y);

    delta_label = make_label(screen, &lv_font_montserrat_20, lv_color_white());
    lv_obj_add_flag(delta_label, LV_OBJ_FLAG_HIDDEN);

    lv_point_t widest;
    lv_txt_get_size(&widest, "10", &font_memory_150, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    delta_inner_x = widest.x / 2 + 6;

    delta_timer = lv_timer_create(hide_delta, DELTA_HIDE_MS, nullptr);
    lv_timer_pause(delta_timer);

    render();
}

void memory_gauge_adjust(int delta) {
    int m = constrain(memory + delta, -MEMORY_LIMIT, MEMORY_LIMIT);
    if (m == memory) return;
    if (!in_action) {
        in_action = true;
        action_start_active = active;
        action_start_turn = turn;
    }
    pending_delta += m - memory;
    memory = m;

    // Memory on the other player's side passes the turn. Returning to the
    // starting side (or 0) within the same action undoes it.
    int side = (memory > 0) - (memory < 0);
    if (side == 0 || side == action_start_active) {
        active = action_start_active;
        turn = action_start_turn;
    } else {
        active = side;
        turn = action_start_turn + 1;
    }
    lv_timer_reset(delta_timer);
    lv_timer_resume(delta_timer);
    render();
}

void memory_gauge_reset() {
    memory = 0;
    pending_delta = 0;
    active = 0;
    turn = 1;
    in_action = false;
    lv_timer_pause(delta_timer);
    render();
}
