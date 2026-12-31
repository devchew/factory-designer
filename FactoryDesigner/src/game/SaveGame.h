#pragma once
#include <stdint.h>

// What outlives the power: the settings, one factory and the best ratings, in one record of flash (CHGame's save::).
// Nothing of it is kept in RAM: a record is made of the game as it is now and of the last record, and written only if the
// two differ. So nobody has to tell what has changed.
//
// Levels are known by their fingerprint (Level::fingerprint): after any change of its file a level is a new one.

void loadSettings(); // once, after initSounds and before anything is saved

// Once a drawn frame, between gfx_wait() and the next flush, before anything reads the card (flash is written through
// CHGfx's scratch buffer): saves if it was asked to, and once a minute.
void updateSave();
void saveSoon(); // at the next updateSave, before another level can take the place of this one

// Puts the saved factory of `level` on its map, which is empty, and the cursor where it was. Nothing if there is none.
void loadFactory();
// There is a saved factory, and it is in another level: the next one saved takes its place.
bool savedFactoryElsewhere();

// What the list tells of a level.
struct LevelMarks {
    uint8_t stars : 2; // the best of each, maybe from different runs
    uint8_t coins : 2;
    uint8_t done : 1;    // its order has been completed: it has a rating
    uint8_t factory : 1; // the saved factory is in it
};
LevelMarks savedMarks(uint16_t fingerprint);
