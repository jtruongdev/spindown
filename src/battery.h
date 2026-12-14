#pragma once

void battery_init();

// Take a new voltage reading. Call every few seconds.
void battery_update();

// Approximate charge, 0-100, from the last reading.
int battery_percent();

// Best guess from the voltage trend: true while the battery seems to be charging.
bool battery_charging();
