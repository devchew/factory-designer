#pragma once
#include <stdint.h>
#include "../../config.h"

void initUi(); // after loadMap: the cursor goes below the loading bay
void getCursor(uint8_t &x, uint8_t &y);
void setCursor(uint8_t x, uint8_t y); // jumps there, if the map has such a cell
void updateUi(); // reads buttons: cursor, building, running; or the open dialog / menu / result
bool uiPaused(); // a dialog or the menu is open: the game waits
void drawUi();   // drawn last, over the map and entities: cursor, bottom bars, menu, dialog
