#pragma once

// The recipe book: every item, the machine that makes it and what it takes, down to the raw ore. A window over the game
// (or over the briefing it was opened from), which waits. Made from the tables the machines run on.
void openRecipes(); // on the first item ordered
bool recipesOpen();
void updateRecipes(); // reads buttons while recipesOpen()
void drawRecipes();
bool recipesOnPage();      // an item's page, not the grid of all items
bool recipesCanShowMore(); // BTN_DO opens a page: not on that of a raw ore
