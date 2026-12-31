#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// The buttons and the 8x8 icons. Draw them through here: a sprite header included by several .cpp files puts a copy
// of its bitmaps into flash for each of them.

enum class Button : uint8_t {
    Do,   // BTN_DO: B, or A if they are swapped
    Turn, // BTN_TURN: the other one
    Start,
    Select,
};
void drawButton(Button button, int x, int y);

#define ICON_DYNAMITE ENTITY_TYPE_COUNT
#define ICON_DEMOLISH (ENTITY_TYPE_COUNT + 1)
#define ICON_COUNT (ENTITY_TYPE_COUNT + 2)
// `icon`: a machine (ENTITY_*) or ICON_*.
void drawIcon(uint8_t icon, int x, int y);

// Text in the built-in 5x7 font (y = the top of the glyphs); the game's small font stays the current one.
void bigText(int x, int y, const char *s, uint8_t c);
int bigTextWidth(const char *s);
// Small arrows on the right edge of a list `h` pixels high: there is more above, or below.
void drawListArrows(int y, int h, bool above, bool below);
