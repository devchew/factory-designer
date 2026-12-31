#pragma once
#include <stdint.h>
#include "../../config.h"

// Tiles (16x16, 4 bpp) packed by the compiler. The frames of one machine repeat most of their rows, so a pack keeps
// every different row once and, for each frame, 16 row numbers: about half the flash of the plain bitmaps, and no
// pixel lost. The headers the sprite editor writes stay as they are: they are only read while compiling, and what
// is not used otherwise does not get into the program.
//
//   #define const constexpr // the compiler reads the bitmaps only from constexpr arrays, and the editor writes const
//   #include "../sprites/x.h"
//   #undef const
//   static constexpr const uint8_t *ART[] = {SPR_X_U[0], SPR_X_U[1], SPR_X_R[0], SPR_X_R[1]}; // every frame
//   PACK_TILES(X_PACK, ART);                                                                  // frames 0..3
//   drawTile(X_PACK, 2, x, y);                                                                // SPR_X_R[0]

#define TILE_ROW_BYTES (GRID_SIZE / 2)
#define TILE_ROW_WORDS (TILE_ROW_BYTES / 4) // a row is kept as 32-bit words, the left pixels in the low bits: quick to copy and to mirror

// Sprites that are mirror images of others are not kept in flash: the other one is drawn mirrored.
#define FLIP_NONE 0
#define FLIP_H 1 // left <-> right: a machine facing left, from the one facing right
#define FLIP_V 2 // top <-> bottom: facing down, from the one facing up

// What drawing needs of a pack, whatever its size.
struct TileSet {
    const uint32_t (*rows)[TILE_ROW_WORDS];
    const uint8_t (*frames)[GRID_SIZE]; // row numbers, top to bottom
};

template <int ROWS, int FRAMES>
struct TilePack {
    uint32_t rows[ROWS][TILE_ROW_WORDS];
    uint8_t frames[FRAMES][GRID_SIZE];
    constexpr operator TileSet() const { return {rows, frames}; }
};

// Row n of the art: row n % 16 of tile n / 16. `stride`: bytes from a row to the next one in the bitmap.
constexpr bool sameArtRow(const uint8_t *const *art, int stride, int a, int b) {
    const uint8_t *ra = art[a / GRID_SIZE] + a % GRID_SIZE * stride, *rb = art[b / GRID_SIZE] + b % GRID_SIZE * stride;
    for (int i = 0; i < TILE_ROW_BYTES; i++) {
        if (ra[i] != rb[i]) {
            return false;
        }
    }
    return true;
}

// The first row of the art that looks like row n.
constexpr int firstArtRow(const uint8_t *const *art, int stride, int n) {
    int i = 0;
    while (!sameArtRow(art, stride, i, n)) {
        i++;
    }
    return i;
}

constexpr int countArtRows(const uint8_t *const *art, int stride, int tiles) {
    int count = 0;
    for (int n = 0; n < tiles * GRID_SIZE; n++) {
        count += firstArtRow(art, stride, n) == n;
    }
    return count;
}

template <int ROWS, int FRAMES>
constexpr TilePack<ROWS, FRAMES> packTiles(const uint8_t *const (&art)[FRAMES], int stride) {
    static_assert(ROWS <= 256, "a row number is one byte: split the pack in two");
    TilePack<ROWS, FRAMES> pack = {};
    int count = 0;
    for (int n = 0; n < FRAMES * GRID_SIZE; n++) {
        const int first = firstArtRow(art, stride, n);
        if (first == n) {
            for (int i = 0; i < TILE_ROW_BYTES; i++) {
                pack.rows[count][i / 4] |= (uint32_t)art[n / GRID_SIZE][n % GRID_SIZE * stride + i] << (i % 4 * 8);
            }
            pack.frames[n / GRID_SIZE][n % GRID_SIZE] = count++;
        } else {
            pack.frames[n / GRID_SIZE][n % GRID_SIZE] = pack.frames[first / GRID_SIZE][first % GRID_SIZE];
        }
    }
    return pack;
}

#define ART_COUNT(art) ((int)(sizeof(art) / sizeof((art)[0])))
// `art`: pointers to the tiles; `stride`: as in sameArtRow, for tiles cut out of a wider bitmap.
#define PACK_TILES_STRIDE(name, art, stride) \
    static constexpr auto name = packTiles<countArtRows(art, stride, ART_COUNT(art))>(art, stride)
#define PACK_TILES(name, art) PACK_TILES_STRIDE(name, art, TILE_ROW_BYTES)

// Draws frame `frame` of a pack with its top left corner at (x, y), mirrored as `flip` (FLIP_*) says.
void drawTile(const TileSet &set, uint8_t frame, int x, int y, uint8_t flip = FLIP_NONE, int transparent = SPRITE_TRANSPARENT);
