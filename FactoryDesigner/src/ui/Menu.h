#pragma once
#include <stdint.h>

// The menu: START opens it over the game, BTN_TURN (A) or START closes it, BTN_DO (B) picks. Clear the factory (BTN_DO
// twice), alt mode, swap A/B, sound, music. The game waits while it is open.
bool menuOpen();
void openMenu();
void updateMenu(); // reads buttons while menuOpen()
void drawMenu();
