#include "Dialog.h"
#include "Pictures.h"
#include "../../config.h"
#include "../game/Sounds.h"

#define DIALOG_QUEUE 8
#define TOAST_FRAMES 60 // drawn ones, 30 a second

struct Message {
    const char *title;
    const char *text;
    void (*yes)(); // of a question, else nullptr
};

static Message queue[DIALOG_QUEUE];
static uint8_t queueHead = 0, queueCount = 0;
static uint8_t openedAt = 0; // frames since the message showed: a button only closes it after a moment

static const char *toastText = nullptr;
static uint8_t toastFrames = 0;

void dialogPush(const char *title, const char *text) {
    dialogAsk(title, text, nullptr);
}

void dialogAsk(const char *title, const char *text, void (*yes)()) {
    if (queueCount == DIALOG_QUEUE) {
        return; // full: drop it rather than lose an older one
    }
    queue[(queueHead + queueCount) % DIALOG_QUEUE] = {title, text, yes};
    if (queueCount == 0) {
        openedAt = 0;
        sfx(Sfx::Message);
    }
    queueCount++;
}

bool dialogActive() {
    return queueCount > 0;
}

void updateDialog() {
    if (queueCount == 0) {
        return;
    }
    if (openedAt < 20) {
        openedAt++; // a press meant for the game does not close it at once
        return;
    }
    void (*const yes)() = queue[queueHead].yes;
    const bool agreed = chgame.justPressed(BTN_DO);
    if (!agreed && !(yes && chgame.justPressed(BTN_TURN))) {
        return;
    }
    queueHead = (queueHead + 1) % DIALOG_QUEUE;
    queueCount--;
    sfx(agreed ? Sfx::Pick : Sfx::Close);
    openedAt = 0;
    if (agreed && yes) {
        yes();
    }
}

void drawDialog() {
    if (queueCount == 0) {
        return;
    }
    const Message &m = queue[queueHead];
    // Nearly the whole screen, in the built-in 5x7 font: 19 characters a line, up to 7 lines
    // (DIALOG_COLS x DIALOG_ROWS). Only the footer stays in the game's small font.
    const int x = WINDOW_X, y = 9, w = WINDOW_W, h = 88; // ends above the bottom bars
    drawWindow(y, h, m.title);
    bigText(x + 4, y + 15, m.text, C_WHITE);

    // "A Next" / "A OK" in the corner, or "A Yes" with "B No" on the left
    const char *more = m.yes ? "Yes" : queueCount > 1 ? "Next" : "OK";
    if (m.yes) {
        drawButton(Button::Turn, x + 5, y + h - 12);
        gfx_text(x + 22, y + h - 4, "No", C_GOLD);
    }
    int tw = gfx_textWidth(more);
    drawButton(Button::Do, x + w - tw - 22, y + h - 12);
    gfx_text(x + w - tw - 5, y + h - 4, more, C_GOLD);
}

void dialogToast(const char *text) {
    toastText = text;
    toastFrames = TOAST_FRAMES;
}

void drawToast() {
    if (toastFrames == 0 || !toastText) {
        return;
    }
    toastFrames--;
    int w = gfx_textWidth(toastText);
    int x = (128 - w) / 2;
    gfx_fillRect(x - 3, 10, w + 6, 9, C_RED);
    gfx_text(x, 17, toastText, C_WHITE);
}
