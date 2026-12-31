#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// The game around the machines: a level is built with the time stopped, then run until its order is complete.

enum class Phase : uint8_t {
    Build, // the time stands still, every machine is empty
    Run,   // it can only be watched
    Done,  // the order is complete: the result shows, the factory stands as it was
};
Phase gamePhase();

// Alt mode (the menu): machines show their progress and a stuck output.
extern bool altMode;
// The message about the buttons has been closed once: it does not show again.
extern bool controlsShown;

void startLevel(); // the one just read (LevelReader): its map, with its saved factory if there is one, and its briefing
void gameShowControls(); // the message about the buttons, the first time only

// ---- Building ----
// Builds at (x, y), in place of what stands there. Says why not in a toast. The first machine asks before it takes the
// place of another level's saved factory: false then, and it is built on a yes.
bool gameBuild(int x, int y, uint8_t entityType);
// Takes down the machine at (x, y). The loading bay's ramps stay.
void gameDemolish(int x, int y);
bool gameHasMachines(); // the ramps do not count
void gameClear(); // takes down every machine; stops the factory first

// ---- Running ----
void gameRun();       // Build -> Run
void gameStop();      // Run or Done -> Build: the machines emptied, the clock and the deliveries at 0
void gameNextSpeed(); // x1, x2, x4, x1 ...
uint8_t gameSpeed();
void gameUpdate();              // once a frame: runs the factory, as many updates as the speed
void gameDeliver(uint8_t item); // a ramp has taken one

uint16_t gameDelivered(uint8_t order); // of level.need[order]: at most its amount, the rest vanishes
uint16_t gameSeconds();                // on the clock, rounded up: what the player sees is what is rated
uint32_t gameCost();                   // of what stands now
// 0-3 for a time or a cost: `limits` are the level's, for 3, 2 and 1.
uint8_t gameRating(uint32_t value, const uint16_t *limits);
