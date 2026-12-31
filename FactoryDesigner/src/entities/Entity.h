#pragma once
#include <stdint.h>
#include "../../config.h"
#include "../game/Items.h"
#include "../gfx/SpritePack.h"
#include "../map/Map.h"

#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_SMELTER 3    // ore -> bars
#define ENTITY_RAMP 4       // delivers items into the loading bay
#define ENTITY_CRUSHER 5    // crushes ore that must be crushed before smelting (silver)
#define ENTITY_SPLITTER 6   // one belt in at the back, out in turn to the left and the right
#define ENTITY_ROLLER 7     // copper bars -> wire
#define ENTITY_ASSEMBLER 8  // two items -> motors, circuits, robots
#define ENTITY_JEWELLER 9   // silver bars and diamonds -> rings
#define ENTITY_TYPE_COUNT 10 // keep = last ENTITY_* + 1

#define DEMOLISH_ENTITY 0xFF // Special value for removing an entity

#define MAX_ITEM_SLOTS 2 // Max number of item slots per entity

struct ItemSlot {
    uint8_t itemType : 6; // 0 = empty
    uint8_t inDir : 2;    // direction it was moving when it came in (0 up .. 3 left); belts draw its path from it
    uint8_t progress;     // 0-255, for processing items (e.g., crushing)
};
static_assert(ITEM_TYPE_COUNT <= 1 << 6, "an item's type has 6 bits in an ItemSlot");

// each direction is a bitmask, so we can combine them to represent multiple directions
// first 4 bits are for input directions, next 4 bits are for output directions
namespace ItemDirection {
constexpr uint8_t NONE = 0;         // b00000000
constexpr uint8_t INPUT_UP = 16;    // b00010000
constexpr uint8_t INPUT_RIGHT = 32; // b00100000
constexpr uint8_t INPUT_DOWN = 64;  // b01000000
constexpr uint8_t INPUT_LEFT = 128; // b10000000
constexpr uint8_t OUTPUT_UP = 1;    // b00000001
constexpr uint8_t OUTPUT_RIGHT = 2; // b00000010
constexpr uint8_t OUTPUT_DOWN = 4;  // b00000100
constexpr uint8_t OUTPUT_LEFT = 8;  // b00001000
} // namespace ItemDirection

// Bit for input / output on side `dir` (0 up, 1 right, 2 down, 3 left).
#define IO_IN(dir) ((uint8_t)(ItemDirection::INPUT_UP << (dir)))
#define IO_OUT(dir) ((uint8_t)(ItemDirection::OUTPUT_UP << (dir)))

// Step to the neighbour on side `dir`.
static const int8_t DIR_DX[4] = {0, 1, 0, -1};
static const int8_t DIR_DY[4] = {-1, 0, 1, 0};

// Only what cannot be worked out from the type and the direction: sprites, sides and times are in the behaviours, in
// flash. All 0 is an empty one, so `entities` costs no flash either.
struct Entity {
    uint8_t type; // ENTITY_*
    uint8_t x, y;
    uint8_t direction : 2; // 0: up, 1: right, 2: down, 3: left
    uint8_t working : 1;   // it has all it needs and takes nothing more; which of the two loops of its sheet is drawn
    uint8_t turn : 1;      // splitter: the side the next item goes to, 0 left, 1 right
    ItemSlot itemSlots[MAX_ITEM_SLOTS];
};

static_assert(sizeof(Entity) == 8, "there are MAP_MAX_CELLS of these in RAM");

// How a machine looks: its frames in a pack, for each direction the idle ones, then the working ones.
struct SpriteSheet {
    TileSet tiles;
    uint8_t first[4];      // its first frame, by direction
    uint8_t flip[4];       // FLIP_*, by direction
    uint8_t idleFrames;    // looped at the belts' pace while not working; 0 = holds the first working frame
    uint8_t workingFrames; // looped while working; 0 = looks the same as idle
    uint8_t animTicks;     // updates per working frame
};

// For what runs for every machine in every update, up to 960 times a frame on a full map at x4: the sketch is built
// for size, these for speed.
#ifdef __clang__ // the tests on a PC
#define HOT
#else
#define HOT __attribute__((optimize("O2")))
#endif

struct EntityBehavior {
    const SpriteSheet *sheet;
    uint8_t io; // the sides it takes items from and puts them out to (IO_IN, IO_OUT) while it faces up; they turn with it
    void (*update)(Entity &e);
    void (*draw)(Entity &e); // nullptr = entityDrawSprite
    // Takes `itemType` coming in from side `fromSide` into its own slots; false = no room.
    // entityPush has already checked the sides. nullptr = accepts nothing.
    bool (*accept)(Entity &e, uint8_t itemType, uint8_t fromSide);
    void (*drawOverlay)(Entity &e); // drawn after every entity, e.g. items on belts
};

// The sides (IO_IN, IO_OUT) of an entity as it faces now.
uint8_t entityIO(const Entity &entity);
// Draws the entity at its cell from its sheet, its frame picked from the idle or the working ones by
// entityTicks, so every entity at the same pace is in step (belts line up).
void entityDrawSprite(Entity &entity);
// Alt mode (altMode, Game.h) only, for a drawOverlay: a progress bar along the bottom of the cell,
// `done` of `total`; and a red dot in its top right corner for an output that is stuck.
void entityDrawProgress(const Entity &entity, uint16_t done, uint16_t total);
void entityDrawBlocked(const Entity &entity);

// The machine on each cell of the map, by mapCell. So they are updated in the order of the map: what a factory does
// depends only on how it is laid out, not on the order it was built in.
extern Entity entities[MAP_MAX_CELLS];

// Updates since the machines were last empty. It is the game's clock (60 a second at normal speed), and what the
// sprites are animated by: machines stand still while the time does.
extern uint32_t entityTicks;

void initEntities(); // after loadMap: an empty map, with a ramp on every dock of the loading bay
// Every machine as if it had just been built: nothing on the belts or in the works, entityTicks at 0.
void resetEntities();
// Whether an entity of `entityType` may be built on a map tile of `tileType` (MAP_*).
bool canPlaceEntity(uint8_t tileType, uint8_t entityType);
const char *entityName(uint8_t entityType);
// Places the entity at (x, y), replacing what is there; false (and nothing done) if canPlaceEntity says no.
// It faces `direction` (0 up .. 3 left), or by default the way the last placed entity faced.
#define DIRECTION_FROM_LAST 0xFF
bool placeEntity(int x, int y, uint8_t entityType, uint8_t direction = DIRECTION_FROM_LAST);
void removeEntity(int x, int y);
// Turns the entity to face `direction` (0 up .. 3 left); its items stay. The ramps keep facing up.
void setEntityDirection(Entity &entity, uint8_t direction);
// Turns it a quarter clockwise.
void rotateEntity(Entity &entity);
// Whether it can be turned: every machine but the ramps.
inline bool entityCanRotate(const Entity &entity) {
    return entity.type != ENTITY_RAMP;
}
Entity *getEntityAt(int x, int y);
void updateEntities();
void drawEntities();

// The cell next to one of `entities` on side `dir`, with a machine or empty; nullptr past the edge of the map.
inline Entity *entityNeighbour(const Entity &from, uint8_t dir) {
    Entity *e = const_cast<Entity *>(&from);
    if (dir & 1) {
        return dir == 1 ? (from.x + 1 < mapWidth ? e + 1 : nullptr) : (from.x > 0 ? e - 1 : nullptr);
    }
    return dir ? (from.y + 1 < mapHeight ? e + mapWidth : nullptr) : (from.y > 0 ? e - mapWidth : nullptr);
}

// Whether what is on side `dir` surely takes nothing now: a full belt or splitter, or a working machine. In a jam every
// machine on the map asks in every update: this answers most of them without a call.
inline bool entityJammed(const Entity &from, uint8_t dir) {
    const Entity *to = entityNeighbour(from, dir);
    return to && (to->working || ((to->type == ENTITY_CONVEYOR || to->type == ENTITY_SPLITTER) && to->itemSlots[1].itemType != ITEM_NONE));
}

// Hands `itemType` to the neighbour on side `dir`, if `from` outputs there, the neighbour
// takes input from that side and has room. The only way items move between entities.
bool entityPushOpen(Entity &from, uint8_t dir, uint8_t itemType); // the same for one that is not jammed
inline bool entityPush(Entity &from, uint8_t dir, uint8_t itemType) {
    return !entityJammed(from, dir) && entityPushOpen(from, dir, itemType);
}
// Whether entityPush would take the item now, with nothing moved.
bool entityCanPushOpen(const Entity &from, uint8_t dir, uint8_t itemType);
inline bool entityCanPush(const Entity &from, uint8_t dir, uint8_t itemType) {
    return !entityJammed(from, dir) && entityCanPushOpen(from, dir, itemType);
}
