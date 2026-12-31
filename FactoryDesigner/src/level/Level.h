#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// The level being played, and the reader of the text files it comes from (PLAN.md, section 5). Nothing here knows the
// card or the screen: tests/level builds it on a PC. scripts/levels.py and web/editor/level.js have the same rules: change all three together.

#define LEVEL_ORDERS 3 // at most
#define LEVEL_NAME_CHARS 18
#define LEVEL_TEXT_CHARS 95
#define LEVEL_TEXT_COLS 19 // the text is wrapped to this,
#define LEVEL_TEXT_ROWS 5  // and must fit in so many lines

struct LevelOrder {
    uint8_t item;    // ITEM_*
    uint16_t amount; // 1-999
};

// Its map is apart: the reader puts it straight into Map.
struct Level {
    uint16_t fingerprint; // of the file it came from (Card.h); 0 = no level is being played
    char name[LEVEL_NAME_CHARS + 1];
    char text[LEVEL_TEXT_CHARS + 1]; // "" if it has none
    LevelOrder need[LEVEL_ORDERS];
    uint8_t needCount;
    uint8_t use[ENTITY_TYPE_COUNT]; // the machines allowed (ENTITY_*), in the order they are picked in
    uint8_t useCount;
    uint16_t time[3];                  // at most so many seconds for 3, 2, 1 stars
    uint16_t cost[3];                  // at most so many $ for 3, 2, 1 coins
    uint16_t price[ENTITY_TYPE_COUNT]; // of a machine, by ENTITY_*
};

extern Level level; // the one being played; written by LevelReader, but for the fingerprint: it knows no files

// What can be wrong with a file. The words are in levelErrorText.
enum class LevelError : uint8_t {
    None,
    NotAscii,
    LineLong,
    Key,
    KeyTwice,
    Name,
    Text,
    Orders,
    Item,
    ItemTwice,
    Amount,
    Machine,
    MachineTwice,
    NoMachine,
    Limits,
    Price,
    MissingName,
    MissingNeed,
    MissingUse,
    MissingTime,
    MissingCost,
    MissingMap,
    MapLine,
    MapCell,
    MapWater,
    MapWidth,
    MapRow,
    MapLarge,
    MapSmall,
    MapBay,
    Count
};
const char *levelErrorText(LevelError error);

#define LEVEL_LINE_CHARS 120 // of a line, without its comment and the blanks around it

// Reads a level file into `level` and the map, a piece at a time: feed() all of it, then finish(). After an error both
// are half filled and must not be played.
class LevelReader {
  public:
    LevelReader();
    void feed(const char *text, uint16_t size);
    LevelError finish();
    LevelError error() const {
        return error_;
    }
    // Of the error, from 1. What is missing is noticed at the `map` line, or at the end: the last line with something on it.
    uint16_t errorLine() const {
        return lastLine_;
    }

  private:
    void endLine();
    void readKey();
    LevelError readValue(uint8_t key, const char *value);
    LevelError readRow();

    char line_[LEVEL_LINE_CHARS + 1];
    uint8_t length_ = 0;  // of what is in line_, blanks at its end included
    bool comment_ = false; // past the ; of this line
    uint16_t lineNumber_ = 1;
    uint16_t lastLine_ = 1; // the last one with something on it
    uint8_t keysSeen_ = 0;  // bits, by KEY_*
    bool inMap_ = false;
    LevelError error_ = LevelError::None;
};

// Word wrap: how many characters of `text` go on the next line of `cols`; `text` moves on to the line after it. A word
// longer than a line is cut. 0 at the end of the text.
uint8_t wrapLine(const char *&text, uint8_t cols);
