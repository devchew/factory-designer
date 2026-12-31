#include "Result.h"
#include "Levels.h"
#include "Pictures.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../level/Level.h"

#define OPEN_FRAMES 30 // it stays open at least this long: a press meant for the running factory does not close it

static uint8_t shownFrames = 0;

void updateResult() {
    if (shownFrames < OPEN_FRAMES) {
        shownFrames++;
        return;
    }
    if (chgame.justPressed(BTN_TURN)) {
        gameStop(); // the factory stays, to be improved
    } else if (chgame.justPressed(SELECT_BUTTON)) {
        openLevels();
    } else if (hasNextLevel() && chgame.justPressed(BTN_DO)) {
        openNextLevel();
    } else {
        return;
    }
    shownFrames = 0;
}

static char *fmtValue(char *buf, uint32_t value, Rating kind) {
    return kind == Rating::Stars ? fmtTime(buf, value) : fmtMoney(buf, value);
}

// A value with its rating, and below it the limit of the next one: "3 stars: 1:10 or less".
static void drawValue(int y, const char *name, uint32_t value, const uint16_t *limits, Rating kind) {
    const uint8_t rating = gameRating(value, limits);
    char buf[32];
    bigText(8, y, name, C_WHITE);
    fmtValue(buf, value, kind);
    bigText(38, y, buf, C_WHITE);
    drawRating(kind, rating, 120 - RATING_W, y);
    if (rating == 3) {
        gfx_text(8, y + 17, "The best rating", C_GREEN);
        return;
    }
    char *p = fmtInt(buf, rating + 1);
    p = fmtStr(p, kind == Rating::Stars ? " star" : " coin");
    p = fmtStr(p, rating == 0 ? ": " : "s: ");
    fmtStr(fmtValue(p, limits[2 - rating], kind), " or less");
    gfx_text(8, y + 17, buf, C_METAL);
}

void drawResult() {
    if (gamePhase() != Phase::Done) {
        return;
    }
    const int y = 16; // the bar below tells the buttons (Ui.cpp)
    drawWindow(y, 72, "Order complete!");
    drawValue(y + 17, "Time", gameSeconds(), level.time, Rating::Stars);
    drawValue(y + 43, "Cost", gameCost(), level.cost, Rating::Coins);
}
