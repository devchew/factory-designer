#pragma once

// The list of the levels on the SD card, opened from the title screen. For now it only shows them (PLAN.md, stage 2).

void openLevels(); // reads the card anew
bool levelsOpen();
void updateLevels(); // once a frame while open
// What the screen needs from the card. Between gfx_wait() and the next flush, before drawLevels.
void levelsReadCard();
void drawLevels(); // the whole screen
