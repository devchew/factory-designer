// Card.cpp with CHSd's real FAT code on a PC. The card is an image file; N: only N reads work, then it is gone.
//   card_test IMAGE|none [N]   prints the state, then "FILE|name" for each level
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SdSpi.h>
#include "../../FactoryDesigner/src/level/Card.h"

static FILE *image = nullptr;
static long readsLeft = -1; // -1: no end

namespace sd {
bool init() { return image != nullptr; }
bool read(uint32_t lba, uint8_t *dst) {
    if (readsLeft == 0) {
        memset(dst, 0xA5, 512);
        return false;
    }
    if (readsLeft > 0) {
        readsLeft--;
    }
    return !fseek(image, (long)lba * 512, SEEK_SET) && fread(dst, 512, 1, image) == 1;
}
} // namespace sd

int main(int argc, char **argv) {
    static const char *const STATES[] = {"Ok", "NoCard", "ExFat", "Unreadable", "NoFolder", "NoLevels"};
    if (strcmp(argv[1], "none")) {
        image = fopen(argv[1], "rb");
        if (!image) {
            return 2;
        }
    }
    if (argc > 2) {
        readsLeft = atol(argv[2]);
    }
    cardScan();
    for (uint8_t i = 0; i < cardLevelCount(); i++) {
        char file[LEVEL_FILE_CHARS + 1], name[LEVEL_NAME_CHARS + 1];
        cardLevelFile(i, file);
        bool ok = cardLevelName(i, name);
        if (cardState() == CardState::NoCard) {
            break;
        }
        printf("%s|%s\n", file, ok ? name : "!");
    }
    printf("%s %d\n", STATES[(int)cardState()], cardLevelCount());
}
