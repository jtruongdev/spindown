#include "mtg1.h"
#include <Arduino.h>
#include "game_fonts.h"
#include "history.h"
#include "mtg.h"
#include "ui_common.h"

// Commander damage can come from any of four commanders, your own included: a 2x2 grid of
// tiles laid out like the four seats of the 4-player screen, with you (purple) bottom right.
static const int COMMANDERS = 4;
static const int TILES = COMMANDERS + 1;  // the last tile is poison
static const int TILE_POISON = COMMANDERS;
static const lv_coord_t LIFE_Y = -82;     // above the centre button
static const lv_coord_t TILE_W = 64;
static const lv_coord_t TILE_H = 44;
static const lv_coord_t TILE_GAP = 4;
static const lv_coord_t TILE_Y[2] = {56, 104};
static const lv_coord_t POISON_W = 72;
static const lv_coord_t POISON_H = 50;
static const lv_coord_t POISON_GAP = 8;   // between the grid and the poison tile

static const lv_color_t ACCENT = COLOR_PURPLE;
static const lv_color_t COMMANDER_COLORS[COMMANDERS] = {COLOR_YELLOW, COLOR_TEAL, COLOR_PINK, COLOR_PURPLE};

static int life;
static int commander[COMMANDERS];
static int poison;
static int pending_delta;
static int selected = -1;  // tile; -1: the knob changes life
static History history;

static lv_obj_t *ring;
static lv_obj_t *number;
static lv_obj_t *delta_label;
static lv_obj_t *tiles[TILES];
static lv_obj_t *tile_numbers[TILES];
static lv_timer_t *delta_timer;
static lv_timer_t *select_timer;

// Poison shows once it has been added, or while it is selected to be added.
static bool poison_shown() {
    return poison > 0 || selected == TILE_POISON;
}

// The grid is centred; with poison showing, the grid and poison tile are centred together.
static void place_tiles() {
    lv_coord_t grid_w = 2 * TILE_W + TILE_GAP;
    lv_coord_t left = -grid_w / 2;
    if (poison_shown()) left = -(grid_w + POISON_GAP + POISON_W) / 2;
    for (int t = 0; t < COMMANDERS; t++) {
        lv_coord_t x = left + (t % 2) * (TILE_W + TILE_GAP) + TILE_W / 2;
        lv_obj_align(tiles[t], LV_ALIGN_CENTER, x, TILE_Y[t / 2]);
    }
    lv_obj_align(tiles[TILE_POISON], LV_ALIGN_CENTER, left + grid_w + POISON_GAP + POISON_W / 2,
                 (TILE_Y[0] + TILE_Y[1]) / 2);
    if (poison_shown()) lv_obj_clear_flag(tiles[TILE_POISON], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(tiles[TILE_POISON], LV_OBJ_FLAG_HIDDEN);
}

static bool is_dead() {
    if (life <= 0 || poison >= POISON_LETHAL) return true;
    for (int dmg : commander)
        if (dmg >= COMMANDER_LETHAL) return true;
    return false;
}

static void render() {
    bool dead = is_dead();
    lv_obj_set_style_arc_color(ring, dead ? COLOR_DEAD : ACCENT, LV_PART_MAIN);
    lv_obj_set_style_text_font(number, life < 100 ? &font_memory_150 : &font_life_75, 0);
    lv_obj_set_style_text_color(number, dead ? COLOR_DEAD : lv_color_white(), 0);
    lv_label_set_text_fmt(number, "%d", life);

    for (int t = 0; t < TILES; t++) {
        lv_obj_set_style_bg_color(tiles[t], selected == t ? COLOR_SELECTED : COLOR_BG, 0);
        lv_label_set_text_fmt(tile_numbers[t], "%d", t == TILE_POISON ? poison : commander[t]);
    }
    place_tiles();

    if (pending_delta != 0) {
        lv_label_set_text_fmt(delta_label, "%+d", pending_delta);
        lv_obj_clear_flag(delta_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(delta_label, LV_OBJ_FLAG_HIDDEN);
    }
}

static void clear_delta() {
    lv_timer_pause(delta_timer);
    pending_delta = 0;
    history_close(history);
}

static void hide_delta(lv_timer_t *) {
    clear_delta();
    render();
}

static void select_timed_out(lv_timer_t *t) {
    lv_timer_pause(t);
    if (selected < 0) return;
    Serial.printf("mtg1: deselected tile %d\n", selected);
    selected = -1;
    render();
}

static void select_tile(int t) {
    selected = t;
    Serial.printf("mtg1: selected tile %d\n", selected);
    if (selected >= 0) start_timer(select_timer);
    clear_delta();
    render();
}

static void on_tile_clicked(lv_event_t *e) {
    int t = (int)(intptr_t)lv_event_get_user_data(e);
    select_tile(selected == t ? -1 : t);
}

// A tap anywhere else goes back to changing life.
static void on_screen_clicked(lv_event_t *) {
    if (selected >= 0) select_tile(-1);
}

void mtg1_build(lv_obj_t *screen) {
    lv_obj_add_event_cb(screen, on_screen_clicked, LV_EVENT_SHORT_CLICKED, nullptr);
    ring = make_arc(screen, RING_SIZE, RING_WIDTH, 0, 360, ACCENT);

    number = make_label(screen, &font_memory_150, lv_color_white());
    lv_obj_align(number, LV_ALIGN_CENTER, 0, LIFE_Y);
    delta_label = make_label(screen, &lv_font_montserrat_20, lv_color_white());
    lv_obj_align(delta_label, LV_ALIGN_CENTER, 0, LIFE_Y - font_memory_150.line_height / 2 - 14);

    // Tiles: commander damage from each commander in its colour, then poison in green.
    for (int t = 0; t < TILES; t++) {
        bool is_poison = t == TILE_POISON;
        lv_color_t c = is_poison ? COLOR_POISON : COMMANDER_COLORS[t];
        lv_obj_t *tile = make_box(screen);
        lv_obj_set_size(tile, is_poison ? POISON_W : TILE_W, is_poison ? POISON_H : TILE_H);
        lv_obj_set_style_radius(tile, 10, 0);
        lv_obj_set_style_border_width(tile, 2, 0);
        lv_obj_set_style_border_color(tile, c, 0);
        lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
        lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(tile, 4, 0);
        lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(tile, on_tile_clicked, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)t);
        if (is_poison) {
            lv_obj_t *drop = make_label(tile, &font_drop_20, c);
            lv_label_set_text(drop, POISON_DROP);
        }
        tile_numbers[t] = make_label(tile, &font_life_42, c);
        tiles[t] = tile;
    }

    delta_timer = make_timer(hide_delta, DELTA_HIDE_MS);
    select_timer = make_timer(select_timed_out, SELECT_TIMEOUT_MS);
    mtg1_new_game();
}

void mtg1_new_game() {
    life = COMMANDER_LIFE;
    poison = 0;
    for (int &dmg : commander) dmg = 0;
    selected = -1;
    clear_delta();
    history_clear(history);
    render();
}

void mtg1_deselect() {
    selected = -1;
    lv_timer_pause(select_timer);
    clear_delta();
    render();
}

void mtg1_show_poison() {
    mtg1_deselect();
    select_tile(TILE_POISON);
}

void mtg1_show_history() {
    mtg1_deselect();
    history_screen_show(history, 1, &ACCENT);
}

static void change_life(int change) {
    int l = constrain(life + change, 0, LIFE_MAX);
    if (l == life) return;
    pending_delta += l - life;
    history_add(history, 0, l - life, l);
    life = l;
    start_timer(delta_timer);
}

void mtg1_adjust(int delta) {
    if (selected >= 0) start_timer(select_timer);
    if (selected < 0) {
        change_life(delta);
    } else if (selected == TILE_POISON) {
        poison = constrain(poison + delta, 0, POISON_MAX);
    } else {
        // Commander damage is also life loss.
        int &dmg = commander[selected];
        int d = constrain(dmg + delta, 0, COMMANDER_MAX);
        int change = d - dmg;
        dmg = d;
        change_life(-change);
    }
    render();
}
