#include "Items.h"
#include "../sprites/items.h"

const uint8_t *const SPR_ITEMS[ITEM_TYPE_COUNT] = {
    nullptr,            // ITEM_NONE
    SPR_COAL,           // ITEM_COAL
    SPR_IRON_ORE,       // ITEM_IRON_ORE
    SPR_COPPER_ROCK,    // ITEM_COPPER_ORE
    SPR_IRON_BAR,       // ITEM_IRON_BAR
    SPR_COPPER_BAR,     // ITEM_COPPER_BAR
    SPR_DIAMOND,        // ITEM_DIAMOND
    SPR_SILVER_ORE,     // ITEM_SILVER_ORE
    SPR_CRUSHED_SILVER, // ITEM_CRUSHED_SILVER
    SPR_SILVER_BAR,     // ITEM_SILVER_BAR
    SPR_WIRE,           // ITEM_WIRE
    SPR_MOTOR,          // ITEM_MOTOR
    SPR_CIRCUIT,        // ITEM_CIRCUIT
    SPR_RING,           // ITEM_RING
    SPR_ROBOT,          // ITEM_ROBOT
};

static const char *const NAMES[ITEM_TYPE_COUNT] = {
    "Nothing",        // ITEM_NONE
    "Coal",           // ITEM_COAL
    "Iron ore",       // ITEM_IRON_ORE
    "Copper ore",     // ITEM_COPPER_ORE
    "Iron bar",       // ITEM_IRON_BAR
    "Copper bar",     // ITEM_COPPER_BAR
    "Diamond",        // ITEM_DIAMOND
    "Silver ore",     // ITEM_SILVER_ORE
    "Crushed silver", // ITEM_CRUSHED_SILVER
    "Silver bar",     // ITEM_SILVER_BAR
    "Wire",           // ITEM_WIRE
    "Motor",          // ITEM_MOTOR
    "Circuit",        // ITEM_CIRCUIT
    "Ring",           // ITEM_RING
    "Robot",          // ITEM_ROBOT
};

const char *itemName(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? NAMES[itemType] : "Unknown";
}
