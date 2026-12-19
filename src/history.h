#pragma once
#include <lvgl.h>
#include <stdint.h>

// Life history: each change to a player's life, oldest first. One continuous turn of the knob
// on one player is one entry, so "-1 -1 -1" is recorded as "-3".

static const int HISTORY_MAX = 60;  // the oldest entries are dropped after this many

struct HistoryEntry {
    int8_t player;
    int32_t change;
    int32_t total;  // life after the change
};

struct History {
    HistoryEntry entries[HISTORY_MAX];
    int count;
    bool open;  // the last entry can still grow
};

void history_clear(History &h);

// Records a life change. It joins the last entry while that entry is open and for the same
// player; an entry that comes back to 0 is removed.
void history_add(History &h, int player, int change, int total);

// Ends the current entry: the next change starts a new one.
void history_close(History &h);

// The history screen: newest at the top. With two players, the first player's changes are in
// the left column and the second's in the right, each in its player's colour.
void history_screen_build(lv_obj_t *parent);
void history_screen_show(const History &h, int players, const lv_color_t *colors);
void history_screen_hide();
bool history_screen_is_open();

// Knob clicks scroll the list, clockwise toward older entries.
void history_screen_scroll(int delta);
