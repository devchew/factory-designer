#pragma once
#include "Entity.h"

extern const EntityBehavior entityConveyorBehavior;

// Progress a frame of the items on belts, ramps and splitters: 256 = a cell, so 64 frames (~1 s) a cell.
#define BELT_SPEED 4
// Game frames per frame of the belt animation. The pattern moves 4 px a frame (half its period, so 2 frames make the
// loop), and an item takes as long for these. The idle animation of every entity runs at this pace too.
#define BELT_ANIM_TICKS (4 * 256 / GRID_SIZE / BELT_SPEED)
