// SaveGame.cpp with the library's own Save.cpp, its two pages of flash kept in memory: what is back after a restart.
#include "../sim/stubs.h"
#include "../../FactoryDesigner/src/entities/Entity.h"
#include "../../FactoryDesigner/src/game/Game.h"
#include "../../FactoryDesigner/src/game/SaveGame.h"
#include "../../FactoryDesigner/src/game/Sounds.h"
#include "../../FactoryDesigner/src/level/Level.h"
#include <CHGfx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

#define CHECK(condition)                                            \
    do {                                                            \
        if (!(condition)) {                                         \
            printf("save_test.cpp:%d: %s\n", __LINE__, #condition); \
            exit(1);                                                \
        }                                                           \
    } while (0)

// A level of any size with this fingerprint; `ore`: coal all over, for drills.
static void open(uint16_t fingerprint, int width = 10, int height = 8, char ground = 'c') {
    std::string text = "name x\nneed coal 1\nuse belt drill\ntime 60 120 180\ncost 30 60 90\nmap\n";
    text += "BBBBBB" + std::string(width - 6, ground) + "\nBBBRRR" + std::string(width - 6, ground) + "\n";
    for (int y = 2; y < height; y++) {
        text += std::string(width, ground) + "\n";
    }
    LevelReader reader;
    reader.feed(text.data(), text.size());
    CHECK(reader.finish() == LevelError::None);
    level.fingerprint = fingerprint;
    askedYes = nullptr;
    startLevel();
}

static void saveNow() {
    saveSoon();
    memset(gfx_chunkScratch(), 0xA5, 1024); // whatever the screen left in it
    updateSave();
}

// How many records have been written: their number is in the newest one's header, before its data.
static uint16_t writes() {
    const uint8_t *data = (const uint8_t *)save::read(save::magic("FACT"), 6, 240);
    return data ? *(const uint16_t *)(data - 2) : 0;
}

static int machines() {
    int n = 0;
    for (const Entity &e : entities) {
        n += e.type != ENTITY_NONE && e.type != ENTITY_RAMP;
    }
    return n;
}

// Fills the map with every machine in every direction, saves it and looks at what comes back.
static void fullMap(uint16_t fingerprint, int width, int height) {
    open(fingerprint, width, height);
    std::vector<int> built;
    unsigned random = fingerprint;
    for (int cell = 0; cell < width * height; cell++) {
        random = random * 1103515245 + 12345;
        const uint8_t type = (random >> 16) % ENTITY_TYPE_COUNT, direction = random >> 20 & 3;
        const bool placed = type != ENTITY_RAMP && placeEntity(cell % width, cell / width, type, direction);
        built.push_back(placed ? type << 2 | direction : 0);
    }
    stubCursorX = width - 1;
    stubCursorY = height - 1;
    saveNow();
    open(1);
    open(fingerprint, width, height);
    CHECK(stubCursorX == width - 1 && stubCursorY == height - 1);
    for (int cell = 0; cell < width * height; cell++) {
        const Entity *e = getEntityAt(cell % width, cell / width);
        if (e && e->type == ENTITY_RAMP) {
            CHECK(built[cell] == 0 && getTileAt(cell % width, cell / width) == MAP_BAY_DOCK);
        } else {
            CHECK(built[cell] == (e ? e->type << 2 | e->direction : 0));
        }
    }
    CHECK(getEntityAt(3, 1) && getEntityAt(4, 1) && getEntityAt(5, 1)); // the ramps are there
    gameClear();
    saveNow();
}

// Opens the level and completes its order; `belts` make it dearer.
static void complete(uint16_t fingerprint, int belts) {
    open(fingerprint);
    if (!gameBuild(3, 2, ENTITY_DRILL) && askedYes) {
        askedYes();
    }
    setEntityDirection(*getEntityAt(3, 2), 0);
    for (int i = 0; i < belts; i++) {
        gameBuild(i % 10, 4 + i / 10, ENTITY_CONVEYOR);
    }
    gameRun();
    while (gamePhase() == Phase::Run) {
        gameUpdate();
    }
    updateSave(); // the game has asked for it itself
}

int main() {
    // Nothing saved yet.
    loadSettings();
    CHECK(soundOn() && musicOn() && !altMode && !swapAB && !controlsShown);
    CHECK(!savedFactoryElsewhere() && !savedMarks(7).done && !savedMarks(7).factory);

    // The settings, each on its own.
    for (int i = 0; i < 32; i++) {
        const auto set = [](int bits) {
            setSoundOn(bits & 1), setMusicOn(bits & 2), altMode = bits & 4, swapAB = bits & 8, controlsShown = bits & 16;
        };
        set(i);
        saveNow();
        set(~i);
        loadSettings();
        CHECK(soundOn() == !!(i & 1) && musicOn() == !!(i & 2) && altMode == !!(i & 4) && swapAB == !!(i & 8) && controlsShown == !!(i & 16));
    }

    // Written only when something has changed; by itself within a minute.
    open(7);
    saveNow();
    uint16_t before = writes();
    saveNow();
    stubCursorX = 5; // the cursor alone is not worth it
    saveNow();
    CHECK(writes() == before);
    CHECK(gameBuild(8, 5, ENTITY_DRILL));
    for (int i = 0; i < 30 * 60; i++) {
        CHECK(i > 0 || writes() == before);
        updateSave();
    }
    CHECK(writes() == before + 1 && savedMarks(7).factory);

    // The factory is back in its level only. Looking at another level does it no harm.
    open(8);
    CHECK(machines() == 0 && savedFactoryElsewhere());
    saveNow();
    open(7);
    CHECK(machines() == 1 && getEntityAt(8, 5)->type == ENTITY_DRILL && !savedFactoryElsewhere());
    level.fingerprint = 0; // the title: its scene is never saved
    gameClear();
    CHECK(placeEntity(1, 5, ENTITY_CONVEYOR));
    saveNow();

    // The first machine in another level asks. On a no (nothing called) all is as it was.
    open(8);
    CHECK(!gameBuild(3, 0, ENTITY_CONVEYOR) && !askedYes); // it cannot stand there anyway
    CHECK(!gameBuild(2, 3, ENTITY_CONVEYOR) && askedYes && machines() == 0);
    saveNow();
    open(7);
    CHECK(machines() == 1);
    // On a yes it is built, and there are no more questions.
    open(8);
    CHECK(!gameBuild(2, 3, ENTITY_CONVEYOR) && askedYes);
    askedYes();
    askedYes = nullptr;
    CHECK(machines() == 1 && getEntityAt(2, 3));
    updateSave();
    gameDemolish(2, 3);
    CHECK(gameBuild(2, 4, ENTITY_CONVEYOR) && !askedYes);
    saveNow();
    open(7);
    CHECK(machines() == 0 && !savedMarks(7).factory && savedMarks(8).factory);
    // Taken down, it stands in nobody's way.
    open(8);
    gameClear();
    saveNow();
    CHECK(!savedMarks(8).factory);
    open(7);
    CHECK(gameBuild(2, 3, ENTITY_CONVEYOR) && !askedYes);
    gameClear();
    saveNow();

    // Every shape of map, full.
    fullMap(100, 8, 6);
    fullMap(101, 24, 10);
    fullMap(102, 10, 24);
    fullMap(103, 15, 16);
    fullMap(104, 32, 7);
    fullMap(105, 8, 30);

    // Ratings: the best of each, also from different runs.
    complete(20, 0); // $25
    CHECK(gameCost() == 25 && savedMarks(20).done && savedMarks(20).stars == 3 && savedMarks(20).coins == 3);
    complete(21, 20); // $85
    CHECK(savedMarks(21).done && savedMarks(21).stars == 3 && savedMarks(21).coins == 1);
    gameStop();
    gameClear();
    saveNow();
    complete(21, 10); // $55
    CHECK(savedMarks(21).coins == 2);
    complete(21, 25); // $100: over the last limit, but the best one stays
    CHECK(savedMarks(21).coins == 2 && savedMarks(20).coins == 3);
    complete(22, 25);
    CHECK(savedMarks(22).done && savedMarks(22).coins == 0);
    CHECK(!savedMarks(23).done && !savedMarks(0).done); // a changed file, one that cannot be read
    // 18 are kept: the one completed the longest ago makes room.
    complete(20, 0);
    for (int i = 0; i < 16; i++) {
        complete(200 + i, 0);
    }
    CHECK(!savedMarks(21).done && savedMarks(22).done && savedMarks(20).done);
    complete(300, 0);
    CHECK(!savedMarks(22).done && savedMarks(20).done);
    for (int i = 0; i < 16; i++) {
        CHECK(savedMarks(200 + i).done);
    }
    puts("the saves are right");
    return 0;
}
