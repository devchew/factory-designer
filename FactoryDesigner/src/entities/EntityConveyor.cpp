#include "EntityConveyor.h"
#include "../game/Game.h"
#include "../map/Map.h"
#define const constexpr // for PACK_TILES, see SpritePack.h
#include "../sprites/conveyor.h"
#undef const

// Items on a belt: itemSlots[0] is the one in front, the next ones follow it.
// progress is the position in the cell: 0 = entry edge, 255 = exit edge.
// Progress per frame: beltSpeed(), 4 at first (64 frames, ~1 s at 60 FPS, a cell), more with upgrades.
#define CONVEYOR_GAP 128 // min. progress between two items: 256 / 128 = 2 items a cell

#define CONVEYOR_FRAMES SPR_CONVEYOR_U_FRAMES
static_assert(CONVEYOR_FRAMES == 2 && SPR_CONVEYOR_R_FRAMES == CONVEYOR_FRAMES && SPR_CONVEYOR_UR_FRAMES == CONVEYOR_FRAMES && SPR_CONVEYOR_RU_FRAMES == CONVEYOR_FRAMES &&
                  SPR_CONVEYOR_RD_FRAMES == CONVEYOR_FRAMES && SPR_CONVEYOR_DR_FRAMES == CONVEYOR_FRAMES,
              "every frame of the belts is in their pack");
static constexpr const uint8_t *CONVEYOR_ART[] = {
    SPR_CONVEYOR_U[0], SPR_CONVEYOR_U[1],
    SPR_CONVEYOR_UR[0], SPR_CONVEYOR_UR[1],
    SPR_CONVEYOR_RU[0], SPR_CONVEYOR_RU[1],
    SPR_CONVEYOR_R[0], SPR_CONVEYOR_R[1],
    SPR_CONVEYOR_RD[0], SPR_CONVEYOR_RD[1],
    SPR_CONVEYOR_DR[0], SPR_CONVEYOR_DR[1],
};
PACK_TILES(CONVEYOR_PACK, CONVEYOR_ART);

// First frame by [direction items come in][direction they go out], 0 up, 1 right, 2 down:
// equal = straight belt, perpendicular = corner, opposite = unused.
// Belts to or from the left, and the one straight down, are these mirrored: see drawBelt.
static const uint8_t CONVEYOR_FIRST[3][3] = {
    /* in up    */ {0, 2, 0},
    /* in right */ {4, 6, 8},
    /* in down  */ {0, 10, 0},
};

static void drawBelt(const Entity &entity, uint8_t in, uint8_t out) {
    uint8_t flip = FLIP_NONE;
    if (in == 3 || out == 3) {
        flip = FLIP_H; // left is right mirrored
        in = in == 3 ? 1 : in;
        out = out == 3 ? 1 : out;
    } else if (in == 2 && out == 2) {
        flip = FLIP_V;
        in = out = 0;
    }
    uint8_t frame = CONVEYOR_FIRST[in][out] + chgame.frameCount / beltAnimTicks % CONVEYOR_FRAMES;
    drawTile(CONVEYOR_PACK, frame, entity.x * GRID_SIZE, mapScreenY(entity.y), flip);
}

// The pattern moves 4 px a frame (half its period, so 2 frames make the loop); at beltSpeed() an item
// moves 4 px in this many game frames, so both go together.
uint8_t beltAnimTicks = 0;
void updateBeltAnimTicks() {
    beltAnimTicks = 4 * 256 / GRID_SIZE / beltSpeed();
}

static void entityConveyorUpdate(Entity &entity) {
    ItemSlot *s = entity.itemSlots;
    if (s[0].itemType == ITEM_NONE) {
        return; // slots are kept packed: no front item, no items
    }
    const uint8_t speed = beltSpeed();

    // Front item: ride to the exit edge, then wait there until the neighbour takes it.
    s[0].progress = s[0].progress > 255 - speed ? 255 : s[0].progress + speed;
    if (s[0].progress == 255 && entityPush(entity, entity.direction, s[0].itemType)) {
        for (uint8_t i = 0; i + 1 < MAX_ITEM_SLOTS; i++) {
            s[i] = s[i + 1];
        }
        s[MAX_ITEM_SLOTS - 1] = ItemSlot{};
        return;
    }

    // The others follow, at least CONVEYOR_GAP behind the one ahead, so a jam builds up by itself.
    for (uint8_t i = 1; i < MAX_ITEM_SLOTS && s[i].itemType != ITEM_NONE; i++) {
        uint8_t limit = s[i - 1].progress >= CONVEYOR_GAP ? s[i - 1].progress - CONVEYOR_GAP : 0;
        uint8_t next = s[i].progress > 255 - speed ? 255 : s[i].progress + speed;
        if (next > limit) {
            next = limit;
        }
        if (next > s[i].progress) { // never backwards
            s[i].progress = next;
        }
    }
}

// Room at the entry edge: a free slot and the last item far enough in.
static bool entityConveyorAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    ItemSlot *s = entity.itemSlots;
    uint8_t i = 0;
    while (i < MAX_ITEM_SLOTS && s[i].itemType != ITEM_NONE) {
        i++;
    }
    if (i == MAX_ITEM_SLOTS || (i > 0 && s[i - 1].progress < CONVEYOR_GAP)) {
        return false;
    }
    s[i].itemType = itemType;
    s[i].progress = 0;
    s[i].inDir = (fromSide + 2) % 4; // came in from the top = moving down
    return true;
}

// True if the entity on side `side` of this one outputs into it: a conveyor pointing here, a drill or
// a smelter facing here, any machine with an output on that side (entityIO), not only belts.
static bool feedsFrom(const Entity &entity, uint8_t side) {
    Entity *n = getEntityAt(entity.x + DIR_DX[side], entity.y + DIR_DY[side]);
    return n && (entityIO(*n) & IO_OUT((side + 2) % 4));
}

// Direction items come in: straight unless the only feeder is on one side.
static uint8_t conveyorInput(const Entity &entity) {
    uint8_t out = entity.direction & 3;
    uint8_t back = (out + 2) % 4, left = (out + 3) % 4, right = (out + 1) % 4;
    if (feedsFrom(entity, back)) {
        return out;
    }
    bool fromLeft = feedsFrom(entity, left), fromRight = feedsFrom(entity, right);
    if (fromLeft != fromRight) {
        return fromLeft ? right : left; // fed from the left, items move right
    }
    return out;
}

// Picks a straight or corner sprite from the neighbours, so it follows any change to them.
static void entityConveyorDraw(Entity &entity) {
    drawBelt(entity, conveyorInput(entity), entity.direction);
}

// Items move in two halves: from the edge they came in by to the centre, then from the centre
// to the exit edge. In from the back: a line; in from a side: an L, like a corner,
// whatever the belt's sprite shows.
static void entityConveyorDrawItems(Entity &entity) {
    uint8_t out = entity.direction & 3;
    const int half = GRID_SIZE / 2;
    int cx = entity.x * GRID_SIZE + half, cy = mapScreenY(entity.y) + half;
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        const ItemSlot &slot = entity.itemSlots[i];
        if (slot.itemType == ITEM_NONE) {
            break;
        }
        int t = slot.progress * GRID_SIZE / 256; // 0..GRID_SIZE-1 px into the cell
        uint8_t in = slot.inDir;
        int px, py;
        if (t < half) {
            px = cx - DIR_DX[in] * (half - t);
            py = cy - DIR_DY[in] * (half - t);
        } else {
            px = cx + DIR_DX[out] * (t - half);
            py = cy + DIR_DY[out] * (t - half);
        }
        gfx_blit(SPR_ITEMS[slot.itemType], px - ITEM_W / 2, py - ITEM_H / 2, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    }
}

const EntityBehavior entityConveyorBehavior = {
    .sheet = nullptr,                                   // draws itself
    .io = IO_OUT(0) | IO_IN(1) | IO_IN(2) | IO_IN(3), // out where it points, in from the other three sides
    .update = entityConveyorUpdate,
    .draw = entityConveyorDraw,
    .accept = entityConveyorAccept,
    .drawOverlay = entityConveyorDrawItems,
};
