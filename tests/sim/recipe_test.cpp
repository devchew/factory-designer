// The machines that turn items into others (EntityProcessor.cpp): every recipe, turned every way and fed from every
// side, also with everything mixed on the belts.
#include "../../FactoryDesigner/src/entities/Entity.h"
#include "../../FactoryDesigner/src/entities/EntityProcessor.h"
#include "../../FactoryDesigner/src/map/Map.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                              \
    do {                                                              \
        if (!(condition)) {                                           \
            printf("recipe_test.cpp:%d: %s\n", __LINE__, #condition); \
            exit(1);                                                  \
        }                                                             \
    } while (0)

static const char MAP[] = "..BBBBBB"
                          "..BBBRRR"
                          "........"
                          "........"
                          "........"
                          "........";
#define X 4
#define Y 4
static Entity *belts[4]; // on each side of the machine: the one at its front leads away, the others to it
static uint8_t front;

static Entity &machine() {
    return *getEntityAt(X, Y);
}

static void build(uint8_t type, uint8_t direction) {
    loadMap(MAP, 8, 6);
    initEntities();
    CHECK(placeEntity(X, Y, type, direction));
    front = direction;
    for (uint8_t side = 0; side < 4; side++) {
        const int x = X + DIR_DX[side], y = Y + DIR_DY[side];
        CHECK(placeEntity(x, y, ENTITY_CONVEYOR, side == front ? side : (side + 2) & 3));
        belts[side] = getEntityAt(x, y);
    }
}

static bool feed(uint8_t side, uint8_t item) {
    ItemSlot &slot = belts[side]->itemSlots[0];
    if (slot.itemType != ITEM_NONE) {
        return false;
    }
    slot.itemType = item;
    slot.inDir = belts[side]->direction;
    slot.progress = 0;
    return true;
}

// What has come out since the last call, off its belt; ITEM_NONE if nothing.
static uint8_t takeOut() {
    ItemSlot &slot = belts[front]->itemSlots[0];
    const uint8_t item = slot.itemType;
    CHECK(belts[front]->itemSlots[1].itemType == ITEM_NONE);
    slot = ItemSlot{};
    return item;
}

static bool idle() {
    const Entity &m = machine();
    return !m.working && !m.itemSlots[0].itemType && !m.itemSlots[1].itemType && !m.itemSlots[0].progress && !m.itemSlots[1].progress;
}

#define SETS 6

// SETS of a recipe, the first item from one side and the second from another, or both on one belt.
static void fromSides(const Recipe &r, uint8_t direction, uint8_t sideA, uint8_t sideB, bool secondFirst) {
    build(r.machine, direction);
    const bool two = r.in[1] != ITEM_NONE;
    int fedA = 0, fedB = two ? 0 : SETS, made = 0;
    for (int tick = 0; tick < SETS * 400; tick++) {
        if (sideA == sideB && two) { // in turn
            const bool second = (fedA + fedB) % 2 != secondFirst;
            int &fed = second ? fedB : fedA;
            fed += fed < SETS && feed(sideA, r.in[second]);
        } else {
            fedA += fedA < SETS && feed(sideA, r.in[0]);
            fedB += fedB < SETS && feed(sideB, r.in[1]);
        }
        updateEntities();
        if (const uint8_t out = takeOut()) {
            CHECK(out == r.out);
            made++;
        }
    }
    CHECK(fedA == SETS && fedB == SETS && made == SETS && idle());
}

// Whatever comes, a machine holds only what one of its recipes can use, and loses nothing. An item it has no use for
// blocks its belt; it is taken off after a while, as a player would.
static void mixed(uint8_t type, uint8_t direction, unsigned random) {
    build(type, direction);
    int in[ITEM_TYPE_COUNT] = {}, out[ITEM_TYPE_COUNT] = {}, stuck[4] = {}, made = 0;
    for (int tick = 0; tick < 60000; tick++) {
        for (uint8_t side = 0; side < 4; side++) {
            if (side == front) {
                continue;
            }
            random = random * 1103515245 + 12345;
            const uint8_t item = 1 + (random >> 16) % (ITEM_TYPE_COUNT - 1);
            if (feed(side, item)) {
                in[item]++;
                stuck[side] = 0;
            } else if (++stuck[side] > 400) {
                in[belts[side]->itemSlots[0].itemType]--;
                belts[side]->itemSlots[0] = ItemSlot{};
            }
        }
        updateEntities();
        if (const uint8_t item = takeOut()) {
            const Recipe *r = recipeFor(item);
            CHECK(r && r->machine == type);
            out[r->in[0]]++;
            out[r->in[1]]++;
            made++;
        }
        const uint8_t a = machine().itemSlots[0].itemType, b = machine().itemSlots[1].itemType;
        bool useful = false;
        for (uint8_t item = 1; item < ITEM_TYPE_COUNT; item++) {
            const Recipe *r = recipeFor(item);
            useful |= r && r->machine == type && (!a || r->in[0] == a) && (!b || r->in[1] == b);
        }
        CHECK(useful);
    }
    CHECK(made > 3); // a crusher has a use for one item in 14
    // What went in is in what came out, in the machine or still on the belts.
    if (const uint8_t waiting = machine().itemSlots[1].progress) {
        out[recipeFor(waiting)->in[0]]++;
        out[recipeFor(waiting)->in[1]]++;
    }
    for (const ItemSlot &s : machine().itemSlots) {
        out[s.itemType]++;
    }
    for (uint8_t side = 0; side < 4; side++) {
        out[belts[side]->itemSlots[0].itemType]++;
    }
    for (uint8_t item = 1; item < ITEM_TYPE_COUNT; item++) {
        CHECK(in[item] == out[item]);
    }
}

// The ores under an item, as bits; the way the recipe book leads.
static unsigned ores(uint8_t item, int depth) {
    CHECK(depth <= RECIPE_DEPTH);
    const Recipe *r = recipeFor(item);
    if (!r) {
        return 1u << item;
    }
    return ores(r->in[0], depth + 1) | (r->in[1] ? ores(r->in[1], depth + 1) : 0);
}

int main() {
    int recipes = 0;
    for (uint8_t item = 1; item < ITEM_TYPE_COUNT; item++) {
        const Recipe *r = recipeFor(item);
        if (!r) {
            continue;
        }
        recipes++;
        CHECK(r->out == item);
        for (uint8_t direction = 0; direction < 4; direction++) {
            const uint8_t back = (direction + 2) & 3;
            for (uint8_t a = 0; a < 4; a++) {
                for (uint8_t b = 0; b < 4; b++) {
                    if (a == direction || b == direction || (r->in[1] == ITEM_NONE && (a != back || b != back))) {
                        continue;
                    }
                    fromSides(*r, direction, a, b, false);
                    fromSides(*r, direction, a, b, true);
                }
            }
        }
    }
    for (uint8_t type : {ENTITY_SMELTER, ENTITY_CRUSHER, ENTITY_ROLLER, ENTITY_ASSEMBLER, ENTITY_JEWELLER}) {
        for (uint8_t direction = 0; direction < 4; direction++) {
            mixed(type, direction, type * 4 + direction);
        }
    }
    CHECK(ores(ITEM_ROBOT, 1) == (1u << ITEM_IRON_ORE | 1u << ITEM_COPPER_ORE | 1u << ITEM_SILVER_ORE));
    printf("%d recipes work from every side, and with everything mixed\n", recipes);
    return 0;
}
