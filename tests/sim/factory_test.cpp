// The official levels can be won, with three stars and with three coins: runs the factories of tests/factories, with the
// real machines and rules.
//
//     factory_test LEVEL.TXT FAST.TXT CHEAP.TXT
//
// A factory file has the map's rows below the loading bay, a word for each cell: `.` nothing; `^ > v <` a belt; a
// machine's letter and the way it faces, such as D^. `;` starts a comment.
#include "../../FactoryDesigner/src/entities/Entity.h"
#include "../../FactoryDesigner/src/game/Game.h"
#include "../../FactoryDesigner/src/level/Level.h"
#include "../../FactoryDesigner/src/map/Map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FAIL(...) (printf(__VA_ARGS__), printf("\n"), exit(1))

static const char LETTERS[] = "DSCXRAJ"; // X: splitter
static const uint8_t TYPES[] = {ENTITY_DRILL, ENTITY_SMELTER, ENTITY_CRUSHER, ENTITY_SPLITTER, ENTITY_ROLLER, ENTITY_ASSEMBLER, ENTITY_JEWELLER};
static const char WAYS[] = "^>v<";

static void readLevel(const char *path) {
    static char text[2049];
    FILE *f = fopen(path, "rb");
    if (!f) {
        FAIL("%s: cannot be read", path);
    }
    LevelReader reader;
    reader.feed(text, fread(text, 1, sizeof(text), f));
    fclose(f);
    if (reader.finish() != LevelError::None) {
        FAIL("%s:%d: %s", path, reader.errorLine(), levelErrorText(reader.error()));
    }
    startLevel();
}

static bool allowed(uint8_t type) {
    return memchr(level.use, type, level.useCount) != nullptr;
}

static void build(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        FAIL("%s: cannot be read", path);
    }
    gameClear();
    char line[256];
    int y = LOADING_BAY_H;
    for (int number = 1; fgets(line, sizeof(line), f); number++) {
        line[strcspn(line, ";\r\n")] = 0;
        int x = 0;
        for (const char *word = strtok(line, " "); word; word = strtok(nullptr, " "), x++) {
            if (!strcmp(word, ".")) {
                continue;
            }
            const char *letter = word[1] ? strchr(LETTERS, word[0]) : nullptr, *way = strchr(WAYS, word[letter ? 1 : 0]);
            const uint8_t type = letter ? TYPES[letter - LETTERS] : ENTITY_CONVEYOR;
            if (!way || strlen(word) != (letter ? 2 : 1)) {
                FAIL("%s:%d: what is \"%s\"?", path, number, word);
            }
            if (!allowed(type)) {
                FAIL("%s:%d: the level has no %s", path, number, entityName(type));
            }
            if (!mapHas(x, y) || !gameBuild(x, y, type)) {
                FAIL("%s:%d: \"%s\" cannot stand at column %d", path, number, word, x + 1);
            }
            setEntityDirection(*getEntityAt(x, y), way - WAYS);
        }
        if (x && x != mapWidth) {
            FAIL("%s:%d: %d cells, the map has %d", path, number, x, mapWidth);
        }
        y += x > 0;
    }
    fclose(f);
}

struct Result {
    uint8_t stars, coins;
};

static Result run(const char *path) {
    build(path);
    gameRun();
    while (gamePhase() == Phase::Run) {
        if (entityTicks > 60 * 600) {
            FAIL("%s: not done in ten minutes: %d, %d, %d delivered", path, gameDelivered(0), gameDelivered(1), gameDelivered(2));
        }
        gameUpdate();
    }
    const Result r = {gameRating(gameSeconds(), level.time), gameRating(gameCost(), level.cost)};
    printf("%-18s %4d s %d stars, $%4u %d coins  %s\n", level.name, gameSeconds(), r.stars, (unsigned)gameCost(), r.coins, strrchr(path, '/') + 1);
    return r;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        FAIL("factory_test LEVEL.TXT FAST.TXT CHEAP.TXT");
    }
    readLevel(argv[1]);
    const Result fast = run(argv[2]), cheap = run(argv[3]);
    // Each is best at its own, and not hopeless at the other: a level is a choice.
    if (fast.stars != 3 || cheap.coins != 3) {
        FAIL("%s: three stars and three coins must both be possible", argv[1]);
    }
    if (fast.coins == 3 || cheap.stars == 3) {
        FAIL("%s: one factory gets everything: there is no choice", argv[1]);
    }
    if (!fast.coins || !cheap.stars) {
        FAIL("%s: a factory that is best at one gets nothing for the other", argv[1]);
    }
    return 0;
}
