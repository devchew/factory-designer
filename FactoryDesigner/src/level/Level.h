#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// What a level asks for and what it allows. Its map is loaded apart (loadMap).

#define LEVEL_ORDERS 3 // at most

struct LevelOrder {
    uint8_t item;    // ITEM_*
    uint16_t amount; // 1-999
};

struct Level {
    LevelOrder need[LEVEL_ORDERS];
    uint8_t needCount;
    uint8_t use[ENTITY_TYPE_COUNT]; // the machines allowed (ENTITY_*), in the order they are picked in
    uint8_t useCount;
    uint16_t time[3];                  // at most so many seconds for 3, 2, 1 stars
    uint16_t cost[3];                  // at most so many $ for 3, 2, 1 coins
    uint16_t price[ENTITY_TYPE_COUNT]; // of a machine, by ENTITY_*
};

extern const Level level; // the one being played
