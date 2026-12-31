#pragma once

// The one map in the program, until the levels come from the SD card. Include it in one file only. The others are
// for trying out the scrolling: build with -DBUILTIN_MAP=1..3 (the README tells how).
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
