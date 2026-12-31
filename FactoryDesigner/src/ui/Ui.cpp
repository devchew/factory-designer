#include "Ui.h"
#include "Dialog.h"
#include "Menu.h"
#include "Pictures.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

static uint8_t cursorX, cursorY; // in cells
static uint8_t selected = 0;     // the slot of the hotbar picked

// The machines in the hotbar, left to right, then REM.
static const uint8_t HOTBAR[] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};
#define HOTBAR_MACHINES (sizeof(HOTBAR) / sizeof(HOTBAR[0]))
#define HOTBAR_DEMOLISH HOTBAR_MACHINES
#define HOTBAR_Y MAP_VIEW_H

// A dashed frame round the cell under the cursor.
static void drawCursor() {
    const int x0 = mapScreenX(cursorX), y0 = mapScreenY(cursorY);
    clipToMap();
    for (int i = 0; i < GRID_SIZE; i++) {
        if (i % 4 < 2) {
            gfx_pixel(x0 + i, y0, C_WHITE);                 // top
            gfx_pixel(x0 + i, y0 + GRID_SIZE - 1, C_WHITE); // bottom
            gfx_pixel(x0, y0 + i, C_WHITE);                 // left
            gfx_pixel(x0 + GRID_SIZE - 1, y0 + i, C_WHITE); // right
        }
    }
    gfx_resetClip();
}

static void drawSlot(int x, uint8_t icon, bool picked) {
    gfx_roundRect(x, HOTBAR_Y + 1, 16, 16, 1, picked ? C_RUST : C_SLATE);
    drawIcon(icon, x + 4, HOTBAR_Y + 5);
}

static void drawHotbar() {
    gfx_fillRect(0, HOTBAR_Y, SCREEN_W, 18, C_GREY); // background
    for (uint8_t i = 0; i < HOTBAR_MACHINES; i++) {
        drawSlot(1 + i * 18, HOTBAR[i], selected == i);
    }
    drawSlot(111, ICON_DEMOLISH, selected == HOTBAR_DEMOLISH);
}

// A black box with a frame, stuck to an edge of the screen (or the hotbar): only the corner pointing
// away from the edges is round. It is drawn as a bigger rounded box whose other corners lie past the
// edges, cut off by the clip. Visible: x0..x1, y0..y1, the frame included.
#define PANEL_R 2
static void drawPanel(int x0, int y0, int x1, int y1, bool left, bool top) {
    gfx_setClip(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
    int bx0 = left ? x0 - PANEL_R - 1 : x0, bx1 = left ? x1 : x1 + PANEL_R + 1;
    int by0 = top ? y0 - PANEL_R - 1 : y0, by1 = top ? y1 : y1 + PANEL_R + 1;
    gfx_fillRoundRect(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1, PANEL_R, C_BLACK);
    gfx_roundRect(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1, PANEL_R, C_STONE);
    gfx_resetClip();
}

// What is under the cursor, in a box on the hotbar: the machine and the ground it stands on.
// It sits on the half of the screen away from the cursor, so it never hides the cell it names.
static void drawInfo() {
    char buf[32];
    uint8_t tile = getTileAt(cursorX, cursorY);
    const Entity *e = getEntityAt(cursorX, cursorY);
    if (e && e->type == ENTITY_RAMP) {
        fmtStr(buf, "Ramp: takes everything");
    } else if (e) {
        char *p = fmtStr(buf, entityName(e->type));
        if (tile != MAP_EMPTY) {
            p = fmtStr(p, " on ");
            fmtStr(p, mapTileName(tile));
        }
    } else if (tile == MAP_EMPTY) {
        return; // plain earth: nothing worth saying
    } else {
        fmtStr(buf, tile == MAP_STONE ? "Rock" : mapTileName(tile));
    }
    int w = gfx_textWidth(buf);
    if (mapScreenX(cursorX) + GRID_SIZE / 2 < SCREEN_W / 2) {
        drawPanel(126 - w - 3, 89, 127, 97, false, false); // round at the top left
        gfx_text(126 - w, 96, buf, C_WHITE);
    } else {
        drawPanel(0, 89, w + 3, 97, true, false); // round at the top right
        gfx_text(2, 96, buf, C_WHITE);
    }
}

// Hold BTN_DO and move: a line of belts, or (on the REM slot) a line of removals. Starts with it pressed.
static bool dragging = false;

// Holding a direction moves on by itself, faster the longer it is held.
#define REPEAT_DELAY 16 // frames held before the first repeat
static uint8_t heldFrames[4];

static bool directionFires(uint8_t dir, uint8_t button) {
    if (!chgame.pressed(button)) {
        heldFrames[dir] = 0;
        return false;
    }
    uint8_t h = heldFrames[dir] < UINT8_MAX ? ++heldFrames[dir] : UINT8_MAX;
    if (h == 1) {
        return true; // the press itself
    }
    if (h < REPEAT_DELAY) {
        return false;
    }
    uint8_t rate = h < 48 ? 6 : h < 96 ? 4
                                       : 2; // 10, then 15, then 30 cells a second
    return (h - REPEAT_DELAY) % rate == 0;
}

// Moves the cursor one cell for a pressed (or held) direction; returns the direction (0 up .. 3 left)
// or 0xFF. It stops at the edges of the map. While dragging it moves one cell a frame, so the
// line stays in one piece.
static uint8_t updateCursor() {
    static const uint8_t BUTTONS[4] = {UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, LEFT_BUTTON};
    uint8_t moved = 0xFF;
    for (uint8_t dir = 0; dir < 4; dir++) {
        if (!directionFires(dir, BUTTONS[dir]) || (dragging && moved != 0xFF)) {
            continue;
        }
        int x = cursorX + DIR_DX[dir], y = cursorY + DIR_DY[dir];
        if (!mapHas(x, y)) {
            continue;
        }
        cursorX = x;
        cursorY = y;
        moved = dir;
    }
    if (moved != 0xFF) {
        sfx(Sfx::Cursor);
    }
    scrollToCell(cursorX, cursorY); // the view follows the cursor
    return moved;
}

// One step of a drag: the cursor has just moved `dir` from (fromX, fromY) while BTN_DO is held.
static void dragStep(int fromX, int fromY, uint8_t dir) {
    if (selected == HOTBAR_DEMOLISH) {
        gameDemolish(cursorX, cursorY);
        return;
    }
    if (selected >= HOTBAR_MACHINES || HOTBAR[selected] != ENTITY_CONVEYOR) {
        return; // only belts are laid in lines
    }
    // A belt on the new cell, pointing on; a belt already there is turned, any other machine is left alone.
    Entity *here = getEntityAt(cursorX, cursorY);
    if (here) {
        if (here->type == ENTITY_CONVEYOR && here->direction != dir) {
            setEntityDirection(*here, dir);
        }
    } else if (gameBuild(cursorX, cursorY, ENTITY_CONVEYOR)) {
        here = getEntityAt(cursorX, cursorY);
        setEntityDirection(*here, dir);
    }
    // The belt we came from points at the new cell, if what is there takes items from that side:
    // a belt, the back of a smelter, a ramp. Not at a drill, nor at a cell the belt could not go on.
    uint8_t side = (dir + 2) % 4; // the new cell's side facing the old one
    Entity *prev = getEntityAt(fromX, fromY);
    if (here && (entityIO(*here) & IO_IN(side)) && prev && prev->type == ENTITY_CONVEYOR && prev->direction != dir) {
        setEntityDirection(*prev, dir);
    }
}

static void updateSelectedEntity() {
    if (chgame.justPressed(BTN_DO)) {
        dragging = true; // until it is let go
        if (selected == HOTBAR_DEMOLISH) {
            gameDemolish(cursorX, cursorY);
        } else {
            gameBuild(cursorX, cursorY, HOTBAR[selected]);
        }
        return;
    }

    if (chgame.justPressed(BTN_TURN)) {
        if (Entity *e = getEntityAt(cursorX, cursorY)) {
            if (entityCanRotate(*e)) {
                sfx(Sfx::Rotate);
            }
            rotateEntity(*e);
            return;
        }
    }
    if (chgame.justPressed(SELECT_BUTTON)) {
        selected = selected == HOTBAR_DEMOLISH ? 0 : selected + 1;
        sfx(Sfx::Pick);
    }
}

static void drawBar() {
    gfx_fillRect(0, 116, SCREEN_W, 12, C_STONE); // background

    drawButton(Button::Do, 0, 117);
    gfx_text(17, 124, selected == HOTBAR_DEMOLISH ? "Remove" : "Place", C_WHITE);

    const Entity *e = getEntityAt(cursorX, cursorY);
    if (e && entityCanRotate(*e)) {
        drawButton(Button::Turn, 44, 117);
        gfx_text(61, 124, "Rotate", C_WHITE);
    }

    drawButton(Button::Select, 96, 117);
    gfx_text(112, 124, "Pick", C_WHITE);
}

void initUi() {
    selected = 0; // belts
    cursorX = mapBayX + LOADING_BAY_DOCK_FIRST + 1; // below the middle ramp
    cursorY = LOADING_BAY_H + 1;
    scrollToCorner(0, 0); // whatever was in view before
    scrollToCell(cursorX, cursorY);
    scrollNow();
}

void updateUi() {
    if (dialogActive()) {
        dragging = false;
        updateDialog();
        return;
    }
    if (menuOpen()) {
        dragging = false;
        updateMenu();
        return;
    }
    if (chgame.justPressed(START_BUTTON)) {
        openMenu();
        return;
    }
    if (dragging && !chgame.pressed(BTN_DO)) {
        dragging = false;
    }
    int fromX = cursorX, fromY = cursorY;
    uint8_t moved = updateCursor();
    if (dragging && moved != 0xFF) {
        dragStep(fromX, fromY, moved);
        return;
    }
    updateSelectedEntity();
}

bool uiPaused() {
    return dialogActive() || menuOpen();
}

void drawUi() {
    drawCursor();
    drawToast();
    drawInfo();
    drawBar();
    drawHotbar();
    drawMenu();
    drawDialog();
}
