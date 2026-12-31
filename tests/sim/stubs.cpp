// What the game's rules and the saves ask of the screens and the sound: hardly anything, on a PC.
#include "stubs.h"
#include "../../FactoryDesigner/src/game/Sounds.h"
#include "../../FactoryDesigner/src/ui/Briefing.h"
#include "../../FactoryDesigner/src/ui/Dialog.h"
#include "../../FactoryDesigner/src/ui/Ui.h"

void (*askedYes)() = nullptr;
uint8_t stubCursorX = 0, stubCursorY = 0;

void sfx(Sfx) {}
void blinkLed(uint8_t) {}
void dialogPush(const char *, const char *) {}
void dialogAsk(const char *, const char *, void (*yes)()) { askedYes = yes; }
void dialogToast(const char *) {}
void openBriefing(bool) {}
void initUi() { stubCursorX = stubCursorY = 0; }
void getCursor(uint8_t &x, uint8_t &y) { x = stubCursorX, y = stubCursorY; }
void setCursor(uint8_t x, uint8_t y) { stubCursorX = x, stubCursorY = y; }

static bool sound = true, music = true;
bool soundOn() { return sound; }
void setSoundOn(bool on) { sound = on; }
bool musicOn() { return music; }
void setMusicOn(bool on) { music = on; }
