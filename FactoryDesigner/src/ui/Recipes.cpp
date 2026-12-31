#include "Recipes.h"
#include <string.h>
#include "Pictures.h"
#include "../../config.h"
#include "../entities/EntityProcessor.h"
#include "../game/Sounds.h"
#include "../level/Level.h"
#include "../map/Map.h"

static bool open = false;
static uint8_t picked = 1;          // on the grid: ITEM_*
static uint8_t path[RECIPE_DEPTH]; // the pages gone through, each of an ingredient of the one before
static uint8_t depth = 0;           // how many; 0 = the grid
static uint8_t line = 0;            // the ingredient picked on the page

#define COLS 5
#define CELL_W 23
#define CELL_H 18
#define TOP 3 // of the window

void openRecipes() {
    open = true;
    depth = 0;
    picked = level.need[0].item;
    sfx(Sfx::Open);
}

bool recipesOpen() {
    return open;
}

bool recipesOnPage() {
    return depth > 0;
}

// What the item on the page is made by; nullptr for an ore.
static const Recipe *pageRecipe() {
    return recipeFor(path[depth - 1]);
}

bool recipesCanShowMore() {
    return depth == 0 || pageRecipe();
}

// The grid: left and right run through all the items, up and down stay in the column.
static void moveOnGrid() {
    int to = picked;
    if (chgame.justPressed(LEFT_BUTTON)) {
        to--;
    } else if (chgame.justPressed(RIGHT_BUTTON)) {
        to++;
    } else if (chgame.justPressed(UP_BUTTON)) {
        to -= COLS;
    } else if (chgame.justPressed(DOWN_BUTTON)) {
        to += COLS;
    }
    if (to != picked && to > ITEM_NONE && to < ITEM_TYPE_COUNT) {
        picked = to;
        sfx(Sfx::Cursor);
    }
}

void updateRecipes() {
    if (chgame.justPressed(START_BUTTON) || (depth == 0 && chgame.justPressed(BTN_TURN))) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(BTN_TURN)) { // a page back, to the ingredient it was left by
        const uint8_t from = path[--depth];
        line = depth && pageRecipe()->in[1] == from;
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(BTN_DO)) {
        if (!recipesCanShowMore()) {
            return;
        }
        const uint8_t next = depth ? pageRecipe()->in[line] : picked;
        path[depth++] = next; // it has room for the longest way down: EntityProcessor.cpp checks
        line = 0;
        sfx(Sfx::Pick);
        return;
    }
    if (depth == 0) {
        moveOnGrid();
    } else if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON) && pageRecipe() && pageRecipe()->in[1] != ITEM_NONE) {
        line = !line;
        sfx(Sfx::Cursor);
    }
}

static void drawItem(uint8_t item, int x, int y) {
    gfx_blit(SPR_ITEMS[item], x, y, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
}

static void drawGrid() {
    for (uint8_t item = 1; item < ITEM_TYPE_COUNT; item++) {
        const int x = WINDOW_X + 5 + (item - 1) % COLS * CELL_W, y = TOP + 15 + (item - 1) / COLS * CELL_H;
        if (item == picked) {
            gfx_fillRoundRect(x, y, CELL_W - 1, CELL_H - 1, 2, C_SLATE);
            gfx_roundRect(x, y, CELL_W - 1, CELL_H - 1, 2, C_GOLD);
        }
        drawItem(item, x + (CELL_W - 1 - ITEM_W) / 2, y + (CELL_H - 1 - ITEM_H) / 2);
    }
    bigText(WINDOW_X + 5, TOP + 76, itemName(picked), C_WHITE);
}

static void drawPage(uint8_t item) {
    const Recipe *recipe = pageRecipe();
    const uint8_t machine = recipe ? recipe->machine : ENTITY_DRILL;
    const bool allowed = memchr(level.use, machine, level.useCount);
    drawItem(item, WINDOW_X + WINDOW_W - ITEM_W - 4, TOP + 14);
    drawIcon(machine, WINDOW_X + 6, TOP + 17);
    bigText(WINDOW_X + 18, TOP + 17, entityName(machine), allowed ? C_WHITE : C_GREY);
    if (!allowed) {
        gfx_text(WINDOW_X + 18, TOP + 32, "not in this level", C_GREY);
    }
    if (!recipe) {
        for (uint8_t tile = 0; tile < MAP_TILE_COUNT; tile++) {
            if (mapTileOre(tile) == item) {
                bigText(WINDOW_X + 6, TOP + 42, "on", C_WHITE);
                bigText(WINDOW_X + 21, TOP + 42, mapTileName(tile), C_WHITE);
            }
        }
        return;
    }
    gfx_text(WINDOW_X + 6, TOP + 45, "Takes", C_GOLD);
    for (uint8_t i = 0; i < 2 && recipe->in[i] != ITEM_NONE; i++) {
        const int y = TOP + 49 + i * 17;
        if (i == line) {
            gfx_fillRoundRect(WINDOW_X + 4, y, WINDOW_W - 8, 15, 2, C_SLATE);
            gfx_roundRect(WINDOW_X + 4, y, WINDOW_W - 8, 15, 2, C_GOLD);
        }
        drawItem(recipe->in[i], WINDOW_X + 8, y + 4);
        bigText(WINDOW_X + 20, y + 4, itemName(recipe->in[i]), C_WHITE);
    }
}

void drawRecipes() {
    if (!open) {
        return;
    }
    drawWindow(TOP, 90, depth ? itemName(path[depth - 1]) : "Recipes");
    if (depth) {
        drawPage(path[depth - 1]);
    } else {
        drawGrid();
    }
}
