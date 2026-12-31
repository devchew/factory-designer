#include "Levels.h"
#include "Pictures.h"
#include <string.h>
#include "Title.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"
#include "../level/Card.h"
#include "../level/Level.h"

#define ROW_H 20 // a line of the 5x7 font, then a line of the small one
#define LIST_TOP 14
#define VISIBLE 5 // rows on screen at once: the list scrolls with the selection

static bool open = false;
static uint8_t row = 0; // the one picked, and then the level being played
static uint8_t firstRow = 0;
// Drawn frames until the card is read, 0 = it has been: one goes by first, to show that it is being read (a slow card
// takes up to a second).
static uint8_t scanIn = 0;
static bool namesWanted = false; // the rows on screen have changed
static char names[VISIBLE][LEVEL_NAME_CHARS + 1];
static LevelMarks marks[VISIBLE];

static bool loadWanted = false; // the picked one is to be read and started
static const char *wrong = nullptr; // what is wrong with it: shown over the list
static uint16_t wrongLine = 0;      // of the file, 0 = the whole of it

static void startScan() {
    scanIn = 2;
}

void openLevels() {
    gameStop(); // the title's factory must not deliver to a running order
    saveSoon(); // the factory: opening a level puts another map in its place
    open = true;
    wrong = nullptr;
    startScan();
    sfx(Sfx::Open);
}

// Scrolls so that the picked row is on screen.
static void showRow() {
    const uint8_t first = row < firstRow ? row : row >= firstRow + VISIBLE ? row - VISIBLE + 1
                                                                           : firstRow;
    if (first != firstRow) {
        firstRow = first;
        namesWanted = true;
    }
}

bool hasNextLevel() {
    return row + 1 < cardLevelCount();
}

void openNextLevel() {
    saveSoon();
    open = true;
    row++;
    namesWanted = true; // should it turn out to be a bad one
    showRow();
    loadWanted = true;
}

bool levelsOpen() {
    return open;
}

void updateLevels() {
    if (scanIn || loadWanted) {
        return;
    }
    if (wrong) {
        if (chgame.justPressed(BTN_DO) || chgame.justPressed(BTN_TURN)) {
            wrong = nullptr;
            sfx(Sfx::Close);
        }
        return;
    }
    if (chgame.justPressed(BTN_TURN)) {
        open = false;
        openTitle();
        sfx(Sfx::Close);
        return;
    }
    const uint8_t count = cardLevelCount();
    if (chgame.justPressed(BTN_DO)) {
        if (count == 0) {
            startScan();
        } else {
            loadWanted = true;
        }
        sfx(Sfx::Pick);
        return;
    }
    if (count == 0 || !chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        return;
    }
    if (chgame.justPressed(UP_BUTTON)) {
        row = row > 0 ? row - 1 : count - 1;
    } else {
        row = row < count - 1 ? row + 1 : 0;
    }
    sfx(Sfx::Cursor);
    showRow();
}

static void takeText(const char *text, uint16_t size, void *reader) {
    ((LevelReader *)reader)->feed(text, size);
}

// Reads the picked level and starts it, or says what is wrong.
static void load() {
    LevelReader reader;
    const CardRead read = cardReadLevel(row, takeText, &reader);
    if (read == CardRead::NoCard) {
        return; // message() tells
    }
    wrongLine = 0;
    if (read != CardRead::Ok) {
        wrong = read == CardRead::TooLong ? "The file is over 2 KB" : "The file is damaged: copy it again";
    } else if (reader.finish() != LevelError::None) {
        wrong = levelErrorText(reader.error());
        wrongLine = reader.errorLine();
    } else {
        open = false;
        level.fingerprint = cardFingerprint();
        startLevel();
        return;
    }
    sfx(Sfx::Deny);
}

void levelsReadCard() {
    if (scanIn) {
        if (--scanIn) {
            return;
        }
        cardScan();
        if (row >= cardLevelCount()) {
            row = firstRow = 0;
        }
        namesWanted = true;
    }
    if (loadWanted) {
        loadWanted = false;
        load();
        if (!open) {
            return;
        }
    }
    if (!namesWanted) {
        return;
    }
    namesWanted = false;
    for (uint8_t i = 0; i < VISIBLE; i++) {
        cardLevelName(firstRow + i, names[i], sizeof(names[i])); // "" past the end of the list, and for a bad file
        marks[i] = savedMarks(cardFingerprint());
    }
}

static const char *message() {
    if (scanIn) {
        return "Reading the card...";
    }
    switch (cardState()) {
    case CardState::NoCard:
        return "No SD card.\n\nThe levels are on\nit: put it in and\npress Try again.";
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
    bigText(6, y + 1, name[0] ? name : "(no name)", name[0] ? C_WHITE : C_STONE);
    char file[LEVEL_FILE_CHARS + 1];
    cardLevelFile(r, file);
    gfx_text(6, y + 15, file, C_METAL);
    const LevelMarks &m = marks[r - firstRow];
    if (m.factory) {
        drawIcon(ENTITY_SMELTER, 43, y + 9);
    }
    if (m.done) {
        drawRating(Rating::Stars, m.stars, 58, y + 9);
        drawRating(Rating::Coins, m.coins, 90, y + 9);
    }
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

    if (wrong) {
        char file[LEVEL_FILE_CHARS + 5];
        cardLevelFile(row, file);
        fmtStr(file + strlen(file), ".TXT");
        drawWindow(20, 66, file);
        int y = 35;
        if (wrongLine) {
            fmtInt(fmtStr(file, "Line "), wrongLine);
            bigText(WINDOW_X + 5, y, file, C_GOLD);
            y += 12;
        }
        bigTextWrapped(WINDOW_X + 5, y, wrong, C_WHITE);
    }

    drawHintBar();
    if (wrong) {
        drawHint(Button::Do, 0, "OK");
    } else if (!scanIn) {
        drawHint(Button::Do, 0, text ? "Try again" : "Open");
        drawHint(Button::Turn, 64, "Back");
    }
}
