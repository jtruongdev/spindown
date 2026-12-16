#pragma once

void battery_init();

// Take a new voltage reading. Call every 5 seconds: the plug-in check assumes that spacing.
void battery_update();

// Approximate charge, 0-100, from the smoothed voltage (less the charger's lift while charging).
int battery_percent();

// True while connected to a computer's USB, or while the voltage shows a charger.
bool battery_charging();
