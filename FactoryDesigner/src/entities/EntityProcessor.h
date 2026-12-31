#pragma once
#include "Entity.h"

// Machines that turn items into another one: one or two kinds in, the result out at the front. They share the code
// and differ by recipes (RECIPES), time and sprites (EntityProcessor.cpp).

// What goes in and what comes out. A machine that needs two items lists both, in any order, and takes them from
// its back and its sides; the others have ITEM_NONE as the second one.
struct Recipe {
    uint8_t machine; // ENTITY_*
    uint8_t in[2];
    uint8_t out;
};
const Recipe *recipeFor(uint8_t item); // the only one that makes it; nullptr for what is mined
#define RECIPE_DEPTH 5                 // the most steps down to an ore, both ends counted: robot, motor, wire, copper bar, copper ore

// Sides of a machine that takes one item, at its back; and of one that takes two, at its back and both sides.
#define PROCESSOR_IO_ONE (IO_OUT(0) | IO_IN(2))
#define PROCESSOR_IO_TWO (IO_OUT(0) | IO_IN(1) | IO_IN(2) | IO_IN(3))

// Smelter: ore (or crushed ore) -> bars.
extern const EntityBehavior entitySmelterBehavior;
// Crusher: ore that must be crushed before smelting, e.g. silver.
extern const EntityBehavior entityCrusherBehavior;
// Roller: copper bars -> wire.
extern const EntityBehavior entityRollerBehavior;
// Assembler: motors, circuits, and robots from both.
extern const EntityBehavior entityAssemblerBehavior;
// Jeweller: rings.
extern const EntityBehavior entityJewellerBehavior;
