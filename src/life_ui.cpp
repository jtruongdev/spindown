#include "life_ui.h"
#include <Arduino.h>
#include <lvgl.h>
#include "battery.h"
#include "flipped_font.h"

LV_FONT_DECLARE(font_life_75);  // up to two digits
LV_FONT_DECLARE(font_life_54);  // three digits
LV_FONT_DECLARE(font_drop_20);  // the poison drop; everything else falls back to Montserrat 20
#define POISON_DROP "\xEE\x80\x80"  // U+E000 in font_drop_20

static const lv_color_t COLOR_BG = lv_color_hex(0x000000);
static const lv_color_t COLOR_SELECTED = lv_color_hex(0x3A3A3A);
static const lv_color_t COLOR_DIVIDER = lv_color_hex(0x2A2A2A);
static const lv_color_t COLOR_DEAD = lv_color_hex(0x555555);  // number and ring of a player at 0
static const lv_color_t COLOR_POISON = lv_color_hex(0x8BE04E);
static const lv_color_t COLOR_DIM = lv_color_hex(0x8A9199);
static const lv_color_t COLOR_LOW = lv_color_hex(0xFF5A36);
static const lv_color_t COLOR_CHARGE = lv_color_hex(0x34C759);

static const lv_coord_t SCREEN = 360;
static const lv_coord_t GAP = 4;                         // between quarters, holds the divider
static const lv_coord_t QUARTER = (SCREEN - GAP) / 2;    // 178
static const lv_coord_t RING_SIZE = 356;                 // ring sits just inside the screen edge
static const lv_coord_t RING_WIDTH = 6;
static const lv_coord_t NUMBER_OFFSET = 78;              // number centre from screen centre, each axis
static const lv_coord_t CENTER_BUTTON = 40;

// How long the change indicator stays up after the knob stops turning.
static const uint32_t DELTA_HIDE_MS = 2000;

// LVGL arc angles start at 3 o'clock and run clockwise.
struct Seat {
    lv_color_t accent;
    lv_align_t corner;
    int sx, sy;           // which side of centre: -1 left/top, +1 right/bottom
    bool flipped;         // top seats face the other way across the table
    uint16_t ring_start;  // degrees
};

static const Seat SEATS[PLAYER_COUNT] = {
    {lv_color_hex(0xFFD23F), LV_ALIGN_TOP_LEFT,     -1, -1, true,  180},  // yellow
    {lv_color_hex(0x2EC4B6), LV_ALIGN_TOP_RIGHT,    +1, -1, true,  270},  // teal
    {lv_color_hex(0x9B5DE5), LV_ALIGN_BOTTOM_RIGHT, +1, +1, false,   0},  // purple
    {lv_color_hex(0xFF6FB5), LV_ALIGN_BOTTOM_LEFT,  -1, +1, false,  90},  // pink
};

struct Player {
    int life;
    int commander[PLAYER_COUNT];  // commander damage taken from each player
    int poison;
    int pending_delta;  // net change shown in this quarter since the knob started turning
    lv_obj_t *bg;
    lv_obj_t *ring;
    lv_obj_t *number;
    lv_obj_t *delta;
    lv_obj_t *poison_badge;  // drop and count under the life total, while poison > 0
};

static Player players[PLAYER_COUNT];
static int selected = -1;  // quarter, -1: none
enum View { VIEW_LIFE, VIEW_COMMANDER, VIEW_POISON };
static View view = VIEW_LIFE;
static int viewer = -1;    // commander view: whose damage is shown
static bool menu_open = false;

static lv_font_t flipped_75, flipped_54, flipped_20, flipped_drop;

static lv_timer_t *delta_timer;
static lv_obj_t *menu;
static lv_obj_t *center_icon;
static lv_obj_t *bat_body;
static lv_obj_t *bat_nub;
static lv_obj_t *bat_bars[3];
static lv_obj_t *bat_bolt;
static lv_obj_t *bat_text;

static lv_obj_t *make_box(lv_obj_t *parent) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t *make_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

// Sets a label's text, reversed for a seat that reads it upside down.
static void set_text(lv_obj_t *label, bool flipped, const char *fmt, int value) {
    char buf[16];
    snprintf(buf, sizeof buf, fmt, value);
    if (flipped) flipped_font_reverse(buf);
    lv_label_set_text(label, buf);
}

// Out at 0 life, lethal poison, or lethal commander damage from any one player.
static bool is_dead(int i) {
    if (players[i].life <= 0 || players[i].poison >= POISON_LETHAL) return true;
    for (int dmg : players[i].commander)
        if (dmg >= COMMANDER_LETHAL) return true;
    return false;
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

    bool big = value < 100;
    const lv_font_t *font = flipped ? (big ? &flipped_75 : &flipped_54) : (big ? &font_life_75 : &font_life_54);
    lv_obj_set_style_text_font(p.number, font, 0);
    set_text(p.number, flipped, "%d", value);

    // Poison badge just below the life total, as its player sees it.
    lv_coord_t number_half = font->line_height / 2 + 4 + lv_font_montserrat_20.line_height / 2;
    if (view == VIEW_LIFE && p.poison > 0) {
        lv_obj_set_style_text_font(p.poison_badge, flipped ? &flipped_drop : &font_drop_20, 0);
        lv_obj_set_style_text_color(p.poison_badge, dead ? COLOR_DEAD : COLOR_POISON, 0);
        set_text(p.poison_badge, flipped, POISON_DROP "%d", p.poison);
        lv_obj_align(p.poison_badge, LV_ALIGN_CENTER, s.sx * NUMBER_OFFSET,
                     s.sy * NUMBER_OFFSET + (flipped ? -number_half : number_half));
        lv_obj_clear_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
    }

    // Change indicator just above the number, as its reader sees it.
    if (p.pending_delta == 0) {
        lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_set_style_text_font(p.delta, flipped ? &flipped_20 : &lv_font_montserrat_20, 0);
    set_text(p.delta, flipped, "%+d", p.pending_delta);
    lv_obj_align(p.delta, LV_ALIGN_CENTER, s.sx * NUMBER_OFFSET,
                 s.sy * NUMBER_OFFSET + (flipped ? number_half : -number_half));
    lv_obj_clear_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
}

static void render_all() {
    for (int i = 0; i < PLAYER_COUNT; i++) render_player(i);
}

static void clear_deltas() {
    lv_timer_pause(delta_timer);
    for (auto &p : players) p.pending_delta = 0;
}

static void hide_delta(lv_timer_t *) {
    clear_deltas();
    render_all();
}

static void update_center_icon() {
    if (menu_open || view != VIEW_LIFE) lv_obj_clear_flag(center_icon, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(center_icon, LV_OBJ_FLAG_HIDDEN);
}

// Short tap (not the release of a long press): select a quarter, or deselect it.
static void on_quarter_clicked(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    lv_point_t pt;
    lv_indev_get_point(lv_indev_get_act(), &pt);
    selected = (selected == i) ? -1 : i;
    Serial.printf("tap (%d, %d): player %d, selected %d\n", pt.x, pt.y, i, selected);
    clear_deltas();
    render_all();
}

// Long press: show that player's commander damage. The centre button goes back.
static void on_quarter_long_pressed(lv_event_t *e) {
    view = VIEW_COMMANDER;
    viewer = (int)(intptr_t)lv_event_get_user_data(e);
    selected = -1;
    Serial.printf("commander view: player %d\n", viewer);
    clear_deltas();
    update_center_icon();
    render_all();
}

// Battery outline with three level bars and a terminal nub.
static lv_obj_t *make_battery_icon(lv_obj_t *parent) {
    lv_obj_t *icon = make_box(parent);
    lv_obj_set_size(icon, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(icon, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(icon, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(icon, 1, 0);

    bat_body = make_box(icon);
    lv_obj_set_size(bat_body, 38, 20);
    lv_obj_set_style_border_width(bat_body, 2, 0);
    lv_obj_set_style_radius(bat_body, 4, 0);
    lv_obj_set_style_pad_all(bat_body, 3, 0);
    lv_obj_set_style_pad_column(bat_body, 2, 0);
    lv_obj_set_flex_flow(bat_body, LV_FLEX_FLOW_ROW);

    for (auto &bar : bat_bars) {
        bar = make_box(bat_body);
        lv_obj_set_height(bar, LV_PCT(100));
        lv_obj_set_flex_grow(bar, 1);
        lv_obj_set_style_radius(bar, 1, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    }

    bat_bolt = make_label(bat_body, &lv_font_montserrat_14, COLOR_CHARGE);
    lv_obj_add_flag(bat_bolt, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_label_set_text(bat_bolt, LV_SYMBOL_CHARGE);
    lv_obj_center(bat_bolt);

    bat_nub = make_box(icon);
    lv_obj_set_size(bat_nub, 3, 8);
    lv_obj_set_style_radius(bat_nub, 1, 0);
    lv_obj_set_style_bg_opa(bat_nub, LV_OPA_COVER, 0);
    return icon;
}

// High (>60%): 3 bars, medium (>25%): 2 bars, low: 1 bar in red.
// Charging: green outline with a lightning bolt in place of the bars.
static void update_battery(lv_timer_t *) {
    battery_update();
    bool charging = battery_charging();
    int pct = battery_percent();
    int bars = charging ? 0 : pct > 60 ? 3 : pct > 25 ? 2 : 1;
    lv_color_t c = charging ? COLOR_CHARGE : bars == 1 ? COLOR_LOW : COLOR_DIM;
    lv_obj_set_style_border_color(bat_body, c, 0);
    lv_obj_set_style_bg_color(bat_nub, c, 0);
    for (int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(bat_bars[i], c, 0);
        lv_obj_set_style_bg_opa(bat_bars[i], i < bars ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
    if (charging) lv_obj_clear_flag(bat_bolt, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(bat_bolt, LV_OBJ_FLAG_HIDDEN);

    // The voltage reads high while charging, so the percentage means little then.
    if (charging) {
        lv_label_set_text(bat_text, "Charging");
        lv_obj_set_style_text_color(bat_text, COLOR_CHARGE, 0);
    } else {
        lv_label_set_text_fmt(bat_text, "%d%%", pct);
        lv_obj_set_style_text_color(bat_text, lv_color_white(), 0);
    }
}

static void set_menu_open(bool open) {
    menu_open = open;
    if (open) {
        clear_deltas();
        render_all();
        update_battery(nullptr);
        lv_obj_clear_flag(menu, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
    }
    update_center_icon();
}

static void set_view(View v) {
    view = v;
    selected = -1;
    clear_deltas();
    update_center_icon();
    render_all();
}

// Closes the menu, or goes back to the life view; otherwise opens the menu.
static void on_center_clicked(lv_event_t *) {
    if (menu_open) set_menu_open(false);
    else if (view != VIEW_LIFE) set_view(VIEW_LIFE);
    else set_menu_open(true);
}

static void on_poison(lv_event_t *) {
    set_menu_open(false);
    set_view(VIEW_POISON);
}

static void on_new_game(lv_event_t *) {
    for (auto &p : players) {
        p.life = STARTING_LIFE;
        p.poison = 0;
        for (int &dmg : p.commander) dmg = 0;
    }
    selected = -1;
    view = VIEW_LIFE;
    clear_deltas();
    render_all();
    set_menu_open(false);
}

static void make_menu_button(lv_obj_t *parent, const char *text, lv_coord_t y, lv_event_cb_t cb) {
    lv_obj_t *btn = make_box(parent);
    lv_obj_set_size(btn, 156, 46);
    lv_obj_set_style_radius(btn, 23, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_bg_color(btn, COLOR_SELECTED, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, y);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *label = make_label(btn, &lv_font_montserrat_20, lv_color_white());
    lv_label_set_text(label, text);
    lv_obj_center(label);
}

static void make_menu(lv_obj_t *scr) {
    // Covers the quarters and takes their taps while open.
    menu = make_box(scr);
    lv_obj_set_size(menu, SCREEN, SCREEN);
    lv_obj_set_style_bg_color(menu, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(menu, LV_OPA_COVER, 0);
    lv_obj_add_flag(menu, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *title = make_label(menu, &lv_font_montserrat_14, COLOR_DIM);
    lv_obj_set_style_text_letter_space(title, 1, 0);
    lv_label_set_text(title, "BATTERY");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -112);

    lv_obj_t *icon = make_battery_icon(menu);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -82);

    bat_text = make_label(menu, &lv_font_montserrat_20, lv_color_white());
    lv_obj_align(bat_text, LV_ALIGN_CENTER, 0, -52);

    make_menu_button(menu, "Poison", 66, on_poison);
    make_menu_button(menu, "New game", 122, on_new_game);
}

void life_ui_init() {
    flipped_font_init(&flipped_75, &font_life_75);
    flipped_font_init(&flipped_54, &font_life_54);
    flipped_font_init(&flipped_20, &lv_font_montserrat_20);
    flipped_font_init(&flipped_drop, &font_drop_20);
    flipped_drop.fallback = &flipped_20;

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Quarter backgrounds: tap to select. The round screen hides their outer corners.
    for (int i = 0; i < PLAYER_COUNT; i++) {
        lv_obj_t *bg = make_box(scr);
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
        lv_obj_t *line = make_box(scr);
        lv_obj_set_size(line, vertical ? 2 : SCREEN, vertical ? SCREEN : 2);
        lv_obj_center(line);
        lv_obj_set_style_bg_color(line, COLOR_DIVIDER, 0);
        lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    }

    // Accent ring: one arc per quarter, with a small gap where the divider meets the edge.
    for (int i = 0; i < PLAYER_COUNT; i++) {
        const Seat &s = SEATS[i];
        lv_obj_t *arc = lv_arc_create(scr);
        players[i].ring = arc;
        lv_obj_remove_style_all(arc);
        lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_size(arc, RING_SIZE, RING_SIZE);
        lv_obj_center(arc);
        lv_arc_set_bg_angles(arc, s.ring_start + 1, s.ring_start + 89);
        lv_obj_set_style_arc_width(arc, RING_WIDTH, LV_PART_MAIN);
        lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);
    }

    for (int i = 0; i < PLAYER_COUNT; i++) {
        const Seat &s = SEATS[i];
        Player &p = players[i];
        p.life = STARTING_LIFE;
        p.number = make_label(scr, &font_life_75, lv_color_white());
        lv_obj_align(p.number, LV_ALIGN_CENTER, s.sx * NUMBER_OFFSET, s.sy * NUMBER_OFFSET);
        p.delta = make_label(scr, &lv_font_montserrat_20, lv_color_white());
        lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);
        p.poison_badge = make_label(scr, &font_drop_20, COLOR_POISON);
        lv_obj_add_flag(p.poison_badge, LV_OBJ_FLAG_HIDDEN);
    }

    make_menu(scr);

    // Centre button, above the menu so it can also close it.
    lv_obj_t *center = make_box(scr);
    lv_obj_set_size(center, CENTER_BUTTON, CENTER_BUTTON);
    lv_obj_center(center);
    lv_obj_set_style_radius(center, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(center, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_bg_color(center, COLOR_SELECTED, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(center, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(center, lv_color_hex(0x6A6A6A), 0);
    lv_obj_set_style_border_width(center, 2, 0);
    lv_obj_add_flag(center, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(center, 10);  // easier to hit than it looks
    lv_obj_add_event_cb(center, on_center_clicked, LV_EVENT_CLICKED, nullptr);

    center_icon = make_label(center, &lv_font_montserrat_14, lv_color_white());
    lv_label_set_text(center_icon, LV_SYMBOL_CLOSE);
    lv_obj_center(center_icon);
    lv_obj_add_flag(center_icon, LV_OBJ_FLAG_HIDDEN);

    delta_timer = lv_timer_create(hide_delta, DELTA_HIDE_MS, nullptr);
    lv_timer_pause(delta_timer);

    render_all();
    update_battery(nullptr);
    lv_timer_create(update_battery, 5000, nullptr);
}

void life_ui_adjust(int delta) {
    if (menu_open || selected < 0) return;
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
    lv_timer_reset(delta_timer);
    lv_timer_resume(delta_timer);
    render_all();
}
