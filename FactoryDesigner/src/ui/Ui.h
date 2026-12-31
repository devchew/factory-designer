#pragma once
#include <stdint.h>
#include "../../config.h"

void initUi(); // after loadMap: the cursor goes below the loading bay
void updateUi(); // reads buttons: cursor, placing / removing entities, entity choice; or the open dialog / menu
bool uiPaused(); // a dialog or the menu is open: the game waits
void drawUi();   // drawn last, over the map and entities: cursor, bottom bars, menu, dialog
