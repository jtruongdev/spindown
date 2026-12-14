#include "tools_ui.h"
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "memory_gauge.h"
#include "riftbound.h"
#include "ui_common.h"

LV_FONT_DECLARE(font_memory_150);  // up to two digits
LV_FONT_DECLARE(font_life_75);     // up to two digits, in a wedge; up to four in the Scute Swarm count
LV_FONT_DECLARE(font_life_54);

static const lv_coord_t CENTER = SCREEN / 2;
static const lv_coord_t WEDGE_SIZE = 344;   // selection highlight diameter, just inside the ring
static const lv_coord_t WEDGE_HOLE = 26;    // highlight and dividers stop short of the centre button

// ---- Wheels: the screen split into equal wedges, one count each ----

struct Segment {
    const char *name;
    lv_color_t color;
};

static const int MAX_SEGMENTS = 6;

struct Wheel {
    const Segment *segs;
    int n;
    int start;                   // where the first wedge begins, degrees (0 at 3 o'clock, clockwise)
    int max;                     // highest count
    lv_coord_t number_r;         // distance of each count from the screen centre
    const lv_font_t *name_font;  // wedge name, under its count
    int counts[MAX_SEGMENTS];
    int selected;                // -1: none
    lv_obj_t *screen;
    lv_obj_t *highlight;
    lv_obj_t *numbers[MAX_SEGMENTS];
    lv_obj_t *names[MAX_SEGMENTS];
    lv_point_t dividers[MAX_SEGMENTS][2];
};

// Mana: white at the top, then clockwise blue, black, red, green and colourless.
static const Segment MANA[] = {
    {"W", lv_color_hex(0xFFF4C7)}, {"U", lv_color_hex(0x3B8FE0)}, {"B", lv_color_hex(0x9D7FB5)},
    {"R", lv_color_hex(0xE5483A)}, {"G", lv_color_hex(0x3BAA5C)}, {"C", lv_color_hex(0xBDBDBD)},
};

// Tokens: tapped at the top, then clockwise summoning sick and untapped.
enum { TOKENS_TAPPED, TOKENS_SICK, TOKENS_UNTAPPED };
static const Segment TOKENS[] = {
    {"Tapped", lv_color_hex(0x7A8CA5)},
    {"Summoning sick", lv_color_hex(0xF5A623)},
    {"Untapped", lv_color_hex(0x4CC26B)},
};

static Wheel mana = {MANA, 6, -120, 99, 100, &lv_font_montserrat_20};
static Wheel tokens = {TOKENS, 3, -150, 999, 92, &lv_font_montserrat_14};

// ---- Scute Swarm: one count, doubled by a button ----

static const int SCUTE_MAX = 999999;
static const lv_color_t COLOR_SCUTE = lv_color_hex(0x8FBF3F);
static int scute_count;
static lv_obj_t *scute_screen;
static lv_obj_t *scute_number;

static lv_obj_t *memory_screen;
static lv_obj_t *riftbound_screen;

static Tool current = TOOL_NONE;

static lv_obj_t *make_screen(lv_obj_t *parent) {
    lv_obj_t *s = make_box(parent);
    lv_obj_set_size(s, SCREEN, SCREEN);
    lv_obj_set_style_bg_color(s, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    return s;
}

static void render_wheel(Wheel &w) {
    int span = 360 / w.n;
    if (w.selected >= 0) {
        int a = w.start + w.selected * span;
        set_arc_angles(w.highlight, a, a + span);
        lv_obj_clear_flag(w.highlight, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(w.highlight, LV_OBJ_FLAG_HIDDEN);
    }

    for (int i = 0; i < w.n; i++) {
        int v = w.counts[i];
        // Wide wedges (tokens) have room for the bigger digits.
        const lv_font_t *font = (w.n <= 3 && v < 100) ? &font_life_75 : &font_life_54;
        lv_obj_set_style_text_font(w.numbers[i], font, 0);
        lv_label_set_text_fmt(w.numbers[i], "%d", v);

        float mid = (w.start + (i + 0.5f) * span) * (float)M_PI / 180;
        lv_coord_t x = (lv_coord_t)lroundf(w.number_r * cosf(mid));
        lv_coord_t y = (lv_coord_t)lroundf(w.number_r * sinf(mid));
        lv_obj_align(w.numbers[i], LV_ALIGN_CENTER, x, y);
        lv_coord_t below = font->line_height / 2 + 4 + w.name_font->line_height / 2;
        lv_obj_align(w.names[i], LV_ALIGN_CENTER, x, y + below);
    }
}

static void on_wheel_clicked(lv_event_t *e) {
    Wheel &w = *(Wheel *)lv_event_get_user_data(e);
    lv_point_t p;
    lv_indev_get_point(lv_indev_get_act(), &p);
    float dx = p.x - CENTER, dy = p.y - CENTER;
    if (dx * dx + dy * dy < WEDGE_HOLE * WEDGE_HOLE) return;

    int span = 360 / w.n;
    float angle = atan2f(dy, dx) * 180 / (float)M_PI - w.start;
    int i = ((int)floorf(angle) % 360 + 360) % 360 / span;
    w.selected = (w.selected == i) ? -1 : i;
    Serial.printf("wheel tap (%d, %d): wedge %d, selected %d\n", p.x, p.y, i, w.selected);
    render_wheel(w);
}

static void build_wheel(lv_obj_t *parent, Wheel &w) {
    int span = 360 / w.n;
    w.selected = -1;
    w.screen = make_screen(parent);
    lv_obj_add_event_cb(w.screen, on_wheel_clicked, LV_EVENT_SHORT_CLICKED, &w);

    w.highlight = make_arc(w.screen, WEDGE_SIZE, WEDGE_SIZE / 2 - WEDGE_HOLE, 0, span, COLOR_SELECTED);
    lv_obj_add_flag(w.highlight, LV_OBJ_FLAG_HIDDEN);

    for (int i = 0; i < w.n; i++) {
        int a = w.start + i * span;
        make_arc(w.screen, RING_SIZE, RING_WIDTH, a + 1, a + span - 1, w.segs[i].color);

        // Divider along the wedge's first edge.
        float rad = a * (float)M_PI / 180;
        lv_coord_t outer = WEDGE_SIZE / 2;
        w.dividers[i][0] = {(lv_coord_t)lroundf(CENTER + WEDGE_HOLE * cosf(rad)), (lv_coord_t)lroundf(CENTER + WEDGE_HOLE * sinf(rad))};
        w.dividers[i][1] = {(lv_coord_t)lroundf(CENTER + outer * cosf(rad)), (lv_coord_t)lroundf(CENTER + outer * sinf(rad))};
        lv_obj_t *line = lv_line_create(w.screen);
        lv_obj_remove_style_all(line);
        lv_obj_set_style_line_width(line, 2, 0);
        lv_obj_set_style_line_color(line, COLOR_DIVIDER, 0);
        lv_line_set_points(line, w.dividers[i], 2);

        w.numbers[i] = make_label(w.screen, &font_life_54, lv_color_white());
        w.names[i] = make_label(w.screen, w.name_font, w.segs[i].color);
        lv_label_set_text(w.names[i], w.segs[i].name);
    }
    render_wheel(w);
}

static void render_scute() {
    char buf[12];
    snprintf(buf, sizeof buf, "%d", scute_count);
    size_t digits = strlen(buf);
    const lv_font_t *font = digits <= 2 ? &font_memory_150 : digits <= 4 ? &font_life_75 : &font_life_54;
    lv_obj_set_style_text_font(scute_number, font, 0);
    lv_label_set_text(scute_number, buf);
}

static void on_double(lv_event_t *) {
    scute_count = scute_count > SCUTE_MAX / 2 ? SCUTE_MAX : scute_count * 2;
    render_scute();
}

static void build_scute(lv_obj_t *parent) {
    scute_screen = make_screen(parent);
    make_arc(scute_screen, RING_SIZE, RING_WIDTH, 0, 360, COLOR_SCUTE);

    // The count sits above the centre button, the Double button below it.
    scute_number = make_label(scute_screen, &font_memory_150, lv_color_white());
    lv_obj_align(scute_number, LV_ALIGN_CENTER, 0, -78);

    lv_obj_t *btn = make_button(scute_screen, "Double", 140, 50, on_double);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 76);

    lv_obj_t *title = make_label(scute_screen, &lv_font_montserrat_14, COLOR_SCUTE);
    lv_obj_set_style_text_letter_space(title, 1, 0);
    lv_label_set_text(title, "SCUTE SWARM");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 128);

    render_scute();
}

static lv_obj_t *screen_of(Tool t) {
    switch (t) {
        case TOOL_MANA: return mana.screen;
        case TOOL_SCUTE: return scute_screen;
        case TOOL_TOKENS: return tokens.screen;
        case TOOL_MEMORY: return memory_screen;
        case TOOL_RIFTBOUND: return riftbound_screen;
        default: return nullptr;
    }
}

// Start of your turn: everything untaps and summoning sickness wears off.
static void on_new_turn(lv_event_t *) {
    int &untapped = tokens.counts[TOKENS_UNTAPPED];
    untapped = constrain(untapped + tokens.counts[TOKENS_TAPPED] + tokens.counts[TOKENS_SICK], 0, tokens.max);
    tokens.counts[TOKENS_TAPPED] = tokens.counts[TOKENS_SICK] = 0;
    render_wheel(tokens);
}

void tools_ui_init(lv_obj_t *parent) {
    build_wheel(parent, mana);
    build_wheel(parent, tokens);
    // At the bottom, over the line between summoning sick and untapped, below their names.
    lv_obj_t *new_turn = make_button(tokens.screen, "New turn", 124, 38, on_new_turn);
    lv_obj_align(new_turn, LV_ALIGN_CENTER, 0, 136);
    build_scute(parent);
    memory_screen = make_screen(parent);
    memory_gauge_build(memory_screen);
    riftbound_screen = make_screen(parent);
    riftbound_build(riftbound_screen);
}

void tools_ui_open(Tool tool) {
    tools_ui_close();
    current = tool;
    mana.selected = tokens.selected = -1;
    render_wheel(mana);
    render_wheel(tokens);
    riftbound_deselect();
    if (lv_obj_t *s = screen_of(tool)) lv_obj_clear_flag(s, LV_OBJ_FLAG_HIDDEN);
}

void tools_ui_close() {
    if (lv_obj_t *s = screen_of(current)) lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
    current = TOOL_NONE;
}

Tool tools_ui_current() {
    return current;
}

void tools_ui_adjust(int delta) {
    Wheel *w = current == TOOL_MANA ? &mana : current == TOOL_TOKENS ? &tokens : nullptr;
    if (w) {
        if (w->selected < 0) return;
        int &c = w->counts[w->selected];
        c = constrain(c + delta, 0, w->max);
        render_wheel(*w);
    } else if (current == TOOL_SCUTE) {
        scute_count = constrain(scute_count + delta, 0, SCUTE_MAX);
        render_scute();
    } else if (current == TOOL_MEMORY) {
        memory_gauge_adjust(delta);
    } else if (current == TOOL_RIFTBOUND) {
        riftbound_adjust(delta);
    }
}

static void reset_wheel(Wheel &w) {
    for (int &c : w.counts) c = 0;
    w.selected = -1;
    render_wheel(w);
}

void tools_ui_reset() {
    if (current == TOOL_MANA) reset_wheel(mana);
    else if (current == TOOL_TOKENS) reset_wheel(tokens);
    else if (current == TOOL_SCUTE) {
        scute_count = 0;
        render_scute();
    } else if (current == TOOL_MEMORY) {
        memory_gauge_reset();
    } else if (current == TOOL_RIFTBOUND) {
        riftbound_reset();
    }
}

void tools_ui_reset_other_games() {
    memory_gauge_reset();
    riftbound_reset();
}

bool tools_ui_is_other_game(Tool tool) {
    return tool == TOOL_MEMORY || tool == TOOL_RIFTBOUND;
}

void tools_ui_reset_all() {
    reset_wheel(mana);
    reset_wheel(tokens);
    scute_count = 0;
    render_scute();
}
