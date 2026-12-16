#pragma once

// Pages and navigation: the home page (choose a game), the Magic page (choose how many
// players), each game's screen, its menu (opened with the centre button) and the counters.

void app_init();

// Knob clicks, passed to whatever is on screen.
void app_adjust(int delta);

// Call after a game changes what the centre button does (for example, a commander view opens).
void app_refresh_center();
