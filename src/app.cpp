#include "app.h"
#include <Arduino.h>
#include <lvgl.h>
#include "battery.h"
#include "game_fonts.h"
#include "history.h"
#include "memory_gauge.h"
#include "mtg1.h"
#include "mtg2.h"
#include "mtg4.h"
#include "riftbound.h"
#include "tools_ui.h"
#include "ygo.h"
#include "ui_common.h"

enum Mode { MODE_MTG1, MODE_MTG2, MODE_MTG4, MODE_RIFTBOUND, MODE_DIGIMON, MODE_YGO, MODE_COUNT };
enum Page { PAGE_HOME, PAGE_MTG, PAGE_GAME };

static const lv_coord_t PAGE_BUTTON_W = 200;
static const lv_coord_t PAGE_BUTTON_H = 48;
static const lv_coord_t PAGE_ROW = 58;
static const lv_coord_t HOME_ROW = 54;      // four games on the home page
static const lv_coord_t MENU_BUTTON_W = 128;
static const lv_coord_t MENU_BUTTON_H = 44;
static const lv_coord_t MENU_COLUMN = 94;  // button centre from the screen centre
static const lv_coord_t MENU_ROW = 56;

static Page page = PAGE_HOME;
static Mode mode = MODE_MTG4;
static bool menu_open = false;

static lv_obj_t *home_page;
static lv_obj_t *mtg_page;
static lv_obj_t *game_screens[MODE_COUNT];
static lv_obj_t *menu;
static lv_obj_t *menu_buttons;  // rebuilt for the game each time the menu opens
static lv_obj_t *center;
static lv_obj_t *center_icon;

static bool is_mtg(Mode m) {
    return m == MODE_MTG1 || m == MODE_MTG2 || m == MODE_MTG4;
}

// ---- Battery: an outline with level bars, and the percentage beside it ----

struct BatteryWidget {
    lv_obj_t *body, *nub, *bars[3], *text;
};

static BatteryWidget batteries[2];  // home page and menu

static void make_battery(lv_obj_t *parent, lv_coord_t y, BatteryWidget &b) {
    lv_obj_t *row = make_box(parent);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 1, 0);
    lv_obj_align(row, LV_ALIGN_CENTER, 0, y);

    b.body = make_box(row);
    lv_obj_set_size(b.body, 38, 20);
    lv_obj_set_style_border_width(b.body, 2, 0);
    lv_obj_set_style_radius(b.body, 4, 0);
    lv_obj_set_style_pad_all(b.body, 3, 0);
    lv_obj_set_style_pad_column(b.body, 2, 0);
    lv_obj_set_flex_flow(b.body, LV_FLEX_FLOW_ROW);
    for (auto &bar : b.bars) {
        bar = make_box(b.body);
        lv_obj_set_height(bar, LV_PCT(100));
        lv_obj_set_flex_grow(bar, 1);
        lv_obj_set_style_radius(bar, 1, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    }
    b.nub = make_box(row);
    lv_obj_set_size(b.nub, 3, 8);
    lv_obj_set_style_radius(b.nub, 1, 0);
    lv_obj_set_style_bg_opa(b.nub, LV_OPA_COVER, 0);

    b.text = make_label(row, &lv_font_montserrat_20, lv_color_white());
    lv_obj_set_style_pad_left(b.text, 9, 0);
}

// High (>60%): 3 bars, medium (>25%): 2 bars, low: 1 bar in red. While charging, everything is
// green and a lightning bolt follows the percentage.
static void render_battery(BatteryWidget &b, int pct, bool charging) {
    int bars = pct > 60 ? 3 : pct > 25 ? 2 : 1;
    lv_color_t c = charging ? COLOR_CHARGE : bars == 1 ? COLOR_LOW : COLOR_DIM;
    lv_obj_set_style_border_color(b.body, c, 0);
    lv_obj_set_style_bg_color(b.nub, c, 0);
    for (int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(b.bars[i], c, 0);
        lv_obj_set_style_bg_opa(b.bars[i], i < bars ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
    if (charging) lv_label_set_text_fmt(b.text, "%d%% " LV_SYMBOL_CHARGE, pct);
    else lv_label_set_text_fmt(b.text, "%d%%", pct);
    lv_obj_set_style_text_color(b.text, charging ? COLOR_CHARGE : lv_color_white(), 0);
}

static void render_batteries() {
    int pct = battery_percent();
    bool charging = battery_charging();
    for (auto &b : batteries) render_battery(b, pct, charging);
}

static void update_battery(lv_timer_t *) {
    battery_update();
    render_batteries();
}

// ---- What each game does ----

static void mode_adjust(int delta) {
    switch (mode) {
        case MODE_MTG1: mtg1_adjust(delta); break;
        case MODE_MTG2: mtg2_adjust(delta); break;
        case MODE_MTG4: mtg4_adjust(delta); break;
        case MODE_RIFTBOUND: riftbound_adjust(delta); break;
        case MODE_DIGIMON: memory_gauge_adjust(delta); break;
        case MODE_YGO: ygo_adjust(delta); break;
        default: break;
    }
}

static void mode_deselect() {
    switch (mode) {
        case MODE_MTG1: mtg1_deselect(); break;
        case MODE_MTG2: mtg2_deselect(); break;
        case MODE_MTG4: mtg4_deselect(); break;
        case MODE_RIFTBOUND: riftbound_deselect(); break;
        case MODE_YGO: ygo_deselect(); break;
        default: break;
    }
}

static void mode_new_game() {
    switch (mode) {
        case MODE_MTG1: mtg1_new_game(); break;
        case MODE_MTG2: mtg2_new_game(); break;
        case MODE_MTG4: mtg4_new_game(); break;
        case MODE_RIFTBOUND: riftbound_reset(); break;
        case MODE_DIGIMON: memory_gauge_reset(); break;
        case MODE_YGO: ygo_new_game(); break;
        default: break;
    }
    if (is_mtg(mode)) tools_ui_reset_all();
}

// A view inside the game that the centre button leaves (poison or commander damage).
static bool mode_in_subview() {
    if (mode == MODE_MTG2) return mtg2_in_subview();
    if (mode == MODE_MTG4) return mtg4_in_subview();
    return false;
}

static void mode_back() {
    if (mode == MODE_MTG2) mtg2_back();
    if (mode == MODE_MTG4) mtg4_back();
}

// ---- Pages ----

void app_refresh_center() {
    if (page != PAGE_GAME) {
        lv_obj_add_flag(center, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_clear_flag(center, LV_OBJ_FLAG_HIDDEN);
    // A cross while the button closes something; plain while it opens the menu.
    bool closes = menu_open || tools_ui_current() != TOOL_NONE || history_screen_is_open() || mode_in_subview();
    if (closes) lv_obj_clear_flag(center_icon, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(center_icon, LV_OBJ_FLAG_HIDDEN);
}

static void close_menu() {
    menu_open = false;
    lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
}

static void show_page(Page p) {
    close_menu();
    tools_ui_close();
    history_screen_hide();
    if (page == PAGE_GAME) {
        if (mode_in_subview()) mode_back();  // come back to the life totals
        mode_deselect();
    }
    page = p;
    for (int m = 0; m < MODE_COUNT; m++) {
        if (p == PAGE_GAME && m == mode) lv_obj_clear_flag(game_screens[m], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(game_screens[m], LV_OBJ_FLAG_HIDDEN);
    }
    if (p == PAGE_HOME) lv_obj_clear_flag(home_page, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(home_page, LV_OBJ_FLAG_HIDDEN);
    if (p == PAGE_MTG) lv_obj_clear_flag(mtg_page, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(mtg_page, LV_OBJ_FLAG_HIDDEN);
    if (p == PAGE_HOME) render_batteries();
    app_refresh_center();
}

// A game keeps its state while you're away from it: New game in its menu starts over.
static void start_mode(Mode m) {
    Serial.printf("app: start mode %d\n", m);
    mode = m;
    show_page(PAGE_GAME);
}

static void on_mode_button(lv_event_t *e) {
    start_mode((Mode)(intptr_t)lv_event_get_user_data(e));
}

static void on_magic(lv_event_t *) { show_page(PAGE_MTG); }
static void on_back_home(lv_event_t *) { show_page(PAGE_HOME); }

// ---- The game menu ----

static void open_tool(Tool t) {
    close_menu();
    tools_ui_open(t);
    app_refresh_center();
}

static void on_mana(lv_event_t *) { open_tool(TOOL_MANA); }
static void on_tokens(lv_event_t *) { open_tool(TOOL_TOKENS); }
static void on_scute(lv_event_t *) { open_tool(TOOL_SCUTE); }

static void on_poison(lv_event_t *) {
    close_menu();
    if (mode == MODE_MTG1) mtg1_show_poison();
    if (mode == MODE_MTG2) mtg2_show_poison();
    if (mode == MODE_MTG4) mtg4_show_poison();
    app_refresh_center();
}

static void on_history(lv_event_t *) {
    close_menu();
    if (mode == MODE_MTG1) mtg1_show_history();
    if (mode == MODE_MTG2) mtg2_show_history();
    if (mode == MODE_YGO) ygo_show_history();
    app_refresh_center();
}

static void on_new_game(lv_event_t *) {
    Serial.printf("app: new game, mode %d\n", mode);
    close_menu();
    mode_new_game();
    app_refresh_center();
}

static void on_home(lv_event_t *) { show_page(PAGE_HOME); }

// Slots: columns -1/+1 beside the centre button, rows -1, 0, +1; column 0 is a wide button.
static void add_menu_button(const char *text, int col, int row, lv_event_cb_t cb) {
    lv_coord_t w = col == 0 ? 156 : MENU_BUTTON_W;
    lv_obj_t *btn = make_button(menu_buttons, text, w, MENU_BUTTON_H, cb);
    lv_obj_align(btn, LV_ALIGN_CENTER, col * MENU_COLUMN, row * MENU_ROW);
}

static void open_menu() {
    mode_deselect();
    lv_obj_clean(menu_buttons);
    if (is_mtg(mode)) {
        add_menu_button("Mana", -1, -1, on_mana);
        add_menu_button("Tokens", 1, -1, on_tokens);
        if (mode == MODE_MTG1) add_menu_button("History", -1, 0, on_history);
        else add_menu_button("Poison", -1, 0, on_poison);
        add_menu_button("Scute", 1, 0, on_scute);
        add_menu_button("New game", -1, 1, on_new_game);
        add_menu_button("Home", 1, 1, on_home);
        if (mode == MODE_MTG1) add_menu_button("Poison", 0, 2, on_poison);
        if (mode == MODE_MTG2) add_menu_button("History", 0, 2, on_history);
    } else {
        if (mode == MODE_YGO) add_menu_button("History", 0, -1, on_history);
        add_menu_button("New game", -1, 0, on_new_game);
        add_menu_button("Home", 1, 0, on_home);
    }
    render_batteries();
    menu_open = true;
    lv_obj_clear_flag(menu, LV_OBJ_FLAG_HIDDEN);
}

// Closes whatever is open over the game, or leaves a view inside it; otherwise opens the menu.
static void on_center_clicked(lv_event_t *) {
    if (page != PAGE_GAME) return;
    if (menu_open) close_menu();
    else if (tools_ui_current() != TOOL_NONE) tools_ui_close();
    else if (history_screen_is_open()) history_screen_hide();
    else if (mode_in_subview()) mode_back();
    else open_menu();
    app_refresh_center();
}

// Holding the centre button on a counter's screen resets that counter.
static void on_center_long_pressed(lv_event_t *) {
    if (page == PAGE_GAME && !menu_open && tools_ui_current() != TOOL_NONE) tools_ui_reset();
}

static lv_obj_t *make_page(lv_obj_t *scr, const char *title, lv_coord_t title_y = -126) {
    lv_obj_t *p = make_screen(scr);
    make_title(p, title, title_y);
    return p;
}

static void add_page_button(lv_obj_t *p, const char *text, lv_coord_t y, lv_event_cb_t cb, void *data = nullptr) {
    lv_obj_t *btn = make_button(p, text, PAGE_BUTTON_W, PAGE_BUTTON_H, cb, data);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, y);
}

void app_init() {
    game_fonts_init();
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Game screens, then what opens over them: counters, history, menu.
    for (int m = 0; m < MODE_COUNT; m++) game_screens[m] = make_screen(scr);
    mtg1_build(game_screens[MODE_MTG1]);
    mtg2_build(game_screens[MODE_MTG2]);
    mtg4_build(game_screens[MODE_MTG4]);
    riftbound_build(game_screens[MODE_RIFTBOUND]);
    memory_gauge_build(game_screens[MODE_DIGIMON]);
    ygo_build(game_screens[MODE_YGO]);
    tools_ui_init(scr);
    history_screen_build(scr);

    menu = make_screen(scr);
    make_battery(menu, -118, batteries[1]);
    menu_buttons = make_box(menu);
    lv_obj_set_size(menu_buttons, SCREEN, SCREEN);

    // Home: choose a game. Magic: choose how many players.
    home_page = make_page(scr, "SPINDOWN", -136);
    add_page_button(home_page, "Magic", -3 * HOME_ROW / 2, on_magic);
    add_page_button(home_page, "Yu-Gi-Oh!", -HOME_ROW / 2, on_mode_button, (void *)(intptr_t)MODE_YGO);
    add_page_button(home_page, "Riftbound", HOME_ROW / 2, on_mode_button, (void *)(intptr_t)MODE_RIFTBOUND);
    add_page_button(home_page, "Digimon", 3 * HOME_ROW / 2, on_mode_button, (void *)(intptr_t)MODE_DIGIMON);
    make_battery(home_page, 134, batteries[0]);

    mtg_page = make_page(scr, "MAGIC");
    add_page_button(mtg_page, "1 player", -PAGE_ROW, on_mode_button, (void *)(intptr_t)MODE_MTG1);
    add_page_button(mtg_page, "2 players", 0, on_mode_button, (void *)(intptr_t)MODE_MTG2);
    add_page_button(mtg_page, "4 players", PAGE_ROW, on_mode_button, (void *)(intptr_t)MODE_MTG4);
    lv_obj_t *back = make_button(mtg_page, "Back", MENU_BUTTON_W, MENU_BUTTON_H, on_back_home);
    lv_obj_align(back, LV_ALIGN_CENTER, 0, 122);

    // Centre button, on top of everything so it can close what is open.
    center = make_box(scr);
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
    lv_obj_add_event_cb(center, on_center_clicked, LV_EVENT_SHORT_CLICKED, nullptr);
    lv_obj_add_event_cb(center, on_center_long_pressed, LV_EVENT_LONG_PRESSED, nullptr);
    center_icon = make_label(center, &lv_font_montserrat_14, lv_color_white());
    lv_label_set_text(center_icon, LV_SYMBOL_CLOSE);
    lv_obj_center(center_icon);

    show_page(PAGE_HOME);
    lv_timer_create(update_battery, 5000, nullptr);
}

void app_adjust(int delta) {
    if (page != PAGE_GAME || menu_open) return;
    if (tools_ui_current() != TOOL_NONE) tools_ui_adjust(delta);
    else if (history_screen_is_open()) history_screen_scroll(delta);
    else mode_adjust(delta);
}
