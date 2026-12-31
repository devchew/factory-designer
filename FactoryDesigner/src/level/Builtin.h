#pragma once

#include "Level.h"

// The one level in the program, until they come from the SD card. Include it in one file only. The other maps are
// for trying out the scrolling: build with -DBUILTIN_MAP=1..3 (the README tells how). They have the same order.
const Level level = {
    .need = {{ITEM_COAL, 15}, {ITEM_IRON_BAR, 10}},
    .needCount = 2,
    .use = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER},
    .useCount = 5,
    .time = {30, 40, 60},
    .cost = {130, 200, 300},
    .price = {0, 3, 25, 60, 0, 80, 20}, // nothing, belt, drill, smelter, ramp, crusher, splitter
};

#ifndef BUILTIN_MAP
#define BUILTIN_MAP 0
#endif

#if BUILTIN_MAP == 0
#define BUILTIN_WIDTH 16
#define BUILTIN_HEIGHT 12
static const char BUILTIN_CELLS[] =
    "....BBBBBB......"
    "....BBBRRR......"
    "................"
    "..c.....c..s..i."
    "......s....s...."
    ".i..........c..."
    "....p..ss.....p."
    ".s.............."
    "..v...i....v..s."
    "......s..p......"
    ".d..s......s..d."
    "................";
#elif BUILTIN_MAP == 1 // the smallest there can be
#define BUILTIN_WIDTH 8
#define BUILTIN_HEIGHT 6
static const char BUILTIN_CELLS[] =
    ".BBBBBB."
    ".BBBRRR."
    "........"
    "c..c...i"
    "........"
    "v......d";
#elif BUILTIN_MAP == 2 // wide: 240 cells
#define BUILTIN_WIDTH 24
#define BUILTIN_HEIGHT 10
static const char BUILTIN_CELLS[] =
    "..................BBBBBB"
    "..................BBBRRR"
    "c......................."
    "......................c."
    "....s......p......s....."
    "........................"
    ".i........s........v...."
    "........................"
    "......................s."
    "v......................d";
#elif BUILTIN_MAP == 3 // tall: 240 cells
#define BUILTIN_WIDTH 10
#define BUILTIN_HEIGHT 24
static const char BUILTIN_CELLS[] =
    "BBBBBB...."
    "BBBRRR...."
    ".........."
    "....c....."
    ".........c"
    ".........."
    "..s......."
    ".........."
    "......i..."
    ".........."
    ".........."
    ".p........"
    ".........."
    ".......s.."
    ".........."
    ".........."
    "...v......"
    ".........."
    ".........."
    "........i."
    ".........."
    "..s......."
    ".........."
    "v........d";
#endif
static_assert(sizeof(BUILTIN_CELLS) == BUILTIN_WIDTH * BUILTIN_HEIGHT + 1 && BUILTIN_WIDTH * BUILTIN_HEIGHT <= MAP_MAX_CELLS,
              "every row of the map is as long as its width");
