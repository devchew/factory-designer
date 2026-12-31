#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// The game around the machines. For now a sandbox: one map, every machine free, nothing is kept after a restart.

// Alt mode (the menu): machines show their progress and a stuck output.
extern bool altMode;

void startGame(); // from the title screen: the built-in map, empty

// Builds at (x, y), in place of what stands there. Says why not in a toast.
bool gameBuild(int x, int y, uint8_t entityType);
// Takes down the machine at (x, y). The loading bay's ramps stay.
void gameDemolish(int x, int y);
void gameClear(); // takes down every machine
