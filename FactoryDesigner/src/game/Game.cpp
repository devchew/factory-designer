#include "Game.h"
#include "Sounds.h"
#include "../level/Builtin.h"
#include "../map/Map.h"
#include "../ui/Dialog.h"
#include "../ui/Ui.h"

bool altMode = false;
bool swapAB = false;

// Something the player asked for cannot be done: says why.
static void refuse(const char *why) {
    dialogToast(why);
    sfx(Sfx::Deny);
}

void startGame() {
    loadMap(BUILTIN_CELLS, BUILTIN_WIDTH, BUILTIN_HEIGHT);
    mapViewHeight = MAP_VIEW_H;
    initEntities();
    initUi();
    dialogPush("Controls", swapAB ? "D-pad: move\nA: build\nHold A + D-pad:\n  a line of belts\nB: rotate\nSELECT: machine\nSTART: menu"
                                  : "D-pad: move\nB: build\nHold B + D-pad:\n  a line of belts\nA: rotate\nSELECT: machine\nSTART: menu");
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

void gameClear() {
    initEntities();
    sfx(Sfx::Remove);
}
