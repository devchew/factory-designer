#include "Game.h"
#include "Sounds.h"
#include "../level/Level.h"
#include "../map/Map.h"
#include "../ui/Briefing.h"
#include "../ui/Dialog.h"
#include "../ui/Ui.h"

bool altMode = false;
bool swapAB = false;

static Phase phase = Phase::Build;
static uint8_t speed = 1;
static uint16_t delivered[LEVEL_ORDERS]; // by level.need

#define TICKS_A_SECOND 60 // of entityTicks at x1

Phase gamePhase() {
    return phase;
}

// Back to building, with nothing delivered.
static void toBuild() {
    phase = Phase::Build;
    for (uint16_t &d : delivered) {
        d = 0;
    }
}

// Something the player asked for cannot be done: says why.
static void refuse(const char *why) {
    dialogToast(why);
    sfx(Sfx::Deny);
}

// The first message; `a` builds and `b` rotates.
#define CONTROLS(a, b)                                                                      \
    "D-pad: move\n" a ": build\nHold " a ": a line\n" b ": rotate / next\nHold " b " + </>: pick\n" \
    "SELECT: run / stop\nSTART: menu"

void startLevel() {
    mapViewHeight = MAP_VIEW_H;
    initEntities();
    toBuild();
    speed = 1;
    initUi();
    openBriefing(true);
    sfx(Sfx::Open);
}

void gameShowControls() {
    static bool shown = false;
    if (shown) {
        return;
    }
    shown = true;
    dialogPush("Controls", swapAB ? CONTROLS("B", "A") : CONTROLS("A", "B"));
}

bool gameBuild(int x, int y, uint8_t entityType) {
    const Entity *old = getEntityAt(x, y);
    if (old && old->type == entityType) {
        return false; // already there
    }
    if (!placeEntity(x, y, entityType)) {
        const uint8_t tile = getTileAt(x, y);
        if (tile == MAP_STONE) {
            refuse("Rock: nothing goes here");
        } else if (entityType == ENTITY_DRILL && tile != MAP_BAY && tile != MAP_BAY_DOCK) {
            refuse("A drill needs ore under it");
        }
        return false;
    }
    sfx(Sfx::Place);
    return true;
}

void gameDemolish(int x, int y) {
    const Entity *e = getEntityAt(x, y);
    if (!e || e->type == ENTITY_RAMP) {
        return;
    }
    removeEntity(x, y);
    sfx(Sfx::Remove);
}

bool gameHasMachines() {
    for (const Entity &e : entities) {
        if (e.type != ENTITY_NONE && e.type != ENTITY_RAMP) {
            return true;
        }
    }
    return false;
}

void gameClear() {
    initEntities();
    toBuild();
    sfx(Sfx::Remove);
}

void gameRun() {
    phase = Phase::Run;
    sfx(Sfx::Open);
}

void gameStop() {
    resetEntities();
    toBuild();
    sfx(Sfx::Close);
}

void gameNextSpeed() {
    speed = speed == 4 ? 1 : speed * 2;
    sfx(Sfx::Pick);
}

uint8_t gameSpeed() {
    return speed;
}

static bool orderComplete() {
    for (uint8_t i = 0; i < level.needCount; i++) {
        if (delivered[i] < level.need[i].amount) {
            return false;
        }
    }
    return true;
}

void gameUpdate() {
    // One by one, and none after the last item is in: the clock stops at the same tick at every speed.
    for (uint8_t i = 0; i < speed && phase == Phase::Run; i++) {
        updateEntities();
        if (orderComplete()) {
            phase = Phase::Done;
            sfx(Sfx::Win);
            blinkLed(6);
        }
    }
}

void gameDeliver(uint8_t item) {
    if (phase != Phase::Run) {
        return; // the factory behind the title
    }
    for (uint8_t i = 0; i < level.needCount; i++) {
        if (level.need[i].item == item && delivered[i] < level.need[i].amount && ++delivered[i] == level.need[i].amount) {
            sfx(Sfx::Contract);
        }
    }
}

uint16_t gameDelivered(uint8_t order) {
    return delivered[order];
}

uint16_t gameSeconds() {
    const uint32_t seconds = (entityTicks + TICKS_A_SECOND - 1) / TICKS_A_SECOND;
    return seconds < UINT16_MAX ? seconds : UINT16_MAX;
}

uint32_t gameCost() {
    uint32_t cost = 0;
    for (const Entity &e : entities) {
        cost += level.price[e.type];
    }
    return cost;
}

uint8_t gameRating(uint32_t value, const uint16_t *limits) {
    uint8_t rating = 3;
    while (rating > 0 && value > limits[3 - rating]) {
        rating--;
    }
    return rating;
}
