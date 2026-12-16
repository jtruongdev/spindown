#include "mtg4.h"
#include <Arduino.h>
#include "app.h"
#include "game_fonts.h"
#include "mtg.h"
#include "ui_common.h"

static const int PLAYERS = 4;
static const lv_coord_t GAP = 4;                       // between quarters, holds the divider
static const lv_coord_t QUARTER = (SCREEN - GAP) / 2;  // 178
static const lv_coord_t NUMBER_OFFSET = 88;            // life total centre from screen centre, each axis

// Commander damage taken, in the attacker's colour, placed toward the attacker: beside the
// divider shared with a neighbour, or in the inner corner for the player opposite.
static const lv_coord_t DAMAGE_EDGE = 20;     // from the divider
static const lv_coord_t DAMAGE_CORNER = 40;   // inner corner, each axis

// LVGL arc angles start at 3 o'clock and run clockwise.
struct Seat {
    lv_color_t accent;
    lv_align_t corner;
    int sx, sy;           // which side of centre: -1 left/top, +1 right/bottom
    bool flipped;         // top seats face the other way across the table
    uint16_t ring_start;  // degrees
};

static const Seat SEATS[PLAYERS] = {
    {COLOR_YELLOW, LV_ALIGN_TOP_LEFT,     -1, -1, true,  180},
    {COLOR_TEAL,   LV_ALIGN_TOP_RIGHT,    +1, -1, true,  270},
    {COLOR_PURPLE, LV_ALIGN_BOTTOM_RIGHT, +1, +1, false,   0},
    {COLOR_PINK,   LV_ALIGN_BOTTOM_LEFT,  -1, +1, false,  90},
};

struct Player {
    int life;
    int commander[PLAYERS];  // commander damage taken from each player
    int poison;
    int pending_delta;       // net change shown in this quarter since the knob started turning
    lv_obj_t *bg;
    lv_obj_t *ring;
    lv_obj_t *number;
    lv_obj_t *delta;
    lv_obj_t *poison_badge;     // drop and count under the life total, while poison > 0
    lv_obj_t *damage[PLAYERS];  // commander damage taken from each other player, while > 0
};

static Player players[PLAYERS];
static int selected = -1;  // quarter, -1: none
enum View { VIEW_LIFE, VIEW_COMMANDER, VIEW_POISON };
static View view = VIEW_LIFE;
static int viewer = -1;  // commander view: whose damage is shown
static lv_timer_t *delta_timer;
static lv_timer_t *select_timer;

// Out at 0 life, lethal poison, or lethal commander damage from any one player.
static bool is_dead(int i) {
    if (players[i].life <= 0 || players[i].poison >= POISON_LETHAL) return true;
    for (int dmg : players[i].commander)
        if (dmg >= COMMANDER_LETHAL) return true;
    return false;
}

// Where player `i` shows the commander damage taken from player `from`.
static lv_point_t damage_pos(int i, int from) {
    const Seat &s = SEATS[i], &f = SEATS[from];
    if (f.sy == s.sy) return {(lv_coord_t)(s.sx * DAMAGE_EDGE), (lv_coord_t)(s.sy * NUMBER_OFFSET)};  // beside
    if (f.sx == s.sx) return {(lv_coord_t)(s.sx * NUMBER_OFFSET), (lv_coord_t)(s.sy * DAMAGE_EDGE)};  // above/below
    return {(lv_coord_t)(s.sx * DAMAGE_CORNER), (lv_coord_t)(s.sy * DAMAGE_CORNER)};                  // opposite
}

static void render_player(int i) {
    const Seat &s = SEATS[i];
    Player &p = players[i];

    // Life view: each quarter's life. Poison view: each quarter's poison, in green.
    // Commander view: every other quarter shows the damage the viewer has taken from that
    // quarter's player, in that player's colour, with all numbers facing the viewer.
    int value = p.life;
    lv_color_t color = lv_color_white();
    bool flipped = s.flipped;
    if (view == VIEW_POISON) {
        value = p.poison;
        color = COLOR_POISON;
    } else if (view == VIEW_COMMANDER) {
        flipped = SEATS[viewer].flipped;
        if (i != viewer) {
            value = players[viewer].commander[i];
            color = s.accent;
        }
    }
    bool dead = is_dead(i);

    lv_obj_set_style_bg_color(p.bg, i == selected ? COLOR_SELECTED : COLOR_BG, 0);
    lv_obj_set_style_arc_color(p.ring, dead ? COLOR_DEAD : s.accent, LV_PART_MAIN);
    lv_obj_set_style_text_color(p.number, dead ? COLOR_DEAD : color, 0);

    const lv_font_t *font = game_font(value < 100 ? &font_life_54 : &font_life_42, flipped);
    lv_obj_set_style_text_font(p.number, font, 0);
    set_text(p.number, flipped, "%d", value);

    // Commander damage taken, in the life view only.
    for (int from = 0; from < PLAYERS; from++) {
        if (from == i) continue;
        int dmg = p.commander[from];
        if (view == VIEW_LIFE && dmg > 0) {
            set_text(p.damage[from], s.flipped, "%d", dmg);
            lv_obj_clear_flag(p.damage[from], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(p.damage[from], LV_OBJ_FLAG_HIDDEN);
        }
    }

    // Poison badge just below the life total, as its player sees it.
    lv_coord_t number_half = font->line_height / 2 + 4 + lv_font_montserrat_20.line_height / 2;
    lv_coord_t x = s.sx * NUMBER_OFFSET, y = s.sy * NUMBER_OFFSET;
    if (view == VIEW_LIFE && p.poison > 0) {
        lv_obj_set_style_text_font(p.poison_badge, game_font(&font_drop_20, flipped), 0);
        lv_obj_set_style_text_color(p.poison_badge, dead ? COLOR_DEAD : COLOR_POISON, 0);
        set_text(p.poison_badge, flipped, POISON_DROP "%d", p.poison);
        lv_obj_align(p.poison_badge, LV_ALIGN_CENTER, x, y + (flipped ? -number_half : number_half));
        lv_obj_clear_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
    }

    // Change indicator just above the number, as its reader sees it.
    if (p.pending_delta == 0) {
        lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_set_style_text_font(p.delta, game_font(&lv_font_montserrat_20, flipped), 0);
    set_text(p.delta, flipped, "%+d", p.pending_delta);
    lv_obj_align(p.delta, LV_ALIGN_CENTER, x, y + (flipped ? number_half : -number_half));
    lv_obj_clear_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
}

static void render_all() {
    for (int i = 0; i < PLAYERS; i++) render_player(i);
}

static void clear_deltas() {
    lv_timer_pause(delta_timer);
    for (auto &p : players) p.pending_delta = 0;
}

static void hide_delta(lv_timer_t *) {
    clear_deltas();
    render_all();
}

static void select_timed_out(lv_timer_t *t) {
    lv_timer_pause(t);
    if (selected < 0) return;
    Serial.printf("mtg4: deselected player %d after %u ms\n", selected, (unsigned)SELECT_TIMEOUT_MS);
    selected = -1;
    render_all();
}

// Short tap (not the release of a long press): select a quarter, or deselect it.
static void on_quarter_clicked(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    selected = (selected == i) ? -1 : i;
    Serial.printf("mtg4 tap: player %d, selected %d\n", i, selected);
    if (selected >= 0) start_timer(select_timer);
    clear_deltas();
    render_all();
}

// Long press: show that player's commander damage. The centre button goes back.
static void on_quarter_long_pressed(lv_event_t *e) {
    view = VIEW_COMMANDER;
    viewer = (int)(intptr_t)lv_event_get_user_data(e);
    selected = -1;
    Serial.printf("mtg4: commander view for player %d\n", viewer);
    clear_deltas();
    render_all();
    app_refresh_center();
}

void mtg4_build(lv_obj_t *screen) {
    // Quarter backgrounds: tap to select. The round screen hides their outer corners.
    for (int i = 0; i < PLAYERS; i++) {
        lv_obj_t *bg = make_box(screen);
        lv_obj_set_size(bg, QUARTER, QUARTER);
        lv_obj_align(bg, SEATS[i].corner, 0, 0);
        lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, 0);
        lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(bg, on_quarter_clicked, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
        lv_obj_add_event_cb(bg, on_quarter_long_pressed, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)i);
        players[i].bg = bg;
    }

    // Divider: a cross in the gap between the quarters.
    for (int vertical = 0; vertical < 2; vertical++) {
        lv_obj_t *line = make_box(screen);
        lv_obj_set_size(line, vertical ? 2 : SCREEN, vertical ? SCREEN : 2);
        lv_obj_center(line);
        lv_obj_set_style_bg_color(line, COLOR_DIVIDER, 0);
        lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    }

    // Accent ring: one arc per quarter, with a small gap where the divider meets the edge.
    for (int i = 0; i < PLAYERS; i++) {
        int a = SEATS[i].ring_start;
        players[i].ring = make_arc(screen, RING_SIZE, RING_WIDTH, a + 1, a + 89, SEATS[i].accent);
    }

    for (int i = 0; i < PLAYERS; i++) {
        const Seat &s = SEATS[i];
        Player &p = players[i];
        p.number = make_label(screen, &font_life_54, lv_color_white());
        lv_obj_align(p.number, LV_ALIGN_CENTER, s.sx * NUMBER_OFFSET, s.sy * NUMBER_OFFSET);
        p.delta = make_label(screen, &lv_font_montserrat_20, lv_color_white());
        lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        p.poison_badge = make_label(screen, &font_drop_20, COLOR_POISON);
        lv_obj_add_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
        for (int from = 0; from < PLAYERS; from++) {
            if (from == i) {
                p.damage[from] = nullptr;
                continue;
            }
            p.damage[from] = make_label(screen, game_font(&font_life_30, s.flipped), SEATS[from].accent);
            lv_point_t pos = damage_pos(i, from);
            lv_obj_align(p.damage[from], LV_ALIGN_CENTER, pos.x, pos.y);
            lv_obj_add_flag(p.damage[from], LV_OBJ_FLAG_HIDDEN);
        }
    }

    delta_timer = make_timer(hide_delta, DELTA_HIDE_MS);
    select_timer = make_timer(select_timed_out, SELECT_TIMEOUT_MS);
    mtg4_new_game();
}

void mtg4_new_game() {
    for (auto &p : players) {
        p.life = COMMANDER_LIFE;
        p.poison = 0;
        for (int &dmg : p.commander) dmg = 0;
    }
    selected = -1;
    view = VIEW_LIFE;
    clear_deltas();
    render_all();
}

void mtg4_deselect() {
    selected = -1;
    lv_timer_pause(select_timer);
    clear_deltas();
    render_all();
}

static void set_view(View v) {
    view = v;
    selected = -1;
    clear_deltas();
    render_all();
}

void mtg4_show_poison() {
    set_view(VIEW_POISON);
}

bool mtg4_in_subview() {
    return view != VIEW_LIFE;
}

void mtg4_back() {
    set_view(VIEW_LIFE);
}

void mtg4_adjust(int delta) {
    if (selected < 0) return;
    start_timer(select_timer);
    int change;
    if (view == VIEW_POISON) {
        Player &p = players[selected];
        int n = constrain(p.poison + delta, 0, POISON_MAX);
        change = n - p.poison;
        p.poison = n;
    } else if (view == VIEW_LIFE || selected == viewer) {
        Player &p = players[selected];
        int l = constrain(p.life + delta, 0, LIFE_MAX);
        change = l - p.life;
        p.life = l;
    } else {
        // Commander damage from the selected player to the viewer, which is also life loss.
        Player &v = players[viewer];
        int d = constrain(v.commander[selected] + delta, 0, COMMANDER_MAX);
        change = d - v.commander[selected];
        v.commander[selected] = d;
        v.life = constrain(v.life - change, 0, LIFE_MAX);
    }
    if (change == 0) return;
    players[selected].pending_delta += change;
    start_timer(delta_timer);
    render_all();
}
