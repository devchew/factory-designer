#include "Pictures.h"
#include <string.h>
#include "../level/Level.h"
#include "../sprites/icons.h"
#include "../sprites/ui.h"

#define BUTTON_W 16 // all four pictures are this size
#define BUTTON_H 10

void drawButton(Button button, int x, int y) {
    const uint8_t *sprite;
    if (button == Button::Start) {
        sprite = SPR_BUTTON_START;
    } else if (button == Button::Select) {
        sprite = SPR_BUTTON_SELECT;
    } else {
        sprite = (button == Button::Do) == swapAB ? SPR_BUTTON_B : SPR_BUTTON_A;
    }
    gfx_blit(sprite, x, y, BUTTON_W, BUTTON_H, SPRITE_TRANSPARENT);
}

static const uint8_t *const ICONS[] = {
    nullptr,       // ENTITY_NONE
    SPR_CONVEYOR,  // ENTITY_CONVEYOR
    SPR_DRILL,     // ENTITY_DRILL
    SPR_SMELTER,   // ENTITY_SMELTER
    nullptr,       // ENTITY_RAMP: never picked
    SPR_CRUSHER,   // ENTITY_CRUSHER
    SPR_SPLITTER,  // ENTITY_SPLITTER
    SPR_ROLLER,    // ENTITY_ROLLER
    SPR_ASSEMBLER, // ENTITY_ASSEMBLER
    SPR_JEWELLER,  // ENTITY_JEWELLER
    SPR_DEMOLISH,  // ICON_DEMOLISH
};
static_assert(sizeof(ICONS) / sizeof(ICONS[0]) == ICON_COUNT, "an icon for every machine");

void drawIcon(uint8_t icon, int x, int y) {
    gfx_blit(ICONS[icon], x, y, 8, 8, SPRITE_TRANSPARENT);
}

void bigText(int x, int y, const char *s, uint8_t c) {
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr);
    gfx_text(x, y, s, c);
    gfx_setFont(gameFont);
}

int bigTextWidth(const char *s) {
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr);
    int w = gfx_textWidth(s);
    gfx_setFont(gameFont);
    return w;
}

void bigTextWrapped(int x, int y, const char *s, uint8_t c) {
    char line[LEVEL_TEXT_COLS + 1];
    while (uint8_t n = wrapLine(s, LEVEL_TEXT_COLS)) {
        memcpy(line, s - n, n);
        line[n] = 0;
        bigText(x, y, line, c);
        y += 9;
    }
}

void drawWindow(int y, int h, const char *title) {
    gfx_fillRoundRect(WINDOW_X + 2, y + 2, WINDOW_W, h, 3, C_BLACK); // shadow
    gfx_fillRoundRect(WINDOW_X, y, WINDOW_W, h, 3, C_DARK_BLUE);
    gfx_roundRect(WINDOW_X, y, WINDOW_W, h, 3, C_GOLD);
    gfx_fillRect(WINDOW_X + 1, y + 1, WINDOW_W - 2, 10, C_DARK_EARTH);
    bigText(WINDOW_X + 4, y + 2, title, C_GOLD);
}

void drawHintBar() {
    gfx_fillRect(0, HINTS_Y, SCREEN_W, SCREEN_H - HINTS_Y, C_STONE);
}

void drawHint(Button button, int x, const char *text) {
    drawButton(button, x, HINTS_Y + 1);
    gfx_text(x + 17, HINTS_Y + 8, text, C_WHITE);
}

void drawRating(Rating kind, uint8_t rating, int x, int y) {
    const uint8_t *full = kind == Rating::Stars ? SPR_STAR : SPR_COIN;
    const uint8_t *empty = kind == Rating::Stars ? SPR_STAR_EMPTY : SPR_COIN_EMPTY;
    for (uint8_t i = 0; i < 3; i++) {
        gfx_blit(i < rating ? full : empty, x + i * 10, y, 8, 8, SPRITE_TRANSPARENT);
    }
}

void drawListArrows(int y, int h, bool above, bool below) {
    if (above) {
        gfx_pixel(124, y, C_GOLD);
        gfx_hline(123, y + 1, 3, C_GOLD);
        gfx_hline(122, y + 2, 5, C_GOLD);
    }
    if (below) {
        y += h - 5;
        gfx_hline(122, y, 5, C_GOLD);
        gfx_hline(123, y + 1, 3, C_GOLD);
        gfx_pixel(124, y + 2, C_GOLD);
    }
}
