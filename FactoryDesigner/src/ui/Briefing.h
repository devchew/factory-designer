#pragma once

// What the level is about: its name, text and order, over its map. It shows when a level opens, and from the menu.
void openBriefing(bool newLevel); // newLevel: BTN_TURN goes back to the list of levels instead of closing it
bool briefingOpen();
void updateBriefing(); // reads buttons while briefingOpen()
void drawBriefing();
bool briefingOfNewLevel(); // as it was opened
