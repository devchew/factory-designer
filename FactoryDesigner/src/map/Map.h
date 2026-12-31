#pragma once
#include <stdint.h>
#include "../../config.h"
#include "../game/Items.h"

#define MAP_EMPTY 0
#define MAP_STONE 1      // rock: nothing can be built on it
#define MAP_IRON 2       // iron ore
#define MAP_BAY 3        // loading bay: nothing can be built on it
#define MAP_BAY_DOCK 4   // loading bay dock: initEntities puts a ramp (ENTITY_RAMP) on each
#define MAP_COAL 5
#define MAP_COPPER 6
#define MAP_DIAMOND 7
#define MAP_SILVER 8     // silver ore: crusher, then smelter
#define MAP_TILE_COUNT 9 // keep = last MAP_* + 1

// The loading bay: one picture (SPR_LOADING_BAY) in the top rows of the map, in any column. The right half of its
// bottom row are the docks.
#define LOADING_BAY_W 6
#define LOADING_BAY_H 2
#define LOADING_BAY_DOCK_FIRST 3 // relative to the bay

// The map being played, set by loadMap. Cell (x, y) is number mapCell(x, y), row by row.
extern uint8_t mapWidth, mapHeight;
extern uint8_t mapBayX; // the loading bay's left column
inline bool mapHas(int x, int y) {
    return x >= 0 && x < mapWidth && y >= 0 && y < mapHeight;
}
inline int mapCell(int x, int y) {
    return y * mapWidth + x;
}

// `cells`: width * height characters, row by row, as in the level files:
//   . earth   s rock   c coal   i iron ore   p copper ore   v silver ore   d diamonds   B bay   R its docks
void loadMap(const char *cells, uint8_t width, uint8_t height);
// The same row by row, as they come from a file: beginMap, then each row. The caller sees to it that they are as long as
// the first and fit in MAP_MAX_CELLS.
void beginMap();
void addMapRow(const char *cells, uint8_t width);

// ---- The view: the part of the map on screen. Around the map is a fence, and wasteland past it. ----

extern int16_t mapScrollX, mapScrollY; // the map's pixel in the top left corner of the screen; negative left of / above the map
extern uint8_t mapViewHeight;          // rows of pixels the map is drawn on, from the top of the screen

// Column x, row y of the map -> screen, in pixels. May be off the screen.
inline int mapScreenX(int x) {
    return x * GRID_SIZE - mapScrollX;
}
inline int mapScreenY(int y) {
    return y * GRID_SIZE - mapScrollY;
}
// The cells on screen, those cut by its edges too. They go past the map where the fence is in view.
struct MapView {
    int8_t x0, y0, x1, y1; // first and last
};
MapView mapView();

// Cells kept visible between the cursor and the edge of the screen when scrolling.
#define SCROLL_MARGIN 1
// Scrolls as little as possible so (x, y) is on screen, with SCROLL_MARGIN cells around it: past the fence at the edges.
void scrollToCell(int x, int y);
void scrollBy(int dx, int dy);    // by so many cells, up to the fence
void scrollNow();                 // jumps to where the view is going
void scrollToCorner(int x, int y); // jumps there with (x, y) in the top left corner
void updateMap();                 // once a frame: moves the view a step on

// Clips the drawing to the map's part of the screen, or to a rectangle (of the screen) in it.
void clipToMap();
void clipToMap(int x, int y, int w, int h);

void drawMap();
// Darkens a rectangle of the screen, as the land outside the fence; and a piece of the fence.
void drawWasteland(int x, int y, int w, int h);
void drawFenceAcross(int x, int y, int w);

// Tile at (x, y); MAP_EMPTY outside the map.
uint8_t getTileAt(int x, int y);
const char *mapTileName(uint8_t tileType);
// Item a drill mines from a tile of this type; ITEM_NONE if there is nothing to mine.
constexpr uint8_t mapTileOre(uint8_t tileType) {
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
