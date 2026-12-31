#pragma once
// Stands in for CHGfx on a PC: only the scratch buffer the card is read into.
#include <stdint.h>
inline uint8_t *gfx_chunkScratch() {
    alignas(4) static uint8_t buf[1024];
    return buf;
}
