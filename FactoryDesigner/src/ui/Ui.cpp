#include "Ui.h"
#include "Briefing.h"
#include "Dialog.h"
#include "Levels.h"
#include "Menu.h"
#include "Pictures.h"
#include "Recipes.h"
#include "Result.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../level/Level.h"
#include "../map/Map.h"

static uint8_t cursorX, cursorY; // in cells
static uint8_t selected = 0;     // the machine picked: level.use[selected], or removing, after the last of them

static bool removing() {
    return selected >= level.useCount;
}

#define BAR_Y MAP_VIEW_H  // what is picked, the order, the cost and the clock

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

// The machine picked, between arrows (hold BTN_TURN and press left or right), and its price.
static void drawPicked() {
    for (uint8_t i = 0; i < 3; i++) {
        gfx_vline(3 - i, BAR_Y + 9 - 2 + i, 5 - 2 * i, C_GOLD);
        gfx_vline(24 + i, BAR_Y + 9 - 2 + i, 5 - 2 * i, C_GOLD);
    }
    gfx_roundRect(6, BAR_Y + 1, 16, 16, 1, C_RUST);
    if (removing()) {
        drawIcon(ICON_DEMOLISH, 10, BAR_Y + 5);
        gfx_text(29, BAR_Y + 11, "Remove", C_WHITE);
        return;
    }
    const uint8_t type = level.use[selected];
    char buf[12];
    drawIcon(type, 10, BAR_Y + 5);
    gfx_text(29, BAR_Y + 7, entityName(type), C_WHITE);
    fmtMoney(buf, level.price[type]);
    gfx_text(29, BAR_Y + 15, buf, C_GOLD);
}

// What is ordered, each item `step` pixels on: how many, and before that how many are in once the factory runs.
static void drawOrder(int x, int step, bool withDelivered) {
    for (uint8_t i = 0; i < level.needCount; i++, x += step) {
        const LevelOrder &order = level.need[i];
        const uint16_t in = gameDelivered(i);
        char buf[16], *p = buf;
        if (withDelivered) {
            p = fmtStr(fmtInt(p, in), "/");
        }
        fmtInt(p, order.amount);
        gfx_blit(SPR_ITEMS[order.item], x, BAR_Y + 1, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
        gfx_text(x + ITEM_W + 1, BAR_Y + 7, buf, in == order.amount ? C_GREEN : C_WHITE);
    }
}

// Three orders fit beside the picked machine by their amounts alone. While the factory runs nothing can be picked:
// they take the whole width, with what is in.
static void drawStatus() {
    const bool building = gamePhase() == Phase::Build;
    char buf[12];
    gfx_fillRect(0, BAR_Y, SCREEN_W, HINTS_Y - BAR_Y, C_SLATE);
    if (building) {
        drawPicked();
        gfx_vline(65, BAR_Y + 1, 16, C_STONE);
    }
    const int x = building ? 68 : 2;
    drawOrder(x, building ? 20 : 42, !building);
    fmtMoney(buf, gameCost());
    gfx_text(x, BAR_Y + 15, buf, C_GOLD);
    if (!building) {
        fmtTime(buf, gameSeconds());
        gfx_text(x + 42, BAR_Y + 15, buf, C_WHITE);
        fmtInt(fmtStr(buf, "x"), gameSpeed());
        gfx_text(x + 84, BAR_Y + 15, buf, C_DIAMOND);
    }
}

// A black box with a frame, stuck to an edge of the screen (or the bottom bars): only the corner pointing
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

// What is under the cursor, in a box on the bottom bars: the machine and the ground it stands on.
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

// Hold BTN_DO and move: a line of belts, or (with removing picked) a line of removals. Starts with it pressed.
static bool dragging = false;

// BTN_TURN acts when it is let go, so that holding it can scroll through the machines without turning one.
enum class Turn : uint8_t {
    Up,
    Down,   // held, and nothing done with it yet
    Picking // held, and a machine picked with it
};
static Turn turn = Turn::Up;
static bool dpadLocked = false; // a direction held for the picking does not move the cursor: it must be let go first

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

static const uint8_t DIR_BUTTONS[4] = {UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, LEFT_BUTTON};

// Moves the cursor one cell for a pressed (or held) direction; returns the direction (0 up .. 3 left)
// or 0xFF. It stops at the edges of the map. While dragging it moves one cell a frame, so the
// line stays in one piece.
static uint8_t updateCursor() {
    uint8_t moved = 0xFF;
    for (uint8_t dir = 0; dir < 4; dir++) {
        if (!directionFires(dir, DIR_BUTTONS[dir]) || (dragging && moved != 0xFF)) {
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
    if (removing()) {
        gameDemolish(cursorX, cursorY);
        return;
    }
    if (level.use[selected] != ENTITY_CONVEYOR) {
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

// `step` 1: the next machine, -1: the one before; removing is the last.
static void pick(int step) {
    const int count = level.useCount + 1;
    selected = (selected + step + count) % count;
    sfx(Sfx::Pick);
}

// Whether there is a machine to rotate under the cursor.
static Entity *rotatable() {
    Entity *e = getEntityAt(cursorX, cursorY);
    return e && entityCanRotate(*e) ? e : nullptr;
}

// BTN_TURN: held with left or right it picks a machine; pressed alone it rotates the one under the cursor, or picks
// the next one. True while it is held: the cursor stays.
static bool updateTurn() {
    if (chgame.justPressed(BTN_TURN)) {
        turn = Turn::Down;
        dragging = false;
    }
    if (turn == Turn::Up) {
        return false;
    }
    if (!chgame.pressed(BTN_TURN)) {
        if (turn == Turn::Down) {
            if (Entity *e = rotatable()) {
                rotateEntity(*e);
                sfx(Sfx::Rotate);
            } else {
                pick(1);
            }
        }
        turn = Turn::Up;
        return false;
    }
    for (uint8_t dir = 0; dir < 4; dir++) {
        if (directionFires(dir, DIR_BUTTONS[dir])) {
            turn = Turn::Picking; // up and down pick nothing, but the button was not meant to rotate
            dpadLocked = true;
            if (DIR_DX[dir]) {
                pick(DIR_DX[dir]);
            }
        }
    }
    return true;
}

static void updateBuilding() {
    if (chgame.justPressed(SELECT_BUTTON)) {
        gameRun();
        return;
    }
    if (updateTurn()) {
        return;
    }
    if (dpadLocked) {
        dpadLocked = false;
        for (uint8_t dir = 0; dir < 4; dir++) {
            dpadLocked |= chgame.pressed(DIR_BUTTONS[dir]);
            heldFrames[dir] = 0;
        }
        if (dpadLocked) {
            return;
        }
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
    if (chgame.justPressed(BTN_DO)) {
        dragging = true; // until it is let go
        if (removing()) {
            gameDemolish(cursorX, cursorY);
        } else {
            gameBuild(cursorX, cursorY, level.use[selected]);
        }
    }
}

static void updateRunning() {
    if (chgame.justPressed(SELECT_BUTTON)) {
        gameStop();
        return;
    }
    if (chgame.justPressed(BTN_TURN)) {
        gameNextSpeed();
    }
    for (uint8_t dir = 0; dir < 4; dir++) {
        if (directionFires(dir, DIR_BUTTONS[dir])) {
            scrollBy(DIR_DX[dir], DIR_DY[dir]);
        }
    }
}

static void drawHints() {
    drawHintBar();
    if (recipesOpen()) {
        if (recipesCanShowMore()) {
            drawHint(Button::Do, 0, "Show");
        }
        drawHint(Button::Turn, 64, recipesOnPage() ? "Back" : "Close");
    } else if (briefingOpen()) {
        const bool fresh = briefingOfNewLevel();
        drawHint(Button::Do, 0, fresh ? "Build" : "OK");
        if (fresh) {
            drawHint(Button::Turn, 40, "Levels");
        }
        drawHint(Button::Select, 82, "Recipes");
    } else if (gamePhase() == Phase::Build) {
        drawHint(Button::Do, 0, removing() ? "Remove" : "Place");
        drawHint(Button::Turn, 45, rotatable() ? "Rotate" : "Next");
        drawHint(Button::Select, 90, "Start");
    } else if (gamePhase() == Phase::Run) {
        drawHint(Button::Turn, 0, "Speed");
        drawHint(Button::Start, 45, "Menu");
        drawHint(Button::Select, 90, "Stop");
    } else {
        if (hasNextLevel()) {
            drawHint(Button::Do, 0, "Next");
        }
        drawHint(Button::Turn, 37, "Improve");
        drawHint(Button::Select, 85, "Levels");
    }
}

void initUi() {
    selected = 0; // belts
    scrollToCorner(0, 0); // whatever was in view before
    setCursor(mapBayX + LOADING_BAY_DOCK_FIRST + 1, LOADING_BAY_H + 1); // below the middle ramp
}

void getCursor(uint8_t &x, uint8_t &y) {
    x = cursorX;
    y = cursorY;
}

void setCursor(uint8_t x, uint8_t y) {
    if (!mapHas(x, y)) {
        return;
    }
    cursorX = x;
    cursorY = y;
    scrollToCell(x, y);
    scrollNow();
}

void updateUi() {
    const bool over = uiPaused(); // something is over the game
    if (over || gamePhase() != Phase::Build) {
        dragging = false;
        turn = Turn::Up;
        dpadLocked = true; // for when building goes on
    }
    if (dialogActive()) {
        updateDialog();
    } else if (recipesOpen()) {
        updateRecipes();
    } else if (briefingOpen()) {
        updateBriefing();
    } else if (menuOpen()) {
        updateMenu();
    } else if (gamePhase() == Phase::Done) {
        updateResult();
    } else if (chgame.justPressed(START_BUTTON)) {
        openMenu();
    } else if (gamePhase() == Phase::Run) {
        updateRunning();
    } else {
        updateBuilding();
    }
}

bool uiPaused() {
    return dialogActive() || recipesOpen() || briefingOpen() || menuOpen();
}

void drawUi() {
    if (gamePhase() == Phase::Build && !briefingOpen()) {
        drawCursor();
        drawInfo();
    }
    drawToast();
    drawHints();
    drawStatus();
    drawResult();
    drawMenu();
    drawBriefing();
    drawRecipes();
    drawDialog();
}
