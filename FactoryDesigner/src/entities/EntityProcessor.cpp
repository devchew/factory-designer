#include "EntityProcessor.h"
#include "../map/Map.h"
#define const constexpr // for PACK_TILES, see SpritePack.h
#include "../sprites/crusher.h"
#include "../sprites/smelter.h"
#undef const

// What goes in and what comes out. A machine that needs two items lists both, in any order, and takes them from
// its back and its sides; the others have ITEM_NONE as the second one.
struct Recipe {
    uint8_t machine;
    uint8_t in[2];
    uint8_t out;
};
static const Recipe RECIPES[] = {
    {ENTITY_SMELTER, {ITEM_IRON_ORE, ITEM_NONE}, ITEM_IRON_BAR},
    {ENTITY_SMELTER, {ITEM_COPPER_ORE, ITEM_NONE}, ITEM_COPPER_BAR},
    {ENTITY_SMELTER, {ITEM_CRUSHED_SILVER, ITEM_NONE}, ITEM_SILVER_BAR},
    {ENTITY_CRUSHER, {ITEM_SILVER_ORE, ITEM_NONE}, ITEM_CRUSHED_SILVER},
};

// Frames per item, by machine. At most 255: the progress is one byte.
static uint8_t processTime(const Entity &entity) {
    return entity.type == ENTITY_CRUSHER ? 120 : 150; // 2 s, 2.5 s at 60 FPS
}

// itemSlots[i].itemType: the ingredient in[i] of the recipe; itemSlots[0].progress: frames done.
// The result waiting to go out has no slot of its own (it would cost every entity 2 bytes of RAM): it is kept in
// the progress of the second one, which has no other use here.
#define processorOut(e) ((e).itemSlots[1].progress)

// The recipe with `a` and `b` in its two places. ITEM_NONE in one that needs an item: still to come, if `partly`.
static const Recipe *findRecipe(uint8_t machine, uint8_t a, uint8_t b, bool partly) {
    for (const Recipe &r : RECIPES) {
        if (r.machine == machine && (r.in[0] == a || (partly && a == ITEM_NONE)) && (r.in[1] == b || (partly && b == ITEM_NONE))) {
            return &r;
        }
    }
    return nullptr;
}

HOT static void entityProcessorUpdate(Entity &entity) {
    ItemSlot *in = entity.itemSlots;
    if (in[0].progress > 0 && in[0].progress + 1 < processTime(entity)) {
        in[0].progress++; // in the works: it has all it needs, and nothing more comes in
        return;
    }
    const Recipe *recipe = in[0].itemType == ITEM_NONE ? nullptr : findRecipe(entity.type, in[0].itemType, in[1].itemType, false);
    entity.working = recipe != nullptr;

    if (processorOut(entity) == ITEM_NONE) {
        if (!recipe || ++in[0].progress < processTime(entity)) {
            return;
        }
        in[0] = in[1] = ItemSlot{};
        entity.working = false; // room for the next ones
        processorOut(entity) = recipe->out;
    }
    // The result goes out at once, or waits for room (and the next items wait for it).
    if (entityPush(entity, entity.direction, processorOut(entity))) {
        processorOut(entity) = ITEM_NONE;
    }
}

// Takes an item (entityPush has checked the side) into the first free place where some recipe, together with what
// is already in, has a use for it.
static bool entityProcessorAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    ItemSlot *in = entity.itemSlots;
    const uint8_t a = in[0].itemType, b = in[1].itemType;
    if (a == ITEM_NONE && findRecipe(entity.type, itemType, b, true)) {
        in[0].itemType = itemType;
    } else if (b == ITEM_NONE && findRecipe(entity.type, a, itemType, true)) {
        in[1].itemType = itemType;
    } else {
        return false;
    }
    return true;
}

// Alt mode: the progress bar, and the dot while the finished item cannot go out.
static void entityProcessorOverlay(Entity &entity) {
    entityDrawProgress(entity, entity.itemSlots[0].progress, processTime(entity));
    if (processorOut(entity) != ITEM_NONE) {
        entityDrawBlocked(entity);
    }
}

// Every frame of a machine's sprites: 2 idle ones, then 2 working ones, for each direction drawn.
#define PROCESSOR_FRAMES 4
#define ART_FRAMES(sprite) sprite[0], sprite[1], sprite[2], sprite[3]

static_assert(SPR_SMELTER_U_FRAMES == PROCESSOR_FRAMES && SPR_SMELTER_R_FRAMES == PROCESSOR_FRAMES && SPR_SMELTER_D_FRAMES == PROCESSOR_FRAMES, "every frame of the smelter is in its pack");
static constexpr const uint8_t *SMELTER_ART[] = {ART_FRAMES(SPR_SMELTER_U), ART_FRAMES(SPR_SMELTER_R), ART_FRAMES(SPR_SMELTER_D)};
PACK_TILES(SMELTER_PACK, SMELTER_ART);
static const SpriteSheet SMELTER_SHEET = {
    .tiles = SMELTER_PACK,
    .first = {0, 4, 8, 4}, // left is right mirrored
    .flip = {FLIP_NONE, FLIP_NONE, FLIP_NONE, FLIP_H},
    .idleFrames = 2,
    .workingFrames = 2,
    .animTicks = 8, // the glow flickers
};

static_assert(SPR_CRUSHER_U_FRAMES == PROCESSOR_FRAMES && SPR_CRUSHER_R_FRAMES == PROCESSOR_FRAMES, "every frame of the crusher is in its pack");
static constexpr const uint8_t *CRUSHER_ART[] = {ART_FRAMES(SPR_CRUSHER_U), ART_FRAMES(SPR_CRUSHER_R)};
PACK_TILES(CRUSHER_PACK, CRUSHER_ART);
static const SpriteSheet CRUSHER_SHEET = {
    .tiles = CRUSHER_PACK,
    .first = {0, 4, 0, 4}, // down is up mirrored, left is right mirrored
    .flip = {FLIP_NONE, FLIP_NONE, FLIP_V, FLIP_H},
    .idleFrames = 2,
    .workingFrames = 2,
    .animTicks = 5, // the rollers turn
};

// The machines share the code; processTime and RECIPES tell them apart by type.
#define PROCESSOR(sheet_, io_)                 \
    {                                          \
        .sheet = &sheet_,                      \
        .io = io_,                             \
        .update = entityProcessorUpdate,       \
        .draw = nullptr,                       \
        .accept = entityProcessorAccept,       \
        .drawOverlay = entityProcessorOverlay, \
    }
const EntityBehavior entitySmelterBehavior = PROCESSOR(SMELTER_SHEET, PROCESSOR_IO_ONE);
const EntityBehavior entityCrusherBehavior = PROCESSOR(CRUSHER_SHEET, PROCESSOR_IO_ONE);
