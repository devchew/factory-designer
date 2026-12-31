#pragma once
#include "Entity.h"

// Machines that turn items into another one: one or two kinds in, the result out at the front. They share the code
// and differ by recipes (RECIPES), time and sprites (EntityProcessor.cpp).

// Sides of a machine that takes one item, at its back; and of one that takes two, at its back and both sides.
#define PROCESSOR_IO_ONE (IO_OUT(0) | IO_IN(2))
#define PROCESSOR_IO_TWO (IO_OUT(0) | IO_IN(1) | IO_IN(2) | IO_IN(3))

// Smelter: ore (or crushed ore) -> bars.
extern const EntityBehavior entitySmelterBehavior;
// Crusher: ore that must be crushed before smelting, e.g. silver.
extern const EntityBehavior entityCrusherBehavior;
