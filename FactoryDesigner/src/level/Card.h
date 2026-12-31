#pragma once
#include <stdint.h>

// The levels on the SD card: the text files FACTORY/*.TXT of a FAT16/FAT32 card, read through CHSd (read only).
// Nothing here knows the screen or the game: tests/card builds it on a PC.
//
// The card shares its bus with the screen: call the functions that read it only between gfx_wait() and the next
// flush. They use CHGfx's scratch buffer, which is free just then.

enum class CardState : uint8_t {
    Ok,
    NoCard,     // none in the slot, or it stopped answering
    ExFat,      // cards of 64 GB and more come like that: to be formatted as FAT32
    Unreadable, // no FAT16/FAT32 on it, or a damaged one
    NoFolder,   // no FACTORY folder
    NoLevels,   // nothing in the folder ends in .TXT
};

#define CARD_MAX_LEVELS 32 // more files than that: the first ones by name
#define LEVEL_FILE_CHARS 8 // a file's name, without .TXT

// Wakes the card and lists its levels by file name. Reads the card. Call it again after any failure.
CardState cardScan();
CardState cardState(); // of the last scan; NoCard once a read has failed since
uint8_t cardLevelCount();
// The file's name without .TXT, e.g. "01".
void cardLevelFile(uint8_t index, char out[LEVEL_FILE_CHARS + 1]);
// The level's name, from its `name` line; "" if there is none in the file's first 512 bytes. Cut to `size` - 1
// characters. Reads the card, all of the file for its fingerprint: false if it is gone (cardState is NoCard then), or if
// this file is damaged.
bool cardLevelName(uint8_t index, char *out, uint8_t size);

#define LEVEL_FILE_BYTES 2048 // at most
enum class CardRead : uint8_t {
    Ok,
    NoCard,  // it is gone; cardState says so too
    TooLong, // over LEVEL_FILE_BYTES
    Damaged,
};
// Hands a level file to `take` from its start to its end, up to 512 bytes at a time. Reads the card.
CardRead cardReadLevel(uint8_t index, void (*take)(const char *text, uint16_t size, void *ctx), void *ctx);

// Of the file last read by one of the two above: a CRC-16 of all its bytes, so any change gives another one. Never 0 (1
// stands for it), except for a file that could not be read whole.
uint16_t cardFingerprint();
