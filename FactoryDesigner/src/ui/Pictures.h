#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// The buttons and the 8x8 icons. Draw them through here: a sprite header included by several .cpp files puts a copy
// of its bitmaps into flash for each of them.

enum class Button : uint8_t {
    Do,   // BTN_DO: A, or B if they are swapped
    Turn, // BTN_TURN: the other one
    Start,
    Select,
};
void drawButton(Button button, int x, int y);

#define ICON_DEMOLISH ENTITY_TYPE_COUNT
#define ICON_COUNT (ENTITY_TYPE_COUNT + 1)
// `icon`: a machine (ENTITY_*) or ICON_*.
void drawIcon(uint8_t icon, int x, int y);

// Text in the built-in 5x7 font (y = the top of the glyphs); the game's small font stays the current one.
void bigText(int x, int y, const char *s, uint8_t c);
int bigTextWidth(const char *s);
// The same in lines of LEVEL_TEXT_COLS characters, broken between words.
void bigTextWrapped(int x, int y, const char *s, uint8_t c);

// A box with a title, nearly as wide as the screen: 19 characters of the 5x7 font, from WINDOW_X + 5.
#define WINDOW_X 2
#define WINDOW_W 124
void drawWindow(int y, int h, const char *title);

// What the buttons do, along the bottom of the screen: the bar, then each of them.
#define HINTS_Y 116
void drawHintBar();
void drawHint(Button button, int x, const char *text);

// Three stars, or coins, `rating` of them full; RATING_W wide.
enum class Rating : uint8_t { Stars, Coins };
#define RATING_W 28
void drawRating(Rating kind, uint8_t rating, int x, int y);

// Small arrows on the right edge of a list `h` pixels high: there is more above, or below.
void drawListArrows(int y, int h, bool above, bool below);
