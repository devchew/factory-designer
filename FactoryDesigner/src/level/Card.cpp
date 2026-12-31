#include "Card.h"
#include <string.h>
#include <CHGfx.h>
#include <Fat.h>
#include <SdSpi.h>

#define CARD_FOLDER "FACTORY    " // names as a FAT directory has them: 8 + 3 capitals, padded with spaces
#define LEVEL_EXTENSION "TXT"
#define MAX_RUNS 4 // a file of LEVEL_FILE_BYTES is in at most 4 pieces: a block is the smallest one
#define BLOCK 512

struct LevelFile {
    char name[LEVEL_FILE_CHARS]; // padded with spaces
    fat::File file;
};
static LevelFile levels[CARD_MAX_LEVELS]; // by name
static uint8_t levelCount = 0;
static CardState state = CardState::NoCard;

static CardState fail(CardState why) {
    levelCount = 0;
    return state = why;
}

// What a CHSd error means here; `missing`: the state when something is not there.
static CardState failure(int8_t err, CardState missing) {
    return err == fat::E_READ ? CardState::NoCard : err == fat::E_EXFAT  ? CardState::ExFat
                                                : err == fat::E_NOTFOUND ? missing
                                                                         : CardState::Unreadable;
}

// Puts a level file in its place by name. With the list full, the last one drops out.
static bool addFile(const char *name, const fat::File &f, bool isDir, void *) {
    if (isDir || memcmp(name + LEVEL_FILE_CHARS, LEVEL_EXTENSION, 3)) {
        return true;
    }
    uint8_t at = levelCount;
    while (at > 0 && memcmp(name, levels[at - 1].name, LEVEL_FILE_CHARS) < 0) {
        at--;
    }
    if (at == CARD_MAX_LEVELS) {
        return true;
    }
    if (levelCount < CARD_MAX_LEVELS) {
        levelCount++;
    }
    memmove(&levels[at + 1], &levels[at], (levelCount - 1 - at) * sizeof(LevelFile));
    memcpy(levels[at].name, name, LEVEL_FILE_CHARS);
    levels[at].file = f;
    return true;
}

CardState cardScan() {
    levelCount = 0;
    uint8_t *buf = gfx_chunkScratch();
    if (!sd::init()) {
        return fail(CardState::NoCard);
    }
    int8_t err = fat::mount(buf);
    if (err) {
        return fail(failure(err, CardState::Unreadable));
    }
    fat::File folder;
    err = fat::folder(CARD_FOLDER, folder, buf);
    if (err) {
        return fail(failure(err, CardState::NoFolder));
    }
    err = fat::list(folder, addFile, nullptr, buf);
    if (err) {
        return fail(failure(err, CardState::Unreadable));
    }
    return state = levelCount ? CardState::Ok : CardState::NoLevels;
}

CardState cardState() {
    return state;
}

uint8_t cardLevelCount() {
    return levelCount;
}

void cardLevelFile(uint8_t index, char out[LEVEL_FILE_CHARS + 1]) {
    uint8_t n = 0;
    if (index < levelCount) {
        while (n < LEVEL_FILE_CHARS && levels[index].name[n] != ' ') {
            out[n] = levels[index].name[n];
            n++;
        }
    }
    out[n] = 0;
}

static bool isBlank(char c) {
    return c == ' ' || c == '\t';
}

// The value of the `name` line in the text t .. end.
static void findName(const char *t, const char *end, char *out, uint8_t size) {
    uint8_t n = 0;
    while (t < end) {
        const char *line = t;
        while (t < end && *t != '\n') {
            t++;
        }
        const char *lineEnd = t++;
        while (line < lineEnd && isBlank(*line)) {
            line++;
        }
        if (lineEnd - line < 5 || memcmp(line, "name", 4) || !isBlank(line[4])) {
            continue;
        }
        line += 5;
        while (line < lineEnd && isBlank(*line)) {
            line++;
        }
        while (n < size - 1 && line < lineEnd && *line != ';' && *line >= ' ' && *line <= '~') {
            out[n++] = *line++;
        }
        while (n > 0 && out[n - 1] == ' ') {
            n--;
        }
        break;
    }
    out[n] = 0;
}

// Where a level file is on the card: how many runs, or an error with the state set.
static int8_t findRuns(const fat::File &f, fat::Run *run) {
    const int8_t runs = fat::runs(f, run, MAX_RUNS, gfx_chunkScratch());
    if (runs == fat::E_READ) {
        fail(CardState::NoCard);
    }
    return runs;
}

static uint16_t fingerprint = 0;

uint16_t cardFingerprint() {
    return fingerprint;
}

// CRC-16/CCITT, bit by bit: quick enough for 2 KB, and no table in flash.
static uint16_t crc16(uint16_t crc, const uint8_t *p, uint16_t size) {
    while (size--) {
        crc ^= *p++ << 8;
        for (uint8_t bit = 0; bit < 8; bit++) {
            crc = crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1;
        }
    }
    return crc;
}

CardRead cardReadLevel(uint8_t index, void (*take)(const char *text, uint16_t size, void *ctx), void *ctx) {
    fingerprint = 0;
    if (index >= levelCount) {
        return state == CardState::NoCard ? CardRead::NoCard : CardRead::Damaged;
    }
    const fat::File f = levels[index].file;
    if (f.size > LEVEL_FILE_BYTES) {
        return CardRead::TooLong;
    }
    uint8_t *buf = gfx_chunkScratch();
    fat::Run run[MAX_RUNS];
    const int8_t runs = findRuns(f, run);
    if (runs < 0) {
        return runs == fat::E_READ ? CardRead::NoCard : CardRead::Damaged;
    }
    uint16_t crc = 0xFFFF;
    for (uint16_t at = 0; at < f.size; at += BLOCK) {
        if (!fat::read(run, runs, at / BLOCK, buf)) {
            fail(CardState::NoCard);
            return CardRead::NoCard;
        }
        const uint16_t size = f.size - at < BLOCK ? f.size - at : BLOCK;
        crc = crc16(crc, buf, size);
        take((const char *)buf, size, ctx);
    }
    fingerprint = crc ? crc : 1;
    return CardRead::Ok;
}

struct NameWanted {
    char *out;
    uint8_t size;
    bool found; // the first block has been searched
};

static void takeName(const char *text, uint16_t size, void *ctx) {
    NameWanted &name = *(NameWanted *)ctx;
    if (!name.found) {
        name.found = true;
        findName(text, text + size, name.out, name.size);
    }
}

bool cardLevelName(uint8_t index, char *out, uint8_t size) {
    out[0] = 0;
    NameWanted name = {out, size, false};
    const CardRead read = cardReadLevel(index, takeName, &name);
    if (read != CardRead::TooLong) {
        return read == CardRead::Ok;
    }
    // It cannot be played, but the list still names it.
    uint8_t *buf = gfx_chunkScratch();
    fat::Run run[MAX_RUNS];
    const int8_t runs = findRuns(levels[index].file, run);
    if (runs <= 0) {
        return false;
    }
    if (!fat::read(run, runs, 0, buf)) {
        fail(CardState::NoCard);
        return false;
    }
    takeName((const char *)buf, BLOCK, &name);
    return true;
}
