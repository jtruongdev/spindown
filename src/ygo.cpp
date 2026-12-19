#include "ygo.h"
#include <Arduino.h>
#include "game_fonts.h"
#include "history.h"
#include "ui_common.h"

static const int PLAYERS = 2;
static const lv_coord_t HALF_H = (SCREEN - 4) / 2;  // a 4px gap holds the divider
static const lv_coord_t NUMBER_Y = 100;  // from the screen centre
static const lv_coord_t STEP_Y = 44;    // the Step button, between the number and the centre button
static const lv_coord_t STEP_W = 132;
static const lv_coord_t STEP_H = 32;

// Player 1 sits at the bottom, player 2 across the table at the top.
struct Side {
    lv_color_t accent;
    lv_align_t align;
    int sy;  // -1 top, +1 bottom
    bool flipped;
    int ring_start;
};

static const Side SIDES[PLAYERS] = {
    {lv_color_hex(0x4C8DF6), LV_ALIGN_BOTTOM_MID, +1, false, 0},
    {lv_color_hex(0xE5483A), LV_ALIGN_TOP_MID, -1, true, 180},
};
static const lv_color_t COLORS[PLAYERS] = {SIDES[0].accent, SIDES[1].accent};

struct Player {
    int lp;
    int pending_delta;
    lv_obj_t *bg;
    lv_obj_t *ring;
    lv_obj_t *number;
    lv_obj_t *delta;
    lv_obj_t *step_button;
    lv_obj_t *step_label;
};

static Player players[PLAYERS];
static int selected = -1;
static int step = YGO_SMALL_STEP;
static History history;
static lv_timer_t *delta_timer;
static lv_timer_t *select_timer;

static void render() {
    for (int i = 0; i < PLAYERS; i++) {
        const Side &s = SIDES[i];
        Player &p = players[i];
        bool out = p.lp <= 0;

        lv_obj_set_style_bg_color(p.bg, selected == i ? COLOR_SELECTED : COLOR_BG, 0);
        lv_obj_set_style_arc_color(p.ring, out ? COLOR_DEAD : s.accent, LV_PART_MAIN);
        lv_obj_set_style_text_font(p.number, game_font(p.lp < 10000 ? &font_life_75 : &font_life_54, s.flipped), 0);
        lv_obj_set_style_text_color(p.number, out ? COLOR_DEAD : lv_color_white(), 0);
        set_text(p.number, s.flipped, "%d", p.lp);

        // Change indicator beyond the number, toward the edge (above it, as the player reads it).
        if (p.pending_delta != 0) {
            set_text(p.delta, s.flipped, "%+d", p.pending_delta);
            lv_obj_clear_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        }

        // Step button, on the selected player's half only.
        if (selected == i) {
            set_text(p.step_label, s.flipped, "Step %d", step);
            lv_obj_set_style_bg_color(p.step_button, step == YGO_BIG_STEP ? s.accent : COLOR_BUTTON, 0);
            lv_obj_clear_flag(p.step_button, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(p.step_button, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

// Ends the change being shown and the history entry it is building.
static void clear_deltas() {
    lv_timer_pause(delta_timer);
    for (auto &p : players) p.pending_delta = 0;
    history_close(history);
}

static void hide_delta(lv_timer_t *) {
    clear_deltas();
    render();
}

static void select_timed_out(lv_timer_t *t) {
    lv_timer_pause(t);
    if (selected < 0) return;
    Serial.printf("ygo: deselected player %d\n", selected);
    selected = -1;
    render();
}

static void on_half_clicked(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    selected = (selected == i) ? -1 : i;
    step = YGO_SMALL_STEP;
    Serial.printf("ygo tap: player %d, selected %d\n", i, selected);
    if (selected >= 0) start_timer(select_timer);
    clear_deltas();
    render();
}

// Switches the selected player's step between 100 and 1000 LP per knob click.
static void on_step_clicked(lv_event_t *) {
    step = (step == YGO_SMALL_STEP) ? YGO_BIG_STEP : YGO_SMALL_STEP;
    Serial.printf("ygo: step %d\n", step);
    start_timer(select_timer);
    render();
}

void ygo_build(lv_obj_t *screen) {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        p.bg = make_box(screen);
        lv_obj_set_size(p.bg, SCREEN, HALF_H);
        lv_obj_align(p.bg, SIDES[i].align, 0, 0);
        lv_obj_set_style_bg_opa(p.bg, LV_OPA_COVER, 0);
        lv_obj_add_flag(p.bg, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(p.bg, on_half_clicked, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
    }

    lv_obj_t *divider = make_box(screen);
    lv_obj_set_size(divider, SCREEN, 2);
    lv_obj_center(divider);
    lv_obj_set_style_bg_color(divider, COLOR_DIVIDER, 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);

    for (int i = 0; i < PLAYERS; i++) {
        const Side &s = SIDES[i];
        Player &p = players[i];
        p.ring = make_arc(screen, RING_SIZE, RING_WIDTH, s.ring_start + 1, s.ring_start + 179, s.accent);
        p.number = make_label(screen, &font_life_75, lv_color_white());
        lv_obj_align(p.number, LV_ALIGN_CENTER, 0, s.sy * NUMBER_Y);
        p.delta = make_label(screen, game_font(&lv_font_montserrat_20, s.flipped), lv_color_white());
        lv_obj_align(p.delta, LV_ALIGN_CENTER, 0, s.sy * (NUMBER_Y + font_life_75.line_height / 2 + 14));

        p.step_button = make_button(screen, "", STEP_W, STEP_H, on_step_clicked);
        lv_obj_align(p.step_button, LV_ALIGN_CENTER, 0, s.sy * STEP_Y);
        p.step_label = lv_obj_get_child(p.step_button, 0);
        lv_obj_set_style_text_font(p.step_label, game_font(&lv_font_montserrat_20, s.flipped), 0);
    }

    delta_timer = make_timer(hide_delta, DELTA_HIDE_MS);
    select_timer = make_timer(select_timed_out, SELECT_TIMEOUT_MS);
    ygo_new_game();
}

void ygo_new_game() {
    for (auto &p : players) p.lp = YGO_START_LP;
    selected = -1;
    step = YGO_SMALL_STEP;
    clear_deltas();
    history_clear(history);
    render();
}

void ygo_deselect() {
    selected = -1;
    step = YGO_SMALL_STEP;
    lv_timer_pause(select_timer);
    clear_deltas();
    render();
}

void ygo_show_history() {
    ygo_deselect();
    history_screen_show(history, PLAYERS, COLORS);
}

void ygo_adjust(int delta) {
    if (selected < 0) return;
    start_timer(select_timer);
    Player &p = players[selected];
    int lp = constrain(p.lp + delta * step, 0, YGO_MAX_LP);
    int change = lp - p.lp;
    if (change == 0) return;
    p.lp = lp;
    p.pending_delta += change;
    history_add(history, selected, change, lp);
    start_timer(delta_timer);
    render();
}
