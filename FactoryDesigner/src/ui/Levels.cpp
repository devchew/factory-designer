#include "Levels.h"
#include "Pictures.h"
#include "../../config.h"
#include "../game/Sounds.h"
#include "../level/Card.h"

#define ROW_H 20 // a line of the 5x7 font, then a line of the small one
#define LIST_TOP 14
#define VISIBLE 5 // rows on screen at once: the list scrolls with the selection

static bool open = false;
static uint8_t row = 0;
static uint8_t firstRow = 0;
// Drawn frames until the card is read, 0 = it has been: one goes by first, to show that it is being read (a slow card
// takes up to a second).
static uint8_t scanIn = 0;
static bool namesWanted = false; // the rows on screen have changed
static char names[VISIBLE][LEVEL_NAME_CHARS + 1];

static void startScan() {
    scanIn = 2;
    row = firstRow = 0;
}

void openLevels() {
    open = true;
    startScan();
    sfx(Sfx::Open);
}

bool levelsOpen() {
    return open;
}

void updateLevels() {
    if (chgame.justPressed(BTN_TURN) || chgame.justPressed(START_BUTTON) || chgame.justPressed(SELECT_BUTTON)) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    if (scanIn) {
        return;
    }
    if (chgame.justPressed(BTN_DO)) {
        startScan();
        sfx(Sfx::Pick);
        return;
    }
    const uint8_t count = cardLevelCount();
    if (count == 0 || !chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        return;
    }
    if (chgame.justPressed(UP_BUTTON)) {
        row = row > 0 ? row - 1 : count - 1;
    } else {
        row = row < count - 1 ? row + 1 : 0;
    }
    sfx(Sfx::Cursor);
    uint8_t first = row < firstRow ? row : row >= firstRow + VISIBLE ? row - VISIBLE + 1
                                                                     : firstRow;
    if (first != firstRow) {
        firstRow = first;
        namesWanted = true;
    }
}

void levelsReadCard() {
    if (scanIn) {
        if (--scanIn) {
            return;
        }
        cardScan();
        namesWanted = true;
    }
    if (!namesWanted) {
        return;
    }
    namesWanted = false;
    for (uint8_t i = 0; i < VISIBLE; i++) {
        cardLevelName(firstRow + i, names[i]); // "" past the end of the list, and for a bad file
    }
}

static const char *message() {
    if (scanIn) {
        return "Reading the card...";
    }
    switch (cardState()) {
    case CardState::NoCard:
        return "No SD card.\n\nThe levels are on\nit: put it in and\npress Reload.";
    case CardState::ExFat:
        return "This card is exFAT.\n\nFormat it as FAT32\nand copy the\nlevels again.";
    case CardState::Unreadable:
        return "Cannot read this\ncard.\n\nFormat it as FAT32\nand copy the\nlevels again.";
    case CardState::NoFolder:
        return "No FACTORY folder\non the card.\n\nThe levels go in\nit, as .TXT files.";
    case CardState::NoLevels:
        return "No levels in the\nFACTORY folder.\n\nA level is a .TXT\nfile.";
    default:
        return nullptr;
    }
}

static void drawRow(uint8_t r) {
    const int y = LIST_TOP + (r - firstRow) * ROW_H;
    const bool selected = r == row;
    gfx_fillRoundRect(2, y, 119, ROW_H - 2, 2, selected ? C_SLATE : C_BLACK); // the right edge keeps the scroll arrows
    gfx_roundRect(2, y, 119, ROW_H - 2, 2, selected ? C_GOLD : C_STONE);
    const char *name = names[r - firstRow];
    bigText(6, y + 2, name[0] ? name : "(no name)", name[0] ? C_WHITE : C_STONE);
    char file[LEVEL_FILE_CHARS + 1];
    cardLevelFile(r, file);
    gfx_text(6, y + 15, file, C_METAL);
}

void drawLevels() {
    gfx_fillRect(0, 0, 128, 128, C_DARK_BLUE);
    gfx_fillRect(0, 0, 128, 11, C_DARK_EARTH);
    bigText(4, 2, "Levels", C_GOLD);

    const char *text = message();
    if (text) {
        bigText(6, 22, text, C_WHITE);
    } else {
        const uint8_t count = cardLevelCount();
        char buf[6];
        fmtInt(buf, count);
        bigText(125 - bigTextWidth(buf), 2, buf, C_GOLD);
        for (uint8_t r = firstRow; r < count && r < firstRow + VISIBLE; r++) {
            drawRow(r);
        }
        drawListArrows(LIST_TOP, VISIBLE * ROW_H, firstRow > 0, firstRow + VISIBLE < count);
    }

    gfx_fillRect(0, 116, 128, 12, C_STONE);
    drawButton(Button::Do, 1, 117);
    gfx_text(18, 124, "Reload", C_WHITE);
    drawButton(Button::Turn, 56, 117);
    gfx_text(75, 124, "Close", C_WHITE);
}
