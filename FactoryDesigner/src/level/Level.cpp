#include "Level.h"
#include <string.h>
#include "../map/Map.h"

Level level;

// Names in the files, by ITEM_*.
static const char *const ITEM_KEYS[ITEM_TYPE_COUNT] = {
    nullptr,          // ITEM_NONE
    "coal",           // ITEM_COAL
    "iron_ore",       // ITEM_IRON_ORE
    "copper_ore",     // ITEM_COPPER_ORE
    "iron_bar",       // ITEM_IRON_BAR
    "copper_bar",     // ITEM_COPPER_BAR
    "diamond",        // ITEM_DIAMOND
    "silver_ore",     // ITEM_SILVER_ORE
    "crushed_silver", // ITEM_CRUSHED_SILVER
    "silver_bar",     // ITEM_SILVER_BAR
    "wire",           // ITEM_WIRE
    "motor",          // ITEM_MOTOR
    "circuit",        // ITEM_CIRCUIT
    "ring",           // ITEM_RING
    "robot",          // ITEM_ROBOT
};

// The machines, by ENTITY_*: their names in the files, and what they cost unless a level says otherwise.
static const char *const MACHINE_KEYS[ENTITY_TYPE_COUNT] = {
    nullptr,     // ENTITY_NONE
    "belt",      // ENTITY_CONVEYOR
    "drill",     // ENTITY_DRILL
    "smelter",   // ENTITY_SMELTER
    nullptr,     // ENTITY_RAMP: part of the map
    "crusher",   // ENTITY_CRUSHER
    "splitter",  // ENTITY_SPLITTER
    "roller",    // ENTITY_ROLLER
    "assembler", // ENTITY_ASSEMBLER
    "jeweller",  // ENTITY_JEWELLER
};
static const uint8_t PRICES[ENTITY_TYPE_COUNT] = {0, 3, 25, 60, 0, 80, 20, 70, 120, 150};

enum : uint8_t {
    KEY_NAME,
    KEY_NEED,
    KEY_USE,
    KEY_TIME,
    KEY_COST, // up to here: required, and in the order of LevelError::Missing...
    KEY_TEXT,
    KEY_PRICE,
    KEY_MAP,
    KEY_COUNT
};
static const char *const KEYS[KEY_COUNT] = {"name", "need", "use", "time", "cost", "text", "price", "map"};
#define KEYS_REPEATED (1 << KEY_NEED | 1 << KEY_PRICE)

static const char *const ERRORS[] = {
    "",
    "Only plain ASCII characters, please",
    "The line is too long",
    "Unknown key",
    "This key was given before",
    "The name must have 1 to 18 characters",
    "The text must fit in 95 characters and 5 lines of 19",
    "At most 3 orders",
    "Unknown item",
    "This item was ordered before",
    "The amount must be 1 to 999",
    "Unknown machine",
    "This machine was given before",
    "No machines given",
    "Three rising numbers, please, 1 to 60000",
    "The price must be 0 to 999",
    "\"name\" is missing above the map",
    "\"need\" is missing above the map",
    "\"use\" is missing above the map",
    "\"time\" is missing above the map",
    "\"cost\" is missing above the map",
    "There is no map",
    "The map starts on the next line",
    "Unknown character in the map",
    "There is no water in the game yet",
    "The map must be 8 to 32 cells wide",
    "This row is not as wide as the first",
    "The map has over 240 cells",
    "The map must have 6 rows or more",
    "The bay must be BBBBBB over BBBRRR in the top rows, once",
};
static_assert(sizeof(ERRORS) / sizeof(ERRORS[0]) == (int)LevelError::Count, "words for every error");

const char *levelErrorText(LevelError error) {
    return ERRORS[(int)error];
}

uint8_t wrapLine(const char *&text, uint8_t cols) {
    while (*text == ' ') {
        text++;
    }
    uint8_t length = 0, words = 0; // words: the length up to the end of the last whole word
    while (length < cols && text[length]) {
        length++;
        if (text[length - 1] != ' ' && (text[length] == ' ' || !text[length])) {
            words = length;
        }
    }
    if (words) {
        length = words;
    }
    text += length;
    return length;
}

static const char *skipBlanks(const char *s) {
    while (*s == ' ') {
        s++;
    }
    return s;
}

// Takes the next word off `s`: its number in `names`, or `count` if it is none of them.
static uint8_t takeWord(const char *&s, const char *const *names, uint8_t count) {
    s = skipBlanks(s);
    uint8_t length = 0;
    while (s[length] && s[length] != ' ') {
        length++;
    }
    uint8_t i = 0;
    while (i < count && !(names[i] && strlen(names[i]) == length && !memcmp(names[i], s, length))) {
        i++;
    }
    s += length;
    return i;
}

// Takes the next word off `s`, a number of at most `limit`. False if it is not.
static bool takeNumber(const char *&s, uint16_t limit, uint16_t &out) {
    s = skipBlanks(s);
    uint32_t n = 0;
    bool good = *s != 0;
    for (; *s && *s != ' '; s++) {
        good = good && *s >= '0' && *s <= '9';
        n = n * 10 + (uint8_t)(*s - '0');
        good = good && n <= limit;
    }
    out = n;
    return good;
}

static bool atEnd(const char *s) {
    return !*skipBlanks(s);
}

LevelReader::LevelReader() {
    memset(&level, 0, sizeof(level));
    for (uint8_t i = 0; i < ENTITY_TYPE_COUNT; i++) {
        level.price[i] = PRICES[i];
    }
}

void LevelReader::feed(const char *text, uint16_t size) {
    for (; size && error_ == LevelError::None; size--) {
        char c = *text++;
        if (c == '\n') {
            endLine();
            if (error_ == LevelError::None) {
                lineNumber_++;
            }
            continue;
        }
        if (c == '\t') {
            c = ' ';
        }
        if (c == '\r') {
            continue;
        }
        if (c < ' ' || c > '~') {
            error_ = LevelError::NotAscii;
        } else if (c == ';') {
            comment_ = true;
        } else if (comment_ || (c == ' ' && (length_ == 0 || length_ == LEVEL_LINE_CHARS))) {
            continue;
        } else if (length_ == LEVEL_LINE_CHARS) {
            error_ = LevelError::LineLong;
        } else {
            line_[length_++] = c;
        }
        if (error_ != LevelError::None) {
            lastLine_ = lineNumber_;
        }
    }
}

void LevelReader::endLine() {
    while (length_ > 0 && line_[length_ - 1] == ' ') {
        length_--;
    }
    line_[length_] = 0;
    if (length_ > 0) {
        lastLine_ = lineNumber_;
        if (inMap_) {
            error_ = readRow();
        } else {
            readKey();
        }
    }
    length_ = 0;
    comment_ = false;
}

void LevelReader::readKey() {
    const char *value = line_;
    const uint8_t key = takeWord(value, KEYS, KEY_COUNT);
    const uint8_t bit = 1 << key;
    if (key == KEY_COUNT) {
        error_ = LevelError::Key;
    } else if (keysSeen_ & bit & ~KEYS_REPEATED) {
        error_ = LevelError::KeyTwice;
    } else {
        keysSeen_ |= bit;
        error_ = readValue(key, skipBlanks(value));
    }
}

static LevelError readLimits(const char *s, uint16_t *limits) {
    for (uint8_t i = 0; i < 3; i++) {
        if (!takeNumber(s, 60000, limits[i]) || limits[i] <= (i ? limits[i - 1] : 0)) {
            return LevelError::Limits;
        }
    }
    return atEnd(s) ? LevelError::None : LevelError::Limits;
}

LevelError LevelReader::readValue(uint8_t key, const char *s) {
    switch (key) {
    case KEY_NAME: {
        const size_t length = strlen(s);
        if (length == 0 || length > LEVEL_NAME_CHARS) {
            return LevelError::Name;
        }
        memcpy(level.name, s, length);
        break;
    }
    case KEY_TEXT: {
        const size_t length = strlen(s);
        const char *rest = s;
        for (uint8_t i = 0; i < LEVEL_TEXT_ROWS; i++) {
            wrapLine(rest, LEVEL_TEXT_COLS);
        }
        if (length > LEVEL_TEXT_CHARS || *rest) {
            return LevelError::Text;
        }
        memcpy(level.text, s, length);
        break;
    }
    case KEY_NEED: {
        if (level.needCount == LEVEL_ORDERS) {
            return LevelError::Orders;
        }
        LevelOrder &order = level.need[level.needCount];
        order.item = takeWord(s, ITEM_KEYS, ITEM_TYPE_COUNT);
        if (order.item == ITEM_TYPE_COUNT) {
            return LevelError::Item;
        }
        for (uint8_t i = 0; i < level.needCount; i++) {
            if (level.need[i].item == order.item) {
                return LevelError::ItemTwice;
            }
        }
        if (!takeNumber(s, 999, order.amount) || order.amount == 0 || !atEnd(s)) {
            return LevelError::Amount;
        }
        level.needCount++;
        break;
    }
    case KEY_USE:
        while (!atEnd(s)) {
            const uint8_t machine = takeWord(s, MACHINE_KEYS, ENTITY_TYPE_COUNT);
            if (machine == ENTITY_TYPE_COUNT) {
                return LevelError::Machine;
            }
            if (memchr(level.use, machine, level.useCount)) {
                return LevelError::MachineTwice;
            }
            level.use[level.useCount++] = machine;
        }
        return level.useCount ? LevelError::None : LevelError::NoMachine;
    case KEY_TIME:
        return readLimits(s, level.time);
    case KEY_COST:
        return readLimits(s, level.cost);
    case KEY_PRICE: {
        const uint8_t machine = takeWord(s, MACHINE_KEYS, ENTITY_TYPE_COUNT);
        if (machine == ENTITY_TYPE_COUNT) {
            return LevelError::Machine;
        }
        if (!takeNumber(s, 999, level.price[machine]) || !atEnd(s)) {
            return LevelError::Price;
        }
        break;
    }
    case KEY_MAP:
        if (*s) {
            return LevelError::MapLine;
        }
        for (uint8_t i = KEY_NAME; i <= KEY_COST; i++) {
            if (!(keysSeen_ & 1 << i)) {
                return (LevelError)((uint8_t)LevelError::MissingName + i);
            }
        }
        inMap_ = true;
        beginMap();
        break;
    }
    return LevelError::None;
}

// The loading bay is right if the top two rows have their piece of it in the same column, and there is no more of it.
static bool bayRight(const char *row, uint8_t y) {
    static const char *const BAY[LOADING_BAY_H] = {"BBBBBB", "BBBRRR"};
    const uint8_t first = strcspn(row, "BR");
    if (y >= LOADING_BAY_H) {
        return !row[first];
    }
    if (strncmp(row + first, BAY[y], LOADING_BAY_W) || (y > 0 && first != mapBayX)) {
        return false;
    }
    row += first + LOADING_BAY_W;
    return !row[strcspn(row, "BR")];
}

LevelError LevelReader::readRow() {
    if (line_[strspn(line_, ".cipvdsBRw")]) {
        return LevelError::MapCell;
    }
    if (strchr(line_, 'w')) {
        return LevelError::MapWater;
    }
    if (mapHeight == 0 ? length_ < MAP_MIN_WIDTH || length_ > MAP_MAX_SIDE : length_ != mapWidth) {
        return mapHeight == 0 ? LevelError::MapWidth : LevelError::MapRow;
    }
    if ((mapHeight + 1) * length_ > MAP_MAX_CELLS) { // so no more than 30 rows either
        return LevelError::MapLarge;
    }
    if (!bayRight(line_, mapHeight)) {
        return LevelError::MapBay;
    }
    addMapRow(line_, length_);
    return LevelError::None;
}

LevelError LevelReader::finish() {
    if (error_ == LevelError::None) {
        endLine(); // the last line may lack its end
    }
    if (error_ == LevelError::None && !inMap_) {
        error_ = LevelError::MissingMap;
    }
    if (error_ == LevelError::None && mapHeight < MAP_MIN_HEIGHT) {
        error_ = LevelError::MapSmall;
    }
    return error_;
}
