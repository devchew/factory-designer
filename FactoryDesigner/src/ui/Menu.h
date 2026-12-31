#pragma once
#include <stdint.h>

// The menu: START opens it over the game, BTN_TURN or START closes it, BTN_DO picks. The briefing, clear the
// factory and the list of levels (both ask if there is a factory to lose), alt mode, swap A/B, sound, music. The game waits while it is open.
bool menuOpen();
void openMenu();
void updateMenu(); // reads buttons while menuOpen()
void drawMenu();
