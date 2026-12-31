#pragma once

// The title screen: the game's name over a small factory that works by itself, on the game's own map and
// entities (scenes/intro.chgscr is its sketch). START leaves it for the game (startGame), SELECT opens the list of levels (Levels.h) over it.

void openTitle(); // overwrites the map and the entities
bool titleOpen();
void updateTitle(); // once a frame, instead of updateUi
void drawTitle();   // the whole screen, the factory too
