#include "Map.h"
#include "../gfx/SpritePack.h"
#define const constexpr // for PACK_TILES, see SpritePack.h
#include "../sprites/map.h"
#include "../sprites/loading_bay.h"
#undef const

// The ground, by MAP_*. The loading bay is one picture, see drawMap.
static constexpr const uint8_t *TILE_ART[MAP_TILE_COUNT] = {
    SPR_EMPTY,           // MAP_EMPTY
    SPR_STONE,           // MAP_STONE
    SPR_IRON,            // MAP_IRON
    SPR_EMPTY,           // MAP_BAY: under the picture
    SPR_EMPTY,           // MAP_BAY_DOCK
    SPR_DEPOSIT_COAL,    // MAP_COAL
    SPR_DEPOSIT_COPPER,  // MAP_COPPER
    SPR_DEPOSIT_DIAMOND, // MAP_DIAMOND
    SPR_DEPOSIT_SILVER,  // MAP_SILVER
};
PACK_TILES(TILE_PACK, TILE_ART);

// The loading bay cut into tiles, left to right, top to bottom.
#define BAY_ROW_BYTES (SPR_LOADING_BAY_W / 2)
#define BAY_TILE(x, y) (SPR_LOADING_BAY + (y) * GRID_SIZE * BAY_ROW_BYTES + (x) * TILE_ROW_BYTES)
#define BAY_TILES(y) BAY_TILE(0, y), BAY_TILE(1, y), BAY_TILE(2, y), BAY_TILE(3, y), BAY_TILE(4, y), BAY_TILE(5, y)
static constexpr const uint8_t *BAY_ART[] = {BAY_TILES(0), BAY_TILES(1)};
static_assert(SPR_LOADING_BAY_W == LOADING_BAY_W * GRID_SIZE && SPR_LOADING_BAY_H == LOADING_BAY_H * GRID_SIZE &&
                  ART_COUNT(BAY_ART) == LOADING_BAY_W * LOADING_BAY_H,
              "every tile of the loading bay is in its pack");
PACK_TILES_STRIDE(BAY_PACK, BAY_ART, BAY_ROW_BYTES);

static uint8_t tiles[MAP_MAX_CELLS]; // MAP_*, by mapCell
uint8_t mapWidth = 0, mapHeight = 0;
uint8_t mapBayX = 0;

int16_t mapScrollX = 0, mapScrollY = 0;
uint8_t mapViewHeight = MAP_VIEW_H;
static int8_t cornerX = 0, cornerY = 0; // the cell in the top left corner once scrolling ends

// Whole cells on screen in the game: the view scrolls so the cursor stays in these.
#define VIEW_COLS (SCREEN_W / GRID_SIZE)
#define VIEW_ROWS (MAP_VIEW_H / GRID_SIZE)

// Each frame the view covers 1/SCROLL_EASE of the way left: fast at first, then easing in.
#define SCROLL_EASE 4

static uint8_t tileFromChar(char c) {
    switch (c) {
    case 's':
        return MAP_STONE;
    case 'c':
        return MAP_COAL;
    case 'i':
        return MAP_IRON;
    case 'p':
        return MAP_COPPER;
    case 'd':
        return MAP_DIAMOND;
    case 'v':
        return MAP_SILVER;
    case 'B':
        return MAP_BAY;
    case 'R':
        return MAP_BAY_DOCK;
    default:
        return MAP_EMPTY;
    }
}

void beginMap() {
    mapHeight = 0;
}

void addMapRow(const char *cells, uint8_t width) {
    if (mapHeight == 0) {
        mapWidth = width;
        mapBayX = 0;
        while (mapBayX + LOADING_BAY_W < width && cells[mapBayX] != 'B') {
            mapBayX++;
        }
    }
    for (uint8_t x = 0; x < width; x++) {
        tiles[mapCell(x, mapHeight)] = tileFromChar(cells[x]);
    }
    mapHeight++;
}

void loadMap(const char *cells, uint8_t width, uint8_t height) {
    beginMap();
    for (uint8_t y = 0; y < height; y++) {
        addMapRow(cells + y * width, width);
    }
}

// Rounded down, also left of and above the map.
static int cellAt(int pixel) {
    return pixel >= 0 ? pixel / GRID_SIZE : -((GRID_SIZE - 1 - pixel) / GRID_SIZE);
}

MapView mapView() {
    return {(int8_t)cellAt(mapScrollX), (int8_t)cellAt(mapScrollY),
            (int8_t)cellAt(mapScrollX + SCREEN_W - 1), (int8_t)cellAt(mapScrollY + mapViewHeight - 1)};
}

// Never more than one cell past the map.
static int8_t limitCorner(int first, int visible, int size) {
    const int last = size + 1 - visible;
    first = first > last ? last : first;
    return first < -1 ? -1 : first;
}

// One axis of scrollToCell: the first cell on screen, so that cell `at` is among the `visible` ones.
static int8_t scrollAxis(int first, int at, int visible, int size) {
    if (at < first + SCROLL_MARGIN) {
        first = at - SCROLL_MARGIN;
    } else if (at >= first + visible - SCROLL_MARGIN) {
        first = at - visible + SCROLL_MARGIN + 1;
    }
    return limitCorner(first, visible, size);
}

void scrollToCell(int x, int y) {
    cornerX = scrollAxis(cornerX, x, VIEW_COLS, mapWidth);
    cornerY = scrollAxis(cornerY, y, VIEW_ROWS, mapHeight);
}

void scrollBy(int dx, int dy) {
    cornerX = limitCorner(cornerX + dx, VIEW_COLS, mapWidth);
    cornerY = limitCorner(cornerY + dy, VIEW_ROWS, mapHeight);
}

void scrollNow() {
    mapScrollX = cornerX * GRID_SIZE;
    mapScrollY = cornerY * GRID_SIZE;
}

void scrollToCorner(int x, int y) {
    cornerX = x;
    cornerY = y;
    scrollNow();
}

// The next step of a scroll with `diff` pixels to go, in whole `unit`s.
static int scrollStep(int diff, int unit) {
    const int step = diff / SCROLL_EASE / unit * unit;
    return step || !diff ? step : diff > 0 ? unit
                                           : -unit;
}

void updateMap() {
    mapScrollX += scrollStep(cornerX * GRID_SIZE - mapScrollX, 2); // even: gfx_blit is much slower at an odd x
    mapScrollY += scrollStep(cornerY * GRID_SIZE - mapScrollY, 1);
}

void clipToMap() {
    gfx_setClip(0, 0, SCREEN_W, mapViewHeight);
}

void clipToMap(int x, int y, int w, int h) {
    gfx_setClip(x, y, w, y + h > mapViewHeight ? mapViewHeight - y : h);
}

void drawWasteland(int x, int y, int w, int h) {
    gfx_dither(x, y, w, h, C_SLATE, 0);
}

void drawFenceAcross(int x, int y, int w) {
    for (int i = 0; i < w; i += 4) {
        gfx_hline(x + i, y, 2, C_GOLD);
    }
}

// Just outside the map, so it covers nothing of it.
static void drawFence() {
    const int x0 = mapScreenX(0) - 1, x1 = mapScreenX(mapWidth), y0 = mapScreenY(0) - 1, y1 = mapScreenY(mapHeight);
    drawFenceAcross(x0, y0, x1 - x0 + 1);
    drawFenceAcross(x0, y1, x1 - x0 + 1);
    for (int y = y0; y <= y1; y += 4) {
        gfx_vline(x0, y, 2, C_GOLD);
        gfx_vline(x1, y, 2, C_GOLD);
    }
}

void drawMap() {
    clipToMap();
    const MapView v = mapView();
    for (int j = v.y0; j <= v.y1; j++) {
        for (int i = v.x0; i <= v.x1; i++) {
            const int x = mapScreenX(i), y = mapScreenY(j);
            const uint8_t tile = getTileAt(i, j);
            if (tile == MAP_BAY || tile == MAP_BAY_DOCK) {
                drawTile(BAY_PACK, j * LOADING_BAY_W + i - mapBayX, x, y, FLIP_NONE, -1);
                continue;
            }
            drawTile(TILE_PACK, tile, x, y, FLIP_NONE, -1);
            if (!mapHas(i, j)) {
                drawWasteland(x, y, GRID_SIZE, GRID_SIZE);
            }
        }
    }
    drawFence();
    gfx_resetClip();
}

uint8_t getTileAt(int x, int y) {
    return mapHas(x, y) ? tiles[mapCell(x, y)] : MAP_EMPTY;
}

const char *mapTileName(uint8_t tileType) {
    switch (tileType) {
    case MAP_EMPTY:
        return "Earth";
    case MAP_STONE:
        return "Stone";
    case MAP_IRON:
        return "Iron ore";
    case MAP_COAL:
        return "Coal";
    case MAP_COPPER:
        return "Copper ore";
    case MAP_DIAMOND:
        return "Diamonds";
    case MAP_SILVER:
        return "Silver ore";
    case MAP_BAY:
    case MAP_BAY_DOCK:
        return "Loading Bay";
    default:
        return "Unknown";
    }
}

uint8_t mapTileOre(uint8_t tileType) {
    switch (tileType) {
    case MAP_COAL:
        return ITEM_COAL;
    case MAP_IRON:
        return ITEM_IRON_ORE;
    case MAP_COPPER:
        return ITEM_COPPER_ORE;
    case MAP_DIAMOND:
        return ITEM_DIAMOND;
    case MAP_SILVER:
        return ITEM_SILVER_ORE;
    default:
        return ITEM_NONE;
    }
}
