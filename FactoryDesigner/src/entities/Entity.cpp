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
    nullptr,                 // ENTITY_NONE
    &entityConveyorBehavior, // ENTITY_CONVEYOR
    &entityDrillBehavior,    // ENTITY_DRILL
    &entitySmelterBehavior,  // ENTITY_SMELTER
    &entityRampBehavior,     // ENTITY_RAMP
    &entityCrusherBehavior,  // ENTITY_CRUSHER
    &entitySplitterBehavior, // ENTITY_SPLITTER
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
    const uint8_t ticks = working ? sheet.animTicks : beltAnimTicks;
    uint8_t frame = sheet.first[entity.direction] + (working ? sheet.idleFrames : 0);
    if (count > 1) {
        frame += (chgame.frameCount / ticks) % count;
    }
    drawTile(sheet.tiles, frame, entity.x * GRID_SIZE, mapScreenY(entity.y), sheet.flip[entity.direction]);
}

#define PROGRESS_COLOUR C_GREEN

void entityDrawProgress(const Entity &entity, uint16_t done, uint16_t total) {
    if (altMode && done) {
        gfx_fillRect(entity.x * GRID_SIZE, mapScreenY(entity.y) + GRID_SIZE - 2, done * GRID_SIZE / total, 1, PROGRESS_COLOUR);
    }
}

void entityDrawBlocked(const Entity &entity) {
    if (altMode) {
        int x = entity.x * GRID_SIZE + GRID_SIZE - 3, y = mapScreenY(entity.y) + 1;
        gfx_fillRect(x, y, 3, 3, C_BLACK);
        gfx_fillRect(x + 1, y + 1, 1, 1, C_RED);
    }
}

Entity entities[MAX_ENTITIES];
uint8_t entitiesMap[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];

uint8_t lastPlacedEntityIndex = ENTITY_MAP_NONE; // Keep track of the last placed entity index

void initEntities() {
    for (int i = 0; i < MAX_ENTITIES; i++) {
        entities[i] = Entity{}; // also on a new game: no machine of the last one stays
    }
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            entitiesMap[i][j] = ENTITY_MAP_NONE; // No entity
        }
    }
    // Every dock of the loading bay gets its ramp; the player never places them.
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            if (getTileAt(i, j) == MAP_BAY_DOCK) {
                placeEntity(i, j, ENTITY_RAMP, 0); // faces up, into the bay
            }
        }
    }
    lastPlacedEntityIndex = ENTITY_MAP_NONE; // the player's first entity does not face like a ramp
}

uint8_t getFirstFreeEntityIndex() {
    for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type == ENTITY_NONE) {
            return i;
        }
    }
    return MAX_ENTITIES; // No free entity
}

bool canPlaceEntity(uint8_t tileType, uint8_t entityType) {
    if (entityType == ENTITY_NONE || entityType >= ENTITY_TYPE_COUNT) {
        return false;
    }
    if (entityType == ENTITY_RAMP) {
        return tileType == MAP_BAY_DOCK; // ramps go only on the bay's docks (placed by initEntities)
    }
    if (tileType == MAP_BAY || tileType == MAP_BAY_DOCK || tileType == MAP_STONE) {
        return false; // nothing else on the loading bay; nothing on rock until it is blown up
    }
    if (entityType == ENTITY_DRILL) {
        return mapTileOre(tileType) != ITEM_NONE; // a drill needs ore under it
    }
    return true;
}

const char *entityName(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_CONVEYOR:
        return "Conveyor";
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
    default:
        return "Nothing";
    }
}

bool placeEntity(int x, int y, uint8_t entityType, uint8_t direction) {
    if (x >= 0 && x < MAP_TILES_WIDTH && y >= 0 && y < MAP_MAX_HEIGHT && canPlaceEntity(getTileAt(x, y), entityType)) {
        removeEntity(x, y); // Remove any existing entity at this position
        uint8_t firstFreeEntityIndex = getFirstFreeEntityIndex();
        if (firstFreeEntityIndex == MAX_ENTITIES) {
            // No free entity slot available
            return false;
        }
        if (direction == DIRECTION_FROM_LAST) { // the way the last placed entity faces, or right
            direction = lastPlacedEntityIndex != ENTITY_MAP_NONE ? entities[lastPlacedEntityIndex].direction : 1;
        }
        Entity &e = entities[firstFreeEntityIndex];
        e = Entity{}; // drop the items left by the slot's previous entity
        e.type = entityType;
        e.x = x;
        e.y = y;
        e.direction = direction;

        entitiesMap[x][y] = firstFreeEntityIndex;
        lastPlacedEntityIndex = firstFreeEntityIndex;
        return true;
    }
    return false;
}

void removeEntity(int x, int y) {
    Entity *e = getEntityAt(x, y);
    if (!e) {
        return;
    }
    e->type = ENTITY_NONE; // frees the slot, drawEntities skips it
    entitiesMap[x][y] = ENTITY_MAP_NONE;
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
    if (x >= 0 && x < MAP_TILES_WIDTH && y >= 0 && y < MAP_MAX_HEIGHT) {
        uint8_t entityIndex = entitiesMap[x][y];
        if (entityIndex != ENTITY_MAP_NONE) {
            return &entities[entityIndex];
        }
    }
    return nullptr;
}

// The neighbour that takes `from`'s items on side `dir`: `from` outputs there and it takes input from that side.
static Entity *pushTarget(const Entity &from, uint8_t dir) {
    if (!(entityIO(from) & IO_OUT(dir))) {
        return nullptr;
    }
    Entity *to = getEntityAt(from.x + DIR_DX[dir], from.y + DIR_DY[dir]);
    return to && (entityIO(*to) & IO_IN((dir + 2) & 3)) ? to : nullptr;
}

bool entityPush(Entity &from, uint8_t dir, uint8_t itemType) {
    Entity *to = pushTarget(from, dir);
    return to && BEHAVIORS[to->type]->accept(*to, itemType, (dir + 2) & 3);
}

bool entityCanPush(const Entity &from, uint8_t dir, uint8_t itemType) {
    const Entity *to = pushTarget(from, dir);
    if (!to || to->type == ENTITY_RAMP) {
        return to; // a ramp takes everything (and its accept sells it: not to be tried)
    }
    Entity copy = *to; // the others only fill their own slots: try it on a copy
    return BEHAVIORS[to->type]->accept(copy, itemType, (dir + 2) & 3);
}

void updateEntities() {
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE) {
            BEHAVIORS[entities[i].type]->update(entities[i]);
        }
    }
}

// An entity is drawn if its row, or a row next to it, is on screen: items on a belt
// can stick out up to half a cell into the neighbouring row.
static bool isEntityOnScreen(const Entity &entity) {
    return isRowVisible(entity.y) || isRowVisible(entity.y - 1) || isRowVisible(entity.y + 1);
}

void drawEntities() {
    updateBeltAnimTicks();
    // Keep everything inside the map area, so nothing spills over the bottom bar.
    gfx_setClip(0, 0, MAP_TILES_WIDTH * GRID_SIZE, MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE);
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE && isEntityOnScreen(entities[i])) {
            const EntityBehavior *b = BEHAVIORS[entities[i].type];
            (b->draw ? b->draw : entityDrawSprite)(entities[i]);
        }
    }
    // Second pass, so an item crossing into the next cell is not painted over by its belt.
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE && isEntityOnScreen(entities[i])) {
            BEHAVIORS[entities[i].type]->drawOverlay(entities[i]);
        }
    }
    gfx_resetClip();
}
