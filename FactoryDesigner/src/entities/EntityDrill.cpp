#include "EntityDrill.h"
#include "../map/Map.h"
#define const constexpr // for PACK_TILES, see SpritePack.h
#include "../sprites/drill.h"
#undef const

// itemSlots[0] is the output buffer: one item. While it is empty, its progress counts frames to the next item.
#define DRILL_TIME 120 // frames per item, 2 s at 60 FPS

// The bit turns while it drills; while its output waits it stands still on its first frame.
#define DRILL_FRAMES 2
static_assert(SPR_DRILL_U_FRAMES == DRILL_FRAMES && SPR_DRILL_R_FRAMES == DRILL_FRAMES && SPR_DRILL_D_FRAMES == DRILL_FRAMES && SPR_DRILL_L_FRAMES == DRILL_FRAMES,
              "a drill sprite has too few frames, or some that are not drawn");
static constexpr const uint8_t *DRILL_ART[] = {
    SPR_DRILL_U[0], SPR_DRILL_U[1],
    SPR_DRILL_R[0], SPR_DRILL_R[1],
    SPR_DRILL_D[0], SPR_DRILL_D[1],
    SPR_DRILL_L[0], SPR_DRILL_L[1],
};
PACK_TILES(DRILL_PACK, DRILL_ART);
static const SpriteSheet DRILL_SHEET = {
    .tiles = DRILL_PACK,
    .first = {0, 2, 4, 6},
    .flip = {},
    .idleFrames = 0,
    .workingFrames = DRILL_FRAMES,
    .animTicks = 10,
};

static void entityDrillUpdate(Entity &entity) {
    ItemSlot &out = entity.itemSlots[0];
    entity.working = out.itemType == ITEM_NONE;
    if (out.itemType == ITEM_NONE) {
        // Mines the ore under it (canPlaceEntity puts drills only on ore).
        if (++out.progress >= DRILL_TIME) {
            out.itemType = mapTileOre(getTileAt(entity.x, entity.y));
            out.progress = 0;
        } else {
            return;
        }
    }
    // Pushes the item into the entity in front of the drill, at once or as soon as there is room.
    if (entityPush(entity, entity.direction, out.itemType)) {
        out = ItemSlot{};
    }
}

// Alt mode: how far the next item is, or that it waits for room in front.
static void entityDrillOverlay(Entity &entity) {
    const ItemSlot &out = entity.itemSlots[0];
    if (out.itemType != ITEM_NONE) {
        entityDrawBlocked(entity);
    } else {
        entityDrawProgress(entity, out.progress, DRILL_TIME);
    }
}

const EntityBehavior entityDrillBehavior = {
    .sheet = &DRILL_SHEET,
    .io = IO_OUT(0),
    .update = entityDrillUpdate,
    .draw = nullptr,
    .accept = nullptr, // nothing comes in
    .drawOverlay = entityDrillOverlay,
};
