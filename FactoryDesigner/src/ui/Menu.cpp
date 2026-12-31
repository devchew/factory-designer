#include "Menu.h"
#include "Briefing.h"
#include "Levels.h"
#include "Pictures.h"
#include "Recipes.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"

enum : uint8_t {
    MENU_RESUME,
    MENU_RECIPES,
    MENU_BRIEFING,
    MENU_CLEAR,
    MENU_LEVELS,
    MENU_ALT,
    MENU_SWAP,
    MENU_SOUND,
    MENU_MUSIC,
    MENU_ROWS
};
static const char *const NAMES[MENU_ROWS] = {"Resume", "Recipes", "Briefing", "Clear factory", "Levels", "Alt mode", "Swap A/B", "Sound", "Music"};

#define MENU_X 14
#define MENU_W 100
#define MENU_Y 1
#define MENU_ROW_H 11
#define MENU_TOP (MENU_Y + 14) // the first row, under the title

static bool open = false;
static uint8_t row = 0;
static bool confirming = false; // BTN_DO pressed once on Clear factory: the next one does it

bool menuOpen() {
    return open;
}

void openMenu() {
    open = true;
    sfx(Sfx::Open);
    row = 0;
    confirming = false;
}

void updateMenu() {
    if (chgame.justPressed(BTN_TURN) || chgame.justPressed(START_BUTTON)) {
        open = false;
        saveSoon(); // the settings
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        confirming = false;
        sfx(Sfx::Cursor);
    }
    if (chgame.justPressed(UP_BUTTON) && row > 0) {
        row--;
    }
    if (chgame.justPressed(DOWN_BUTTON) && row < MENU_ROWS - 1) {
        row++;
    }
    if (!chgame.justPressed(BTN_DO)) {
        return;
    }
    if (row == MENU_RESUME) {
        open = false;
        saveSoon();
    } else if (row == MENU_ALT || row == MENU_SWAP) {
        bool &on = row == MENU_ALT ? altMode : swapAB;
        on = !on;
    } else if (row == MENU_SOUND) {
        setSoundOn(!soundOn());
    } else if (row == MENU_MUSIC) {
        setMusicOn(!musicOn());
    } else if (row == MENU_RECIPES) {
        open = false;
        openRecipes();
        return;
    } else if (row == MENU_BRIEFING) {
        open = false;
        openBriefing(false);
    } else if (row == MENU_CLEAR && !confirming && gameHasMachines()) {
        confirming = true;
    } else {
        open = false;
        if (row == MENU_CLEAR) {
            gameClear();
        } else {
            openLevels(); // the factory is saved
        }
        return;
    }
    sfx(Sfx::Pick); // last: heard when the sound has just come on
}

void drawMenu() {
    if (!open) {
        return;
    }
    int h = MENU_TOP - MENU_Y + MENU_ROWS * MENU_ROW_H + 12;
    gfx_fillRoundRect(MENU_X, MENU_Y, MENU_W, h, 3, C_DARK_BLUE);
    gfx_roundRect(MENU_X, MENU_Y, MENU_W, h, 3, C_GOLD);
    gfx_fillRect(MENU_X + 1, MENU_Y + 1, MENU_W - 2, 10, C_DARK_EARTH);
    bigText(MENU_X + 4, MENU_Y + 2, "Menu", C_GOLD);

    for (uint8_t r = 0; r < MENU_ROWS; r++) {
        int y = MENU_TOP + r * MENU_ROW_H;
        bool selected = r == row;
        gfx_fillRoundRect(MENU_X + 3, y, MENU_W - 6, MENU_ROW_H - 1, 2, selected ? C_SLATE : C_DARK_BLUE);
        if (selected) {
            gfx_roundRect(MENU_X + 3, y, MENU_W - 6, MENU_ROW_H, 2, C_GOLD);
        }
        const bool sure = selected && confirming;
        bigText(MENU_X + 7, y + 2, !sure ? NAMES[r] : swapAB ? "Sure? B again"
                                                             : "Sure? A again",
                sure ? C_RED : C_WHITE);
        if (r == MENU_ALT || r == MENU_SWAP || r == MENU_SOUND || r == MENU_MUSIC) {
            bool on = r == MENU_ALT ? altMode : r == MENU_SWAP  ? swapAB
                                      : r == MENU_SOUND ? soundOn()
                                                        : musicOn();
            bigText(MENU_X + MENU_W - 25, y + 2, on ? "On" : "Off", on ? C_GREEN : C_STONE);
        }
    }

    int fy = MENU_Y + h - 11;
    drawButton(Button::Do, MENU_X + 4, fy);
    gfx_text(MENU_X + 21, fy + 7, "OK", C_WHITE);
    drawButton(Button::Turn, MENU_X + 50, fy);
    gfx_text(MENU_X + 67, fy + 7, "Close", C_WHITE);
}
