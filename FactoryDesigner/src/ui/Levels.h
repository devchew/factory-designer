#pragma once

// The list of the levels on the SD card, and the way into one of them. The whole screen; the title or the game it was
// opened from is over.

void openLevels();     // reads the card anew
void openNextLevel();  // the one after the level being played, without showing the list, if nothing is wrong with it
bool hasNextLevel();
bool levelsOpen();
void updateLevels(); // once a frame while open
// What the screen needs from the card, and a level that was picked: it starts, and the list is no longer open. Between
// gfx_wait() and the next flush, before drawLevels.
void levelsReadCard();
void drawLevels(); // the whole screen
