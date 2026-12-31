// The game's own reader of level files (Level.cpp) on a PC.
//   level_test FILE...   for each: "LINE|what is wrong", "|" if nothing, and then what it has read
//   level_test recipes   every item: how it is made
#include <initializer_list>
#include <stdio.h>
#include <string.h>
#include "../../FactoryDesigner/src/entities/EntityProcessor.h"
#include "../../FactoryDesigner/src/level/Level.h"
#include "../../FactoryDesigner/src/map/Map.h"

static char text[4096];

static void describe(char *out, size_t size, uint16_t piece, uint16_t length) {
    memset(&level, 0xA5, sizeof(level)); // nothing may be left of the level before
    LevelReader reader;
    for (uint16_t at = 0; at < length; at += piece) {
        reader.feed(text + at, length - at < piece ? length - at : piece);
    }
    if (reader.finish() != LevelError::None) {
        snprintf(out, size, "%d|%s", reader.errorLine(), levelErrorText(reader.error()));
        return;
    }
    int n = snprintf(out, size, "|%s|%s|", level.name, level.text);
    const char *rest = level.text;
    while (uint8_t chars = wrapLine(rest, LEVEL_TEXT_COLS)) {
        n += snprintf(out + n, size - n, "%.*s/", chars, rest - chars);
    }
    for (uint8_t i = 0; i < level.needCount; i++) {
        n += snprintf(out + n, size - n, "|%d %d", level.need[i].item, level.need[i].amount);
    }
    n += snprintf(out + n, size - n, "|use");
    for (uint8_t i = 0; i < level.useCount; i++) {
        n += snprintf(out + n, size - n, " %d", level.use[i]);
    }
    n += snprintf(out + n, size - n, "|%d %d %d|%d %d %d|price", level.time[0], level.time[1], level.time[2], level.cost[0],
                  level.cost[1], level.cost[2]);
    for (uint16_t price : level.price) {
        n += snprintf(out + n, size - n, " %d", price);
    }
    n += snprintf(out + n, size - n, "|%dx%d bay %d ", mapWidth, mapHeight, mapBayX);
    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {
            n += snprintf(out + n, size - n, "%d", getTileAt(x, y));
        }
    }
}

static void printRecipes() {
    for (uint8_t item = 1; item < ITEM_TYPE_COUNT; item++) {
        printf("%d %s: ", item, itemName(item));
        if (const Recipe *r = recipeFor(item)) {
            printf("%d %d %d\n", r->machine, r->in[0], r->in[1]);
            continue;
        }
        for (uint8_t tile = 0; tile < MAP_TILE_COUNT; tile++) {
            if (mapTileOre(tile) == item) {
                printf("ore %d\n", tile);
            }
        }
    }
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "recipes")) {
        printRecipes();
        return 0;
    }
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "rb");
        if (!f) {
            return 2;
        }
        const uint16_t length = fread(text, 1, sizeof(text), f);
        fclose(f);
        static char whole[4096], pieces[4096];
        describe(whole, sizeof(whole), 512, length); // as from the card
        for (uint16_t piece : {1, 7}) {
            describe(pieces, sizeof(pieces), piece, length);
            if (strcmp(whole, pieces)) {
                printf("in pieces of %d it differs: ", piece);
                break;
            }
        }
        puts(whole);
    }
}
