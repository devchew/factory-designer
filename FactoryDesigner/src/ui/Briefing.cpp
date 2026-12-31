#include "Briefing.h"
#include "Levels.h"
#include "Pictures.h"
#include "Recipes.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../level/Level.h"

static bool open = false;
static bool fresh = false; // the level has just been opened

void openBriefing(bool newLevel) {
    open = true;
    fresh = newLevel;
}

bool briefingOpen() {
    return open;
}

bool briefingOfNewLevel() {
    return fresh;
}

void updateBriefing() {
    if (chgame.justPressed(SELECT_BUTTON)) {
        openRecipes(); // over the briefing, and back to it
        return;
    }
    const bool back = chgame.justPressed(BTN_TURN);
    if (!back && !chgame.justPressed(BTN_DO)) {
        return;
    }
    open = false;
    if (back && fresh) {
        openLevels();
        return;
    }
    sfx(Sfx::Pick);
    if (fresh) {
        gameShowControls();
    }
}

void drawBriefing() {
    if (!open) {
        return;
    }
    const int y = 3;
    drawWindow(y, 90, level.name);
    bigTextWrapped(WINDOW_X + 5, y + 14, level.text, C_WHITE);
    for (uint8_t i = 0; i < level.needCount; i++) {
        const LevelOrder &order = level.need[i];
        const int row = y + 60 + i * 10;
        char buf[24];
        gfx_blit(SPR_ITEMS[order.item], WINDOW_X + 5, row, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
        fmtStr(fmtStr(fmtInt(buf, order.amount), " x "), itemName(order.item));
        gfx_text(WINDOW_X + 16, row + 7, buf, C_GOLD);
    }
}
