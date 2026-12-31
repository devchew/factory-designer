// The rules of a run (Game.cpp) with the real machines: the same factory must always take the same time.
#include "../../FactoryDesigner/src/entities/Entity.h"
#include "../../FactoryDesigner/src/game/Game.h"
#include "../../FactoryDesigner/src/game/Sounds.h"
#include "../../FactoryDesigner/src/level/Level.h"
#include "../../FactoryDesigner/src/ui/Dialog.h"
#include "../../FactoryDesigner/src/ui/Ui.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>

void sfx(Sfx) {}
void blinkLed(uint8_t) {}
void dialogPush(const char *, const char *) {}
void dialogToast(const char *) {}
void initUi() {}

#define CHECK(condition)                                           \
    do {                                                           \
        if (!(condition)) {                                        \
            printf("sim_test.cpp:%d: %s\n", __LINE__, #condition); \
            exit(1);                                               \
        }                                                          \
    } while (0)

struct Machine {
    int x, y;
    uint8_t type, direction;
};
#define BELT ENTITY_CONVEYOR

// On the built-in map 0. Coal goes straight up. Iron comes in from two sides: smelted on the right, and in the middle
// split in two, one half smelted, the other wasted. The two lines of bars meet below the third ramp.
static const Machine FACTORY[] = {
    {8, 3, ENTITY_DRILL, 0},
    {8, 2, BELT, 0},
    {14, 3, ENTITY_DRILL, 0},
    {14, 2, BELT, 3},
    {13, 2, BELT, 3},
    {12, 2, ENTITY_SMELTER, 3},
    {11, 2, BELT, 3},
    {10, 2, BELT, 3},
    {9, 2, BELT, 0},
    {6, 8, ENTITY_DRILL, 0},
    {6, 7, ENTITY_SPLITTER, 0},
    {5, 7, BELT, 0},
    {5, 6, BELT, 0},
    {5, 5, BELT, 0},
    {5, 4, BELT, 0},
    {5, 3, BELT, 0},
    {5, 2, BELT, 1},
    {6, 2, BELT, 1},
    {7, 2, BELT, 0},
    {7, 7, ENTITY_SMELTER, 1},
    {8, 7, BELT, 1},
    {9, 7, BELT, 0},
    {9, 6, BELT, 0},
    {9, 5, BELT, 0},
    {9, 4, BELT, 0},
    {9, 3, BELT, 0},
};
#define MACHINES ((int)(sizeof(FACTORY) / sizeof(FACTORY[0])))

static void build(int i) {
    const Machine &m = FACTORY[i];
    gameBuild(m.x, m.y, m.type);
    Entity *e = getEntityAt(m.x, m.y);
    CHECK(e && e->type == m.type);
    setEntityDirection(*e, m.direction);
}

static void setSpeed(uint8_t speed) {
    while (gameSpeed() != speed) {
        gameNextSpeed();
    }
}

static bool allEmpty() {
    for (const Entity &e : entities) {
        for (const ItemSlot &s : e.itemSlots) {
            if (s.itemType || s.progress) {
                return false;
            }
        }
        if (e.working || e.turn) {
            return false;
        }
    }
    return entityTicks == 0 && gameDelivered(0) == 0 && gameDelivered(1) == 0;
}

// Runs to the end; `hurry`: with the speed changed every few frames. Returns the ticks it took.
static uint32_t run(bool hurry = false) {
    CHECK(gamePhase() == Phase::Build && allEmpty());
    gameRun();
    for (int frame = 0; gamePhase() == Phase::Run; frame++) {
        CHECK(frame < 60 * 600);
        if (hurry && frame % 7 == 0) {
            gameNextSpeed();
        }
        gameUpdate();
    }
    CHECK(gamePhase() == Phase::Done);
    for (uint8_t i = 0; i < level.needCount; i++) {
        CHECK(gameDelivered(i) == level.need[i].amount);
    }
    const uint32_t ticks = entityTicks;
    gameUpdate();
    CHECK(entityTicks == ticks); // the clock has stopped
    gameStop();
    return ticks;
}

int main() {
    startGame();
    CHECK(gameCost() == 0);
    CHECK(!gameBuild(6, 4, BELT));          // rock
    CHECK(!gameBuild(0, 0, ENTITY_DRILL));  // no ore
    CHECK(!gameBuild(4, 0, BELT));          // the loading bay
    for (int i = 0; i < MACHINES; i++) {
        build(i);
    }
    const uint32_t cost = 3 * 25 + 2 * 60 + 20 + 20 * 3; // drills, smelters, a splitter, belts
    CHECK(gameCost() == cost);
    gameUpdate();
    CHECK(allEmpty()); // the time stands still while building

    const uint32_t ticks = run();
    printf("the factory takes %u ticks (%u s) and costs $%u\n", (unsigned)ticks, (unsigned)(ticks + 59) / 60, (unsigned)cost);
    CHECK(ticks > 15 * 120); // 15 coals, 2 s each
    for (uint8_t speed : {1, 2, 4}) {
        setSpeed(speed);
        CHECK(run() == ticks);
        CHECK(run() == ticks); // and again, after the stop
    }
    CHECK(run(true) == ticks);

    // Stopped at any moment, it starts anew.
    setSpeed(1);
    for (int frames = 1; frames < (int)ticks; frames += 97) {
        gameRun();
        for (int i = 0; i < frames; i++) {
            gameUpdate();
        }
        gameStop();
        CHECK(run() == ticks);
    }

    // Built in another order, after something else stood there.
    gameClear();
    CHECK(gameCost() == 0 && !getEntityAt(8, 3) && getEntityAt(8, 1));
    for (int i = MACHINES; i-- > 0;) {
        build(i);
    }
    CHECK(run() == ticks);

    // Taking down gives the whole price back.
    gameDemolish(12, 2);
    CHECK(gameCost() == cost - 60);
    gameDemolish(8, 1); // a ramp stays
    CHECK(gameCost() == cost - 60 && getEntityAt(8, 1));

    const uint16_t limits[3] = {90, 120, 180};
    CHECK(gameRating(0, limits) == 3 && gameRating(90, limits) == 3 && gameRating(91, limits) == 2);
    CHECK(gameRating(120, limits) == 2 && gameRating(180, limits) == 1 && gameRating(181, limits) == 0);
    return 0;
}
