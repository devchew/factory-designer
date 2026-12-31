#include <CHGame.h>
#include <fonts/CHGfx_Tiny3x5.h>
#include "config.h"
#include "src/entities/Entity.h"
#include "src/game/Game.h"
#include "src/game/SaveGame.h"
#include "src/game/Sounds.h"
#include "src/map/Map.h"
#include "src/ui/Levels.h"
#include "src/ui/Title.h"
#include "src/ui/Ui.h"

void setup() {
    chgame.boot();                  // buttons; START held 3 s goes back to the menu
    gfx_begin(GFX_DIV2, GFX_12BPP); // the panel: 128x128, 16 colours on screen
    pal::init(SPRITE_PALETTE);      // our palette, sprites/factory-designer.hex (0 black, 1 white)
    // Indices 14 and 15 are FX_A / FX_B for CHGame, and pal::tick() runs them through a rainbow.
    // Ours are real colours (14 dark blue, 15 transparent): stop the cycling and put them back.
    pal::setCycling(false);
    pal::setFx(C_DARK_BLUE, SPRITE_PALETTE[C_DARK_BLUE]);
    pal::setFx(SPRITE_TRANSPARENT, SPRITE_PALETTE[SPRITE_TRANSPARENT]);
    gfx_setFont(&CHGfx_Tiny3x5);    // default font: 3x5 pixels, y of gfx_text is the baseline
    initSounds();
    loadSettings(); // may turn the sound off
    openTitle();
    chgame.setFrameRate(60);
}

void loop() {
    if (!chgame.nextFrame()) { // 60 times a second
        __WFI();               // sleep until an interrupt: saves the battery, and an emulator's time
        return;
    }
    chgame.pollButtons();

    if (levelsOpen()) {
        updateLevels();
    } else if (titleOpen()) {
        updateEntities(); // the factory behind the title
        updateTitle();    // START: the list of levels
    } else {
        updateUi();
        if (!uiPaused()) {
            gameUpdate();
        }
    }
    updateMap();
    pal::tick();
    updateLed();

    // The game runs at 60 a second but draws at 30, which leaves the time for a full factory and the sound.
    static bool drawNow = false;
    drawNow = !drawNow;
    if (!drawNow) {
        return;
    }
    gfx_wait(); // the last frame has gone out: draw the next
    updateSave(); // writes flash through CHGfx's scratch buffer: only while no flush runs. Before a level takes this one's place
    if (levelsOpen()) {
        levelsReadCard(); // the card is on the screen's bus: only while no flush runs. May start a level
    }
    if (levelsOpen()) {
        drawLevels();
        gfx_flushAsync();
        return;
    }
    if (titleOpen()) {
        drawTitle();
        gfx_flushAsync();
        return;
    }
    pal::commit();
    drawMap(); // with the bars it covers the whole screen
    drawEntities();
    drawUi();
    gfx_flushAsync(); // sent by DMA while the next frame's logic runs
}
