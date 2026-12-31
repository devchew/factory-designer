# Factory Designer

A game for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD).
It grew out of a Diamond Mine clone and is being turned into a game of factory challenges: see [PLAN.md](PLAN.md), and [NOTES.md](NOTES.md) for what is still open.
The levels are text files on the SD card: a new one can be played without building the game again.

## How to play

Each level gives a map, the machines you may use and an order. Design a factory while the time stands still, start it, and
get rated: up to three stars for how fast it fills the order, and up to three coins for how little it costs.

Drills mine the ore under them (coal, iron, copper, silver, diamonds), belts carry it to a ramp of the loading bay at
the top. A smelter turns ore into bars, silver must go through a crusher first, and a splitter shares one belt out to its
left and right. A roller turns copper bars into wire. An assembler makes a motor from an iron bar and wire, a circuit from a
silver bar and wire, and a robot from a circuit and a motor; a jeweller makes a ring from a silver bar and a diamond. These two
take items from the back and both sides. An item a machine has no use for blocks its belt.

The bay takes everything it gets; what is not ordered, or is over the order, vanishes. Nothing can be built
on rocks. The map scrolls both ways, up to the fence around it.

Machines have a price and there is no limit on how many you build. The cost is what stands when the order is complete:
taking a machine down gives its full price back. While the factory runs you can only watch it. Stopping it empties the
belts and machines and sets the clock to zero; the factory stays. The clock counts the game's time, so running at x2 or x4
does not change the rating, and the same factory always takes the same time.

The game starts on a title screen, with a small factory at work behind it. START lists the levels on the SD card. Opening
one shows its briefing, then you build. The recipe book (SELECT in the briefing, or *Recipes* in the menu) shows which machine
makes each item and from what: A opens an ingredient's own page, down to the raw ore, and B goes back. A level file with a mistake stays in the list, and opening it tells the line and what
is wrong. When the order is complete: A opens the next level, B goes back to improve the factory, SELECT lists the levels.

The game saves by itself, in the console's flash: the settings, the best stars and coins of the last 18 levels completed, and
one factory. It does so when the factory starts, when an order is complete, on leaving a level or closing the menu, and once a
minute, so switching off while building loses a minute at most. The list of levels shows the ratings, and an icon on the level
the saved factory is in. The first machine built in another level asks before it takes that factory's place. A level whose
file has been changed counts as a new one: it has no rating and does not get its old factory back.

| Button | Building | Running | In the menu / a message |
|---|---|---|---|
| D-pad | move the cursor (held, it moves on by itself, faster and faster) | scroll the map | pick an option |
| A | place the machine, or remove with *Remove* picked | | pick / OK |
| hold A + D-pad | lay a line of belts, each pointing the way you go, or remove along the way | | |
| B | rotate the machine under the cursor; on an empty cell, the next machine | next speed: x1, x2, x4 | close |
| hold B + left / right | scroll through the machines | | |
| SELECT | start the factory | stop it | |
| START | open the menu: *Resume*, *Recipes*, *Briefing*, *Clear factory* (A twice), *Levels*, *Alt mode*, *Swap A/B*, *Sound*, *Music* | the same; the factory waits | close the menu |

*Swap A/B* turns A and B round everywhere: B places and picks, A rotates and closes.

*Sound* turns all sound on or off; *Music* only the tune in the background.

*Alt mode* shows what the machines are doing: a green bar along the bottom of a
drill or a machine that makes something for the item in the works, and a red dot in the corner of one whose output is stuck
(nowhere to put its item).

The game code is in `FactoryDesigner/src/`: `level/` (what a level asks for, the reader of the level files, the SD card), `game/` (building and running, the clock, deliveries and ratings, saves, items, sounds), `map/` (the map, its view and the fence), `entities/`
(drill, conveyor, splitter, ramp; the machines with recipes share `EntityProcessor`), `gfx/` (packed sprites) and `ui/` (title screen, cursor and bottom bars, messages, menu, result, list of levels, briefing, recipe book).

## Prerequisites

- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH (`brew install arduino-cli` on macOS)
- Python 3, for `scripts/levels.py` (checks and packs the levels in every build) and the tests
- Windows: Git for Windows (Git Bash)
- macOS on Apple Silicon: Rosetta 2. The CHGame RISC-V compiler only ships as an Intel binary for macOS:

  ```bash
  softwareupdate --install-rosetta --agree-to-license
  ```

## Setup (once)

```bash
bash scripts/setup.sh
```

This adds the CHGame board URL, installs the `CHGame:ch32v` core (RISC-V toolchain + CHGame libraries)
and generates the IntelliSense config (see below).

## Build

```bash
bash scripts/build.sh          # compile for Rev1 -> build/FactoryDesigner.ino.bin (.hex/.elf/.chg)
bash scripts/build.sh rev0     # compile for the legacy Rev0 board
bash scripts/test.sh           # tests on the PC: the level files and their reader, the SD card, the recipes, the time a factory takes, the saves
```

The Rev1 build also makes `build/FactoryDesigner.chgame`: the program together with the levels for its SD card.

The scripts build with *USB: Upload only* (no `Serial`, which the game does not use: about 0.6 KB of flash less).
In the Arduino IDE it is a setting in the *Tools* menu.

VS Code: **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) builds. The sprite and scene headers the
build uses are written by the CHGame UI Designer extension when you save (see [Sprites](#sprites)).

## Levels and the SD card

The levels are text files, `levels/*.TXT`; [PLAN.md](PLAN.md#5-level-files) describes the format. On the card they go in a
folder `FACTORY`, so a console needs a FAT16 or FAT32 card (not exFAT) with `levels/*.TXT` copied into `FACTORY/`.
File names are 1 to 8 of `A-Z 0-9 _ -` and `.TXT`; the game lists the first 32 by name.

`python3 scripts/levels.py check` checks them by the game's own rules and names the line of a mistake; a build with a bad
level stops. Another folder can be given: `check FOLDER`, `card OUT.zip FOLDER`. The rules are written twice, in
`FactoryDesigner/src/level/Level.cpp` and `scripts/levels.py`. The tests hold them together: both read `tests/levels/good`,
`tests/levels/bad` (with what is wrong in `bad.txt`) and thousands of files broken at random, and must say the same.
`SMALL`, `WIDE` and `TALL` in `tests/levels/good` are maps for trying out the scrolling.

The emulators get the same files from `scripts/levels.py`: the VS Code one from the `.chgame`, the web one from
`sdcard.zip` beside the page. They add files to the card they keep, and replace them, but the VS Code one never deletes
any: after removing or renaming a level, empty its card.

## VS Code extensions

The workspace recommends these in `.vscode/extensions.json`, so VS Code offers to install them when you open the folder:

| Extension | What for |
|---|---|
| [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator) (`devchew.chgame-emulator`) | runs the game inside VS Code and reloads it after each build ([below](#emulator-vs-code)) |
| [CHGame UI Designer](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-designer) (`devchew.chgame-designer`) | edits the sprites and the UI scenes, and writes their headers ([below](#sprites)) |
| [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) (`ms-vscode.cpptools`) | IntelliSense for the sketch and the CHGame libraries ([below](#intellisense-vs-code)) |

Tasks (*Terminal > Run Task*): *CHGame: Setup*, *CHGame: Build*, *CHGame: Web preview*.

## Sprites

Sprites are `.chgspr` files in `sprites/`, edited in VS Code with the
[CHGame UI Designer](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-designer) extension:
open one and it shows in a pixel editor (pencil, fill, line, rectangles, picker, mirrored drawing, flip, turn,
outline, animation frames with onion skin, `.r4` turns, resizing). Saving a sprite writes the headers in
`FactoryDesigner/src/sprites/`. They are generated: don't edit them. The settings are in `chgame.ini`, under `[sprites]`.

- **CHGame: New Sprite** (or right-click a folder in `sprites/` > *New Sprite*) makes one.
- Sprites directly in `sprites/` go into `sprites.h`, together with the palette.
- Each folder in `sprites/` gets its own header: `sprites/conveyor/*.chgspr` becomes `conveyor.h`.
  Include only the headers you need. A folder header includes `sprites.h` itself.
- The file name gives the C name: `drill.chgspr` becomes `SPR_DRILL`, with `SPR_DRILL_W` and `SPR_DRILL_H`.
  C names must be unique across all folders (a duplicate shows in *Problems*). Rename a sprite with
  **CHGame: Rename Sprite** (or rename the file): the scenes that use it follow.
- *Kind* in the editor: `single`; `r4`, the four turns of a square sprite (`SPR_CONVEYOR[4]`: as drawn, then 90, 180
  and 270 degrees clockwise; draw only one direction); `frames`, an animation (`SPR_CONVEYOR_R[8]` and
  `SPR_CONVEYOR_R_FRAMES`; pick the frame yourself, for example from `chgame.frameCount`, or `entityTicks` for what must stand still with the factory).
- Some directions have no sprite of their own, to save flash: the game draws another one mirrored. Belts to or from the
  left, and the machines but the drill facing left, are the ones for the right; the belt, crusher, roller, assembler and
  jeweller facing down are the ones facing up.
- Draw tiles 16x16, the map grid. Other sizes work too. Index 15 is transparent.
- A PNG from elsewhere: right-click it > **Import PNG as Sprite** (`x.r4.png` and `x.f8.png` give `r4` and 8 frames).
- **CHGame: Regenerate Sprite Headers** writes them all again.

### Palette

The screen shows 16 colours at a time. The palette is `sprites/factory-designer.hex` (`palette=` in `chgame.ini`),
a Lospec `.hex` file (one `RRGGBB` a line). The sprite editor draws with it:

| # | Colour | Use | # | Colour | Use |
|---|---|---|---|---|---|
| 0 | `000000` | black, outlines | 8 | `cc6633` | rust, iron ore |
| 1 | `ffffff` | white, text | 9 | `ffcc22` | gold, arrows |
| 2 | `222233` | dark slate, shadows | 10 | `dd2233` | red |
| 3 | `444455` | stone | 11 | `44aa44` | green |
| 4 | `777788` | grey | 12 | `66eeff` | diamond |
| 5 | `bbbbcc` | light grey, metal | 13 | `2266dd` | blue |
| 6 | `332211` | dark earth | 14 | `113366` | dark blue |
| 7 | `775533` | earth, wood | 15 | `ff00ff` | **transparent**: don't draw with it |

Every channel is `00`, `11` ... `ff`, so the panel's 12-bit colours (RGB444) show each colour exactly.
Keep index 0 black and index 1 white. If you change the palette, keep 16 colours and RGB444 values;
the headers are written again when the file is saved.

### In the code

The headers hold the bitmaps for `gfx_blit()` (4 bpp, 128 bytes for a 16x16 tile); `sprites.h` also holds
the palette, `SPRITE_PALETTE`. It does not apply the palette: the sketch does that in `setup()`.

```cpp
#include "src/sprites/sprites.h"     // from the sketch folder
#include "src/sprites/conveyor.h"    // sprites/conveyor/*.chgspr

pal::init(SPRITE_PALETTE);                                                    // setup()
gfx_blit(SPR_STONE, x, y, SPR_STONE_W, SPR_STONE_H, -1);                      // opaque tile
gfx_blit(SPR_DRILL, x, y, SPR_DRILL_W, SPR_DRILL_H, SPRITE_TRANSPARENT);      // with see-through pixels
gfx_blit(SPR_CONVEYOR[dir], x, y, SPR_CONVEYOR_W, SPR_CONVEYOR_H, -1);        // a .r4 sprite, dir 0..3
```

### Packed tiles

The 16x16 sprites of the map and the machines do not go into flash as they are: `PACK_TILES`
(`src/gfx/SpritePack.h`) packs them while compiling, and `drawTile` draws them. A pack keeps every different row of
pixels once (8 bytes) and 16 row numbers a frame, about half of the plain bitmaps, with nothing lost. So what a sprite
costs is its *new* rows: animate only a part of it, keep the rest the same from frame to frame, and draw facing left
(and down) as the mirror image. Nothing changes in the editor. A pack holds at most 256 different rows.

Buttons and icons are drawn with `drawButton` and `drawIcon` (`src/ui/Pictures.h`). Don't include `ui.h` or `icons.h`
in other files: each `.cpp` that does gets its own copy of the bitmaps.

## Adding a machine

A machine that turns one or two kinds of item into another one needs no code of its own, only entries in tables:

1. `Entity.h`: `ENTITY_*` (add it at the end: the saves hold these numbers, up to 15) and `ENTITY_TYPE_COUNT`; `Entity.cpp`: `BEHAVIORS`, `entityName`.
2. `Items.h` / `Items.cpp`: new items, their sprite and name.
3. `EntityProcessor.cpp`: `RECIPES`, `processTime`, its pack and `SpriteSheet`, and its `EntityBehavior`:
   `PROCESSOR_IO_ONE` for one item, in at the back; `PROCESSOR_IO_TWO` for two, in at the back and both sides.
   A machine with two kinds takes one of each and starts when it has both. The recipe book follows `RECIPES`; the compiler checks
   that each item has one recipe or is an ore, and that `RECIPE_DEPTH` is right.
4. `Pictures.cpp`: its icon.
5. The names in the level files: `ITEM_KEYS`, `MACHINE_KEYS` and `PRICES` in `Level.cpp`, `ITEMS` and `MACHINES` in
   `scripts/levels.py`, and the tables in `tests/level/run.py`.

It costs about 1 KB of flash with its sprites, and a few bytes of RAM: `Entity` is the same 8 bytes for every type.

## Sound and music

`FactoryDesigner/src/audio/AtmSynth.cpp` is a port of [ATMlib](https://github.com/Team-ARG-Museum/ATMlib) (BSD-3, `LICENSE.ATMlib`
beside it): a pulse, a square, a triangle and a noise voice, mixed in software, plus a voice for the sound effects.
It takes the buzzer's timer and TIM3, so don't use the library's `audio::sfx()` or `audio::music()` with it.

- The music is written in `scripts/song.py`; `python3 scripts/song.py` turns it into `src/audio/song.h`.
- A song from an ATMlib (version 1) tracker plays too: set `ATM_ALL_COMMANDS` to 1 in `AtmSynth.h` (about 550 B of flash).
- The effects are step lists in `src/game/Sounds.cpp`.

## UI scenes

Screens, menus and overlays are `.chgscr` files in `scenes/`, edited with the same extension. You place sprites,
text and shapes (pixels, lines, rectangles, rounded rectangles, circles, ellipses, dithered areas) on the 128x128
screen, and it writes the drawing function: plain `gfx_*` calls. **CHGame: New Scene** makes one.

- Saving a scene writes `FactoryDesigner/src/ui/scenes/<name>.h` (`[scenes]` in `chgame.ini`).
- Undo / redo, save and git work as with any file; *Reopen Editor With… > Text Editor* shows the JSON.
- **Selecting**: drag over empty space to select several elements, Shift+click to add or remove one, Ctrl+A for all.
  Move, align, recolour, cut, copy and paste them together.
- **Sprites** are the project's `.chgspr`; ✎ on one opens it in the sprite editor, and the scene follows its changes.
- **Fonts** are the GFXfont fonts of the installed CHGfx library, plus the built-in 5x7.
  The preview draws pixels as CHGfx does, so the screen in the editor matches the device.
- **Background**: an image, such as an emulator screenshot, or another scene to draw under this one. Use it to design
  a bar or a menu over the game screen. The background never goes into the code.
- **Parameters**: set *from param* on a text to make it a `const char *` argument of the function (the text is only the
  preview), or on an animated or `.r4` sprite to pick its frame with an `int` argument. *offset* adds `int ox, int oy`,
  so you can draw the scene anywhere.

```cpp
#include "src/ui/scenes/bottom_bar.h"   // from the sketch folder
drawBar(tileName, entityName);          // in the draw part of loop()
```

The function expects the scene's default font to be set (`setup()` sets `CHGfx_Tiny3x5`). Text in another font
switches the font and then switches back.

## Emulator (VS Code)

The game runs in the [CHGame Emulator](https://marketplace.visualstudio.com/items?itemName=devchew.chgame-emulator)
extension for VS Code (`devchew.chgame-emulator`, recommended by the workspace in `.vscode/extensions.json`).
It is configured in `chgame.ini` (`[emulator]`): it runs `build/FactoryDesigner.chgame` on the Rev1 board and reloads it after
every build, so just press **Ctrl+Shift+B** / **Cmd+Shift+B** and watch it restart.

## IntelliSense (VS Code)

With the C/C++ extension (`ms-vscode.cpptools`), `scripts/setup.sh` generates `.vscode/c_cpp_properties.json`
from the compilation database of arduino-cli: the CHGame core, its libraries, the defines and the RISC-V
compiler, so completion and go-to-definition work in `FactoryDesigner.ino`. The file holds paths of your machine and
is not committed. Re-run it after updating the core, adding a library or switching boards:

```bash
bash scripts/intellisense.sh       # or rev0
```

## Web version (GitHub Pages)

Every push to `master` builds the game and deploys it with the
[web build of CHGame Emulator](https://github.com/joyrider3774/chgame_emulator) to GitHub Pages
(`.github/workflows/page.yml`). In the repository settings, set *Pages > Source* to *GitHub Actions*.

To preview it locally:

```bash
bash scripts/web.sh --serve    # build, assemble _site/, serve on http://127.0.0.1:8000/
bash scripts/web.sh --no-build # assemble _site/ from the last build
```

To flash a real device, open `FactoryDesigner/FactoryDesigner.ino` in Arduino IDE, pick *CHGame Boards > CHGame Rev1*
and press Upload.

## Emulator controls (web version)

| Console | Keyboard |
|---|---|
| D-pad | Arrows / WASD |
| A / B | X or Space / Z |
| START / SELECT | Enter / Right Shift or Backspace |

F2 reset, P pause, hold Tab to fast-forward, F10 screenshot, F11 fullscreen.
