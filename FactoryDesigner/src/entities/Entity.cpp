#include "Entity.h"
#include "EntityConveyor.h"
#include "EntityDrill.h"
#include "EntityRamp.h"
#include "EntityProcessor.h"
#include "EntitySplitter.h"
#include "../game/Game.h"
#include "../map/Map.h"

// Behaviour per entity type, indexed by ENTITY_*. Only ENTITY_NONE has none.
static const EntityBehavior *const BEHAVIORS[ENTITY_TYPE_COUNT] = {
    nullptr,                  // ENTITY_NONE
    &entityConveyorBehavior,  // ENTITY_CONVEYOR
    &entityDrillBehavior,     // ENTITY_DRILL
    &entitySmelterBehavior,   // ENTITY_SMELTER
    &entityRampBehavior,      // ENTITY_RAMP
    &entityCrusherBehavior,   // ENTITY_CRUSHER
    &entitySplitterBehavior,  // ENTITY_SPLITTER
    &entityRollerBehavior,    // ENTITY_ROLLER
    &entityAssemblerBehavior, // ENTITY_ASSEMBLER
    &entityJewellerBehavior,  // ENTITY_JEWELLER
};

uint8_t entityIO(const Entity &entity) {
    // Both halves (in, out) turn round by the direction, each within its 4 bits.
    const uint8_t io = BEHAVIORS[entity.type]->io, d = entity.direction;
    const uint8_t in = io >> 4, out = io & 0xF;
    return ((in << d | in >> (4 - d)) & 0xF) << 4 | ((out << d | out >> (4 - d)) & 0xF);
}

void entityDrawSprite(Entity &entity) {
    const SpriteSheet &sheet = *BEHAVIORS[entity.type]->sheet;
    const bool working = entity.working && sheet.workingFrames;
    const uint8_t count = working ? sheet.workingFrames : sheet.idleFrames;
    const uint8_t ticks = working ? sheet.animTicks : BELT_ANIM_TICKS;
    uint8_t frame = sheet.first[entity.direction] + (working ? sheet.idleFrames : 0);
    if (count > 1) {
        frame += (entityTicks / ticks) % count;
    }
    drawTile(sheet.tiles, frame, mapScreenX(entity.x), mapScreenY(entity.y), sheet.flip[entity.direction]);
}

#define PROGRESS_COLOUR C_GREEN

void entityDrawProgress(const Entity &entity, uint16_t done, uint16_t total) {
    if (altMode && done) {
        gfx_fillRect(mapScreenX(entity.x), mapScreenY(entity.y) + GRID_SIZE - 2, done * GRID_SIZE / total, 1, PROGRESS_COLOUR);
    }
}

void entityDrawBlocked(const Entity &entity) {
    if (altMode) {
        int x = mapScreenX(entity.x) + GRID_SIZE - 3, y = mapScreenY(entity.y) + 1;
        gfx_fillRect(x, y, 3, 3, C_BLACK);
        gfx_fillRect(x + 1, y + 1, 1, 1, C_RED);
    }
}

Entity entities[MAP_MAX_CELLS];
uint32_t entityTicks = 0;

static int lastPlaced = -1; // the cell of the last entity placed

void initEntities() {
    for (Entity &e : entities) {
        e = Entity{};
    }
    // The player never places the ramps.
    for (int y = 0; y < LOADING_BAY_H; y++) {
        for (int x = 0; x < mapWidth; x++) {
            if (getTileAt(x, y) == MAP_BAY_DOCK) {
                placeEntity(x, y, ENTITY_RAMP, 0); // faces up, into the bay
            }
        }
    }
    lastPlaced = -1; // a new map, whose cells have nothing to do with the last one
    entityTicks = 0;
}

void resetEntities() {
    for (Entity &e : entities) {
        e.working = 0;
        e.turn = 0;
        for (ItemSlot &s : e.itemSlots) {
            s = ItemSlot{};
        }
    }
    entityTicks = 0;
}

bool canPlaceEntity(uint8_t tileType, uint8_t entityType) {
    if (entityType == ENTITY_NONE || entityType >= ENTITY_TYPE_COUNT) {
        return false;
    }
    if (entityType == ENTITY_RAMP) {
        return tileType == MAP_BAY_DOCK; // ramps go only on the bay's docks (placed by initEntities)
    }
    if (tileType == MAP_BAY || tileType == MAP_BAY_DOCK || tileType == MAP_STONE) {
        return false; // nothing else on the loading bay; nothing on rock
    }
    if (entityType == ENTITY_DRILL) {
        return mapTileOre(tileType) != ITEM_NONE; // a drill needs ore under it
    }
    return true;
}

const char *entityName(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_CONVEYOR:
        return "Belt";
    case ENTITY_DRILL:
        return "Drill";
    case ENTITY_SMELTER:
        return "Smelter";
    case ENTITY_RAMP:
        return "Ramp";
    case ENTITY_CRUSHER:
        return "Crusher";
    case ENTITY_SPLITTER:
        return "Splitter";
    case ENTITY_ROLLER:
        return "Roller";
    case ENTITY_ASSEMBLER:
        return "Assembler";
    case ENTITY_JEWELLER:
        return "Jeweller";
    default:
        return "Nothing";
    }
}

bool placeEntity(int x, int y, uint8_t entityType, uint8_t direction) {
    if (!mapHas(x, y) || !canPlaceEntity(getTileAt(x, y), entityType)) {
        return false;
    }
    if (direction == DIRECTION_FROM_LAST) { // the way the last placed entity faces, or up, to the ramps
        direction = lastPlaced >= 0 ? entities[lastPlaced].direction : 0;
    }
    lastPlaced = mapCell(x, y);
    Entity &e = entities[lastPlaced];
    e = Entity{}; // nothing stays of the one it replaces
    e.type = entityType;
    e.x = x;
    e.y = y;
    e.direction = direction;
    return true;
}

void removeEntity(int x, int y) {
    if (Entity *e = getEntityAt(x, y)) {
        e->type = ENTITY_NONE; // its direction stays, for lastPlaced
    }
}

void setEntityDirection(Entity &entity, uint8_t direction) {
    if (entityCanRotate(entity)) {
        entity.direction = direction & 3;
    }
}

void rotateEntity(Entity &entity) {
    setEntityDirection(entity, entity.direction + 1);
}

Entity *getEntityAt(int x, int y) {
    if (!mapHas(x, y)) {
        return nullptr;
    }
    Entity &e = entities[mapCell(x, y)];
    return e.type != ENTITY_NONE ? &e : nullptr;
}

// The neighbour that takes `from`'s items on side `dir`: `from` outputs there and it takes input from that side.
HOT static Entity *pushTarget(const Entity &from, uint8_t dir) {
    Entity *to = entityNeighbour(from, dir);
    if (!to || to->type == ENTITY_NONE) {
        return nullptr;
    }
    // Each side as it is while the machine faces up: quicker than turning all of them, as entityIO does.
    const bool out = BEHAVIORS[from.type]->io & IO_OUT((dir - from.direction) & 3);
    const bool in = BEHAVIORS[to->type]->io & IO_IN((dir + 2 - to->direction) & 3);
    return out && in ? to : nullptr;
}

HOT bool entityPushOpen(Entity &from, uint8_t dir, uint8_t itemType) {
    Entity *to = pushTarget(from, dir);
    return to && BEHAVIORS[to->type]->accept(*to, itemType, (dir + 2) & 3);
}

HOT bool entityCanPushOpen(const Entity &from, uint8_t dir, uint8_t itemType) {
    const Entity *to = pushTarget(from, dir);
    if (!to || to->type == ENTITY_RAMP) {
        return to; // a ramp takes everything
    }
    Entity copy = *to; // the others only fill their own slots: try it on a copy
    return BEHAVIORS[to->type]->accept(copy, itemType, (dir + 2) & 3);
}

HOT void updateEntities() {
    entityTicks++;
    for (Entity &e : entities) {
        if (e.type != ENTITY_NONE) {
            BEHAVIORS[e.type]->update(e);
        }
    }
}

void drawEntities() {
    clipToMap(); // nothing spills over the bottom bar
    // The cells on screen and one more around them: items on a belt can stick out up to half a cell into the next one.
    MapView v = mapView();
    v.x0 = v.x0 > 0 ? v.x0 - 1 : 0;
    v.y0 = v.y0 > 0 ? v.y0 - 1 : 0;
    v.x1 = v.x1 + 1 < mapWidth ? v.x1 + 1 : mapWidth - 1;
    v.y1 = v.y1 + 1 < mapHeight ? v.y1 + 1 : mapHeight - 1;
    // Two passes, so an item crossing into the next cell is not painted over by its belt.
    for (uint8_t pass = 0; pass < 2; pass++) {
        for (int y = v.y0; y <= v.y1; y++) {
            for (int x = v.x0; x <= v.x1; x++) {
                Entity *e = getEntityAt(x, y);
                if (!e) {
                    continue;
                }
                const EntityBehavior *b = BEHAVIORS[e->type];
                (pass ? b->drawOverlay : b->draw ? b->draw
                                                 : entityDrawSprite)(*e);
            }
        }
    }
    gfx_resetClip();
}
