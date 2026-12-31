#include "SpritePack.h"

static_assert(TILE_ROW_WORDS == 2, "drawTile copies and mirrors rows of two words");

// The 8 pixels of a word the other way round: its bytes, and the two pixels in each.
static uint32_t mirrorPixels(uint32_t w) {
    w = w << 16 | w >> 16;
    w = (w & 0x00FF00FF) << 8 | (w >> 8 & 0x00FF00FF);
    return (w & 0x0F0F0F0F) << 4 | (w >> 4 & 0x0F0F0F0F);
}

void drawTile(const TileSet &set, uint8_t frame, int x, int y, uint8_t flip, int transparent) {
    uint32_t tile[GRID_SIZE][TILE_ROW_WORDS];
    const uint8_t *numbers = set.frames[frame];
    for (uint8_t j = 0; j < GRID_SIZE; j++) {
        const uint32_t *row = set.rows[numbers[flip == FLIP_V ? GRID_SIZE - 1 - j : j]];
        const bool mirrored = flip == FLIP_H;
        tile[j][0] = mirrored ? mirrorPixels(row[1]) : row[0];
        tile[j][1] = mirrored ? mirrorPixels(row[0]) : row[1];
    }
    gfx_blit((const uint8_t *)tile, x, y, GRID_SIZE, GRID_SIZE, transparent);
}
