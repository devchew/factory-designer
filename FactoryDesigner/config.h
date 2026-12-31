#pragma once

#include <CHGame.h>
#include "src/sprites/sprites.h"

// The buttons by what they do. By default B builds, buys and picks; A rotates, closes and goes on.
// The menu's Swap A/B turns them round (swapAB). Their pictures follow (drawButton, ui/Pictures.h).
extern bool swapAB;
#define BTN_DO (swapAB ? A_BUTTON : B_BUTTON)   // build, buy, pick in the menu
#define BTN_TURN (swapAB ? B_BUTTON : A_BUTTON) // rotate, close the menu, next message

// Palette indices of sprites/factory-designer.hex (the CHGame colour names, WHITE, GOLD ..., are for another palette).
#define C_BLACK 0
#define C_WHITE 1
#define C_SLATE 2
#define C_STONE 3
#define C_GREY 4
#define C_METAL 5
#define C_DARK_EARTH 6
#define C_EARTH 7
#define C_RUST 8
#define C_GOLD 9
#define C_RED 10
#define C_GREEN 11
#define C_DIAMOND 12
#define C_BLUE 13
#define C_DARK_BLUE 14

#define GRID_SIZE 16      // one cell of the map in pixels
#define MAP_MAX_CELLS 240 // of the largest map: its width times its height, the loading bay's rows included
#define SCREEN_W 128
#define SCREEN_H 128
#define MAP_VIEW_H 98 // the part of the screen the map is on, from the top: the hotbar starts below it
