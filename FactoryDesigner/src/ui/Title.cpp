#include "Title.h"
#include "Levels.h"
#include "Pictures.h"
#include "../../config.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

#define FENCE_Y 101         // below it: the land outside the fence, with the buttons' sign on it
#define WARM_UP_FRAMES 1200 // the factory has run this long when it shows, so its belts are full

static bool open = false;
// As wide as the screen. Its first row, the loading bay's roof, is cut off.
#define TITLE_WIDTH 8
#define TITLE_HEIGHT 9
static const char TITLE_CELLS[] =
    "..BBBBBB"
    "..BBBRRR"
    "........"
    "v.....d."
    "..p....."
    ".v..i..." // the silver is under the drill
    "........"
    "........"
    "........";
static_assert(sizeof(TITLE_CELLS) == TITLE_WIDTH * TITLE_HEIGHT + 1, "every row is as long as the map is wide");

struct TitleMachine {
    uint8_t x, y;
    uint8_t type; // ENTITY_*
    uint8_t direction;
};

// Silver, split in two: the upper half goes as it is, the lower one is crushed, then smelted. They meet on
// the way up to the ramp.
static const TitleMachine MACHINES[] = {
    {1, 5, ENTITY_DRILL, 1},
    {2, 5, ENTITY_CONVEYOR, 1},
    {3, 5, ENTITY_SPLITTER, 1},
    // the upper line
    {3, 4, ENTITY_CONVEYOR, 1},
    {4, 4, ENTITY_CONVEYOR, 1},
    {5, 4, ENTITY_CONVEYOR, 1},
    {6, 4, ENTITY_CONVEYOR, 1},
    // the lower line
    {3, 6, ENTITY_CONVEYOR, 1},
    {4, 6, ENTITY_CRUSHER, 1},
    {5, 6, ENTITY_CONVEYOR, 1},
    {6, 6, ENTITY_SMELTER, 1},
    // up to the ramp
    {7, 6, ENTITY_CONVEYOR, 0},
    {7, 5, ENTITY_CONVEYOR, 0},
    {7, 4, ENTITY_CONVEYOR, 0},
    {7, 3, ENTITY_CONVEYOR, 0},
    {7, 2, ENTITY_CONVEYOR, 0},
};

void openTitle() {
    open = true;
    loadMap(TITLE_CELLS, TITLE_WIDTH, TITLE_HEIGHT);
    mapViewHeight = SCREEN_H; // no hotbar here
    scrollToCorner(0, 1);
    initEntities(); // the ramps too
    for (const TitleMachine &m : MACHINES) {
        placeEntity(m.x, m.y, m.type, m.direction);
    }
    for (int i = 0; i < WARM_UP_FRAMES; i++) {
        updateEntities();
    }
}

bool titleOpen() {
    return open;
}

void updateTitle() {
    if (chgame.justPressed(START_BUTTON)) {
        open = false;
        startGame();
        sfx(Sfx::Open);
    } else if (chgame.justPressed(SELECT_BUTTON)) {
        openLevels();
    }
}

void drawTitle() {
    drawMap();
    drawEntities();

    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr); // built-in 5x7: y is the top of the glyphs
    gfx_blit(SPR_DIAMOND_ICON, 30, 23, SPR_DIAMOND_ICON_W, SPR_DIAMOND_ICON_H, SPRITE_TRANSPARENT);
    gfx_text(48, 23, "Factory", C_WHITE);
    gfx_text(48, 32, "Designer", C_WHITE);

    drawWasteland(0, FENCE_Y, SCREEN_W, SCREEN_H - FENCE_Y);
    drawFenceAcross(0, FENCE_Y, SCREEN_W);
    gfx_fillRoundRect(20, 103, 82, 24, 3, C_DARK_EARTH);
    drawButton(Button::Start, 23, 104);
    gfx_text(40, 105, "Start game", C_WHITE);
    drawButton(Button::Select, 23, 115);
    gfx_text(40, 116, "Levels", C_WHITE);
    gfx_setFont(gameFont);
}
