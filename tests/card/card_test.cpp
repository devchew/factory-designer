// Card.cpp with CHSd's real FAT code on a PC. The card is an image file; N: only N reads work, then it is gone.
//   card_test IMAGE|none [N]   prints "FILE|name|bytes checksum fingerprint" for each level, then the state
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

static void add(const char *text, uint16_t size, void *ctx) {
    uint32_t *sum = (uint32_t *)ctx;
    sum[0] += size;
    while (size--) {
        sum[1] = sum[1] * 31 + (uint8_t)*text++;
    }
}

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
        char file[LEVEL_FILE_CHARS + 1], name[18 + 1];
        cardLevelFile(i, file);
        bool ok = cardLevelName(i, name, sizeof(name));
        if (cardState() == CardState::NoCard) {
            break;
        }
        const uint16_t listed = cardFingerprint(); // as the list of levels sees it
        uint32_t sum[2] = {0, 0};
        const CardRead read = cardReadLevel(i, add, sum);
        if (cardState() != CardState::NoCard && listed != cardFingerprint()) {
            puts("the list has another fingerprint");
        }
        if (cardState() == CardState::NoCard) {
            if (read != CardRead::NoCard) {
                puts("the read did not say so");
            }
            break;
        }
        static const char *const READS[] = {"", "NoCard", "TooLong", "Damaged"};
        printf("%s|%s|", file, ok ? name : "!");
        if (read == CardRead::Ok) {
            printf("%u %u %u\n", (unsigned)sum[0], (unsigned)sum[1], cardFingerprint());
        } else {
            puts(READS[(int)read]);
        }
    }
    printf("%s %d\n", STATES[(int)cardState()], cardLevelCount());
}
