#include "mtg2.h"
#include <Arduino.h>
#include "game_fonts.h"
#include "history.h"
#include "mtg.h"
#include "ui_common.h"

static const int PLAYERS = 2;
static const lv_coord_t HALF_H = (SCREEN - 4) / 2;  // a 4px gap holds the divider
static const lv_coord_t NUMBER_Y = 88;  // from the screen centre, away from the centre button
static const lv_coord_t SIDE_X = 118;   // change indicator left of the number, poison right, as read

// Player 1 sits at the bottom, player 2 across the table at the top.
struct Side {
    lv_color_t accent;
    lv_align_t align;
    int sy;        // -1 top, +1 bottom
    bool flipped;
    int ring_start;
};

static const Side SIDES[PLAYERS] = {
    {COLOR_PURPLE, LV_ALIGN_BOTTOM_MID, +1, false, 0},
    {COLOR_YELLOW, LV_ALIGN_TOP_MID, -1, true, 180},
};
static const lv_color_t COLORS[PLAYERS] = {COLOR_PURPLE, COLOR_YELLOW};

struct Player {
    int life;
    int poison;
    int pending_delta;
    lv_obj_t *bg;
    lv_obj_t *ring;
    lv_obj_t *number;
    lv_obj_t *delta;
    lv_obj_t *poison_badge;
};

static Player players[PLAYERS];
static int selected = -1;
static bool poison_view = false;
static History history;
static lv_timer_t *delta_timer;
static lv_timer_t *select_timer;

static bool is_dead(int i) {
    return players[i].life <= 0 || players[i].poison >= POISON_LETHAL;
}

static void render() {
    for (int i = 0; i < PLAYERS; i++) {
        const Side &s = SIDES[i];
        Player &p = players[i];
        bool dead = is_dead(i);
        int value = poison_view ? p.poison : p.life;

        lv_obj_set_style_bg_color(p.bg, selected == i ? COLOR_SELECTED : COLOR_BG, 0);
        lv_obj_set_style_arc_color(p.ring, dead ? COLOR_DEAD : s.accent, LV_PART_MAIN);
        lv_obj_set_style_text_font(p.number, game_font(value < 100 ? &font_memory_150 : &font_life_75, s.flipped), 0);
        lv_obj_set_style_text_color(p.number, dead ? COLOR_DEAD : poison_view ? COLOR_POISON : lv_color_white(), 0);
        set_text(p.number, s.flipped, "%d", value);

        // "Left" and "right" as the player reads them: the top player's are mirrored.
        int right = s.flipped ? -1 : 1;
        if (!poison_view && p.poison > 0) {
            lv_obj_set_style_text_color(p.poison_badge, dead ? COLOR_DEAD : COLOR_POISON, 0);
            set_text(p.poison_badge, s.flipped, POISON_DROP "%d", p.poison);
            lv_obj_align(p.poison_badge, LV_ALIGN_CENTER, right * SIDE_X, s.sy * NUMBER_Y);
            lv_obj_clear_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
        }

        if (p.pending_delta != 0) {
            set_text(p.delta, s.flipped, "%+d", p.pending_delta);
            lv_obj_align(p.delta, LV_ALIGN_CENTER, -right * SIDE_X, s.sy * NUMBER_Y);
            lv_obj_clear_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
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
    Serial.printf("mtg2: deselected player %d\n", selected);
    selected = -1;
    render();
}

static void on_half_clicked(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    selected = (selected == i) ? -1 : i;
    Serial.printf("mtg2 tap: player %d, selected %d\n", i, selected);
    if (selected >= 0) start_timer(select_timer);
    clear_deltas();
    render();
}

void mtg2_build(lv_obj_t *screen) {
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
        p.number = make_label(screen, &font_memory_150, lv_color_white());
        lv_obj_align(p.number, LV_ALIGN_CENTER, 0, s.sy * NUMBER_Y);
        p.delta = make_label(screen, game_font(&lv_font_montserrat_20, s.flipped), lv_color_white());
        p.poison_badge = make_label(screen, game_font(&font_drop_20, s.flipped), COLOR_POISON);
    }

    delta_timer = make_timer(hide_delta, DELTA_HIDE_MS);
    select_timer = make_timer(select_timed_out, SELECT_TIMEOUT_MS);
    mtg2_new_game();
}

void mtg2_new_game() {
    for (auto &p : players) {
        p.life = STANDARD_LIFE;
        p.poison = 0;
    }
    selected = -1;
    poison_view = false;
    clear_deltas();
    history_clear(history);
    render();
}

void mtg2_deselect() {
    selected = -1;
    lv_timer_pause(select_timer);
    clear_deltas();
    render();
}

void mtg2_show_poison() {
    mtg2_deselect();
    poison_view = true;
    render();
}

bool mtg2_in_subview() {
    return poison_view;
}

void mtg2_back() {
    mtg2_deselect();
    poison_view = false;
    render();
}

void mtg2_show_history() {
    mtg2_deselect();
    history_screen_show(history, PLAYERS, COLORS);
}

void mtg2_adjust(int delta) {
    if (selected < 0) return;
    start_timer(select_timer);
    Player &p = players[selected];
    int change;
    if (poison_view) {
        int n = constrain(p.poison + delta, 0, POISON_MAX);
        change = n - p.poison;
        p.poison = n;
    } else {
        int l = constrain(p.life + delta, 0, LIFE_MAX);
        change = l - p.life;
        p.life = l;
        history_add(history, selected, change, l);
    }
    if (change == 0) return;
    p.pending_delta += change;
    start_timer(delta_timer);
    render();
}
