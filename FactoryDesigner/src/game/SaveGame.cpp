#include "SaveGame.h"
#include <string.h>
#include "Game.h"
#include "Sounds.h"
#include "../../config.h"
#include "../entities/Entity.h"
#include "../level/Level.h"
#include "../map/Map.h"
#include "../ui/Dialog.h"
#include "../ui/Ui.h"

// Our record among those of every game ever on the console. A new version starts everyone anew: give one only when
// SaveData changes. New machines do not need it, added at the end of ENTITY_*.
static const uint32_t SAVE_MAGIC = save::magic("FACT");
#define SAVE_VERSION 6 // up to 5: the mine this game grew out of

#define AUTOSAVE_FRAMES (30 * 60) // 1 min: updateSave runs with the drawing, 30 times a second

#define CELL_BITS 6 // ENTITY_* << 2 | direction, 0 = nothing there
#define FACTORY_BYTES ((MAP_MAX_CELLS * CELL_BITS + 7) / 8)
static_assert(ENTITY_TYPE_COUNT <= 1 << (CELL_BITS - 2), "a machine's type does not fit its bits in a save");
#define MAX_RATINGS 18

enum : uint8_t { // SaveData::settings
    SET_SOUND = 1,
    SET_MUSIC = 2,
    SET_ALT = 4,
    SET_SWAP = 8,
    SET_CONTROLS_SHOWN = 16,
};

struct SaveData {
    uint8_t cursorX, cursorY; // first: moving it alone is not worth a save (saveNow)
    uint8_t settings;         // SET_*
    uint8_t reserved;
    uint16_t factoryLevel;          // whose factory it is, 0 = there is none
    uint8_t factory[FACTORY_BYTES]; // by mapCell, without the ramps
    uint8_t rating[MAX_RATINGS];    // stars | coins << 2
    uint16_t ratedLevel[MAX_RATINGS]; // the last one completed first; 0 = free, and so are all after it
};
static_assert(sizeof(SaveData) <= save::MAX_DATA, "save data must fit one flash page");
#define CURSOR_BYTES offsetof(SaveData, settings)

static const SaveData *lastSave() { // in flash; nullptr if there is none
    return (const SaveData *)save::read(SAVE_MAGIC, SAVE_VERSION, sizeof(SaveData));
}

// A cell's bits can run on into the next byte.
static void putCell(uint8_t *factory, int cell, uint8_t value) {
    const int bit = cell * CELL_BITS;
    const uint16_t v = value << (bit % 8);
    factory[bit / 8] |= v;
    if (v > 0xFF) {
        factory[bit / 8 + 1] |= v >> 8;
    }
}

static uint8_t getCell(const uint8_t *factory, int cell) {
    const int bit = cell * CELL_BITS;
    uint16_t v = factory[bit / 8];
    if (bit % 8 + CELL_BITS > 8) {
        v |= factory[bit / 8 + 1] << 8;
    }
    return v >> (bit % 8) & ((1 << CELL_BITS) - 1);
}

static uint8_t best(uint8_t a, uint8_t b) {
    return a > b ? a : b;
}

// Puts the level first with a rating at least this good. With no place left, the one completed the longest ago drops out.
static void rate(SaveData &d, uint16_t fingerprint, uint8_t stars, uint8_t coins) {
    uint8_t at = 0;
    while (at < MAX_RATINGS - 1 && d.ratedLevel[at] && d.ratedLevel[at] != fingerprint) {
        at++;
    }
    if (d.ratedLevel[at] == fingerprint) {
        stars = best(stars, d.rating[at] & 3);
        coins = best(coins, d.rating[at] >> 2);
    }
    memmove(d.rating + 1, d.rating, at);
    memmove(d.ratedLevel + 1, d.ratedLevel, at * sizeof(d.ratedLevel[0]));
    d.rating[0] = stars | coins << 2;
    d.ratedLevel[0] = fingerprint;
}

static void saveNow() {
    const SaveData *last = lastSave();
    SaveData &d = *(SaveData *)save::buffer(); // all 0
    if (last) {
        d = *last;
    }
    d.settings = (soundOn() ? SET_SOUND : 0) | (musicOn() ? SET_MUSIC : 0) | (altMode ? SET_ALT : 0) | (swapAB ? SET_SWAP : 0) |
                 (controlsShown ? SET_CONTROLS_SHOWN : 0);
    // An empty map takes the place of this level's own factory only, not of another one's.
    if (level.fingerprint && (gameHasMachines() || d.factoryLevel == level.fingerprint)) {
        d.factoryLevel = level.fingerprint;
        memset(d.factory, 0, sizeof(d.factory));
        for (const Entity &e : entities) {
            if (e.type != ENTITY_NONE && e.type != ENTITY_RAMP) {
                putCell(d.factory, &e - entities, e.type << 2 | e.direction);
            }
        }
        getCursor(d.cursorX, d.cursorY);
    }
    if (level.fingerprint && gamePhase() == Phase::Done) {
        rate(d, level.fingerprint, gameRating(gameSeconds(), level.time), gameRating(gameCost(), level.cost));
    }
    if (last && !memcmp((const uint8_t *)&d + CURSOR_BYTES, (const uint8_t *)last + CURSOR_BYTES, sizeof(d) - CURSOR_BYTES)) {
        return; // every write wears the flash a little
    }
    if (save::available() && !save::write(SAVE_MAGIC, SAVE_VERSION, sizeof(d))) {
        dialogToast("Saving failed");
    }
}

static bool wanted = false;

void saveSoon() {
    wanted = true;
}

void updateSave() {
    static uint16_t frames = 0;
    if (++frames >= AUTOSAVE_FRAMES || wanted) {
        frames = 0;
        wanted = false;
        saveNow();
    }
}

void loadSettings() {
    const SaveData *d = lastSave();
    if (!d) {
        return;
    }
    setSoundOn(d->settings & SET_SOUND);
    setMusicOn(d->settings & SET_MUSIC);
    altMode = d->settings & SET_ALT;
    swapAB = d->settings & SET_SWAP;
    controlsShown = d->settings & SET_CONTROLS_SHOWN;
}

void loadFactory() {
    const SaveData *d = lastSave();
    if (!d || d->factoryLevel != level.fingerprint) {
        return;
    }
    for (int cell = 0; cell < mapWidth * mapHeight; cell++) {
        const uint8_t machine = getCell(d->factory, cell);
        placeEntity(cell % mapWidth, cell / mapWidth, machine >> 2, machine & 3); // nothing for ENTITY_NONE
    }
    setCursor(d->cursorX, d->cursorY);
}

bool savedFactoryElsewhere() {
    const SaveData *d = lastSave();
    if (!d || d->factoryLevel == level.fingerprint) {
        return false;
    }
    for (uint8_t cells : d->factory) {
        if (cells) {
            return true;
        }
    }
    return false; // none, or all taken down
}

LevelMarks savedMarks(uint16_t fingerprint) {
    LevelMarks marks = {};
    const SaveData *d = fingerprint ? lastSave() : nullptr;
    if (!d) {
        return marks;
    }
    for (uint8_t i = 0; i < MAX_RATINGS; i++) {
        if (d->ratedLevel[i] == fingerprint) {
            marks.stars = d->rating[i] & 3;
            marks.coins = d->rating[i] >> 2;
            marks.done = true;
        }
    }
    if (d->factoryLevel == fingerprint) {
        for (uint8_t cells : d->factory) {
            marks.factory |= cells != 0;
        }
    }
    return marks;
}
