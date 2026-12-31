#pragma once
#include <stdint.h>

// Items: what drills mine, belts carry, machines make and the loading bay takes.
#define ITEM_NONE 0
#define ITEM_COAL 1
#define ITEM_IRON_ORE 2
#define ITEM_COPPER_ORE 3
#define ITEM_IRON_BAR 4
#define ITEM_COPPER_BAR 5
#define ITEM_DIAMOND 6
#define ITEM_SILVER_ORE 7
#define ITEM_CRUSHED_SILVER 8 // silver ore through a crusher, ready for the smelter
#define ITEM_SILVER_BAR 9
#define ITEM_WIRE 10
#define ITEM_MOTOR 11
#define ITEM_CIRCUIT 12
#define ITEM_RING 13
#define ITEM_ROBOT 14
#define ITEM_TYPE_COUNT 15 // keep = last ITEM_* + 1

// Size of every item sprite.
#define ITEM_W 8
#define ITEM_H 8

// Sprites by type: SPR_ITEMS[ITEM_*] (nullptr for ITEM_NONE).
extern const uint8_t *const SPR_ITEMS[ITEM_TYPE_COUNT];

const char *itemName(uint8_t itemType);
