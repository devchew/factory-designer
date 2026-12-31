#pragma once
// Stands in for CHGame and CHGfx on a PC, for the machines and the game's rules: nothing is drawn, no button is pressed.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <chgame/Save.h> // the library's own: its simulator keeps the pages of flash in memory

#define A_BUTTON 1
#define B_BUTTON 2

inline void gfx_blit(const uint8_t *, int, int, int, int, int) {}
inline void gfx_fillRect(int, int, int, int, uint8_t) {}
inline void gfx_dither(int, int, int, int, uint8_t, uint8_t) {}
inline void gfx_hline(int, int, int, uint8_t) {}
inline void gfx_vline(int, int, int, uint8_t) {}
inline void gfx_setClip(int, int, int, int) {}
inline void gfx_resetClip() {}
