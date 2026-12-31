#pragma once
// Stands in for CHGfx on a PC: the scratch buffer the saves are built in.
#include <stdint.h>
inline uint8_t *gfx_chunkScratch() {
    alignas(4) static uint8_t buf[1024];
    return buf;
}
