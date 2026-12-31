# Factory Designer

A factory puzzle game for the [CHGame](https://github.com/bateske/CHGame) handheld (CH32X035 RISC-V, 128x128 LCD).
Each level gives you a map, some machines and an order. Design a factory, start it, and get rated on how fast it delivers
and how little it costs.

**[Play it in the browser](https://devchew.github.io/factory-designer/)** ([keys](#emulator-controls-web-version)), or [build it](#prerequisites) for the console.
The levels are text files on the SD card, so you can make your own without building the game again: with the **[level editor](https://devchew.github.io/factory-designer/editor/)**
in the browser, or in any [text editor](#levels-and-the-sd-card).

## How to play

1. **Pick a level.** START on the title screen lists the levels on the card. The briefing says what is ordered.
2. **Build.** The time stands still. Put drills on ore and lead belts to the ramps of the loading bay, at the top. Most orders need
   machines in between.
3. **Start the factory** with SELECT. Now you can only watch, at x1, x2 or x4. SELECT stops it: the belts and machines are emptied, the
   factory stays, and you can change it.
4. **Get rated** when the order is complete: up to three stars for the time and up to three coins for the cost. The two seldom
   come from the same factory. The best of each is kept, so go for them one at a time.

Good to know:

- There is no limit on how many machines you build. The cost is what stands when the order is complete: taking a machine down gives
  its full price back.
- The clock counts the game's time. The same factory always takes the same time, at any speed.
- The ramps take everything. What is not ordered, or is over the order, vanishes.
- An item that a machine has no use for blocks its belt.
- Belts can join: one takes items from its back and from both sides.
- Nothing can be built on rocks. The map may be larger than the screen: it scrolls, up to the fence around it.

### Machines

| Machine | Makes | Takes items from | Price | Time |
|---|---|---|---|---|
| Belt | | back and sides | $3 | 2 items a second |
| Splitter | shares one belt out to its left and right | back | $20 | |
| Drill | the ore under it: coal, iron, copper, silver, diamonds | | $25 | 2 s |
| Smelter | iron ore → iron bar, copper ore → copper bar, crushed silver → silver bar | back | $60 | 2.5 s |
| Crusher | silver ore → crushed silver | back | $80 | 2 s |
| Roller | copper bar → wire | back | $70 | 2 s |
| Assembler | iron bar + wire → motor, silver bar + wire → circuit, circuit + motor → robot | back and sides | $120 | 3 s |
| Jeweller | silver bar + diamond → ring | back and sides | $150 | 4 s |

A level can set other prices. The recipe book in the game (SELECT in the briefing, or *Recipes* in the menu) has all this too: A opens
an ingredient's own page, down to the raw ore, and B goes back.

### Levels

| # | Name | Order | What is new |
|---|---|---|---|
| 1 | First coal | 20 coal | drills, belts |
| 2 | Iron bars | 15 iron bars | the smelter |
| 3 | Around the rocks | 15 coal, 10 iron bars | rocks, two orders at once |
| 4 | Silver | 12 silver bars | the crusher, a wide map |
| 5 | Motors | 10 motors | roller and assembler |
| 6 | Grand order | 10 rings, 6 robots | everything, on a large map |

All of them are open from the start. If you are stuck, `tests/factories/` has a fast and a cheap factory for each: spoilers!

### Controls

| Button | Building | Running | In the menu / a message |
|---|---|---|---|
| D-pad | move the cursor (held, it moves on by itself, faster and faster) | scroll the map | pick an option |
| A | place the machine, or remove with *Remove* picked | | pick / OK |
| hold A + D-pad | lay a line of belts, each pointing the way you go, or remove along the way | | |
| B | rotate the machine under the cursor; on an empty cell, the next machine | next speed: x1, x2, x4 | close |
| hold B + left / right | scroll through the machines | | |
| SELECT | start the factory | stop it | |
| START | open the menu | the same; the factory waits | close the menu |

After an order: A opens the next level, B goes back to improve the factory, SELECT lists the levels.

The menu has *Resume*, *Recipes*, *Briefing*, *Clear factory* (A twice), *Levels*, and the settings:

- *Alt mode* shows what the machines are doing: a green bar along the bottom for the item in the works, and a red dot in the corner of
  one whose output is stuck.
- *Swap A/B* turns A and B round everywhere: B places and picks, A rotates and closes.
- *Sound* turns all sound on or off; *Music* only the tune in the background.

### Saving

The game saves by itself, in the console's flash: the settings, the best stars and coins of the last 18 levels completed, and
**one** factory. It does so when the factory starts, when an order is complete, on leaving a level or closing the menu, and once a
minute. The list of levels shows the ratings, and an icon on the level the saved factory is in. The first machine built in another
level asks before it takes that factory's place. A level whose file has been changed counts as a new one.

## Level editor

[The editor](https://devchew.github.io/factory-designer/editor/) is a web page. Paint the map, fill in the rest, and it says at once whether the
level is right, by the game's own rules, or which line is wrong. It also warns when an order can never be complete: no such ore on
the map, or a machine that is not allowed.

- **Play it** starts the game in the web emulator with your level on its card; it is in the list by its file name.
- **Save file** gives the `.TXT` for the SD card of a console. **Open** takes one, also dropped on the page, and *Game's levels* has the six
  of the game to start from.
- The file is shown as it will be, and can be written in directly. The editor keeps your comments.
- Keys: 1-8 pick what to paint, Ctrl+Z and Ctrl+Shift+Z undo and redo, Ctrl+S saves. On the map the arrows move and Space paints.
- The last level is kept in the browser, but save the ones you care about: the emulator's card in the browser is emptied and filled anew
  after each update of the game.

It is `web/editor/`; `bash scripts/web.sh --serve` serves it at `http://127.0.0.1:8000/editor/`.

## Levels and the SD card

A console needs a FAT16 or FAT32 card (not exFAT) with the files of `levels/` in a folder `FACTORY`. File names are 1 to 8 of
`A-Z 0-9 _ -` and `.TXT`; the game lists the first 32 by name.

A level is a text file, such as this one:

```
name  First coal
text  Put a drill on coal and lead a belt up to an orange ramp. More drills are faster.
need  coal 20            ; up to three of these
use   belt drill         ; the machines allowed
time  20 30 45           ; seconds for 3, 2 and 1 stars
cost  32 70 110          ; $ for 3, 2 and 1 coins
map
.BBBBBB.
.BBBRRR.
........
.....c..
.c......
...c....
```

On the map `.` is earth, `s` rock, `c` coal, `i` iron, `p` copper, `v` silver and `d` diamonds; `BBBBBB` over `BBBRRR` is the loading bay
with its three ramps, always in the top two rows. [PLAN.md](PLAN.md#5-level-files) has all the rules and names. A file with a mistake stays in the
list, and opening it tells the line and what is wrong.

`python3 scripts/levels.py check` checks the levels by the game's own rules; a build with a bad level stops. Another
folder can be given: `check FOLDER`, `card OUT.zip FOLDER`.

The emulators get the same files from `scripts/levels.py`: the VS Code one from the `.chgame`, the web one from
`sdcard.zip` beside the page. They add files to the card they keep, and replace them, but the VS Code one never deletes
any: after removing or renaming a level, empty its card.

## Prerequisites

- Arduino IDE 2.x (its bundled `arduino-cli` is used), or `arduino-cli` on PATH (`brew install arduino-cli` on macOS)
- Python 3, for `scripts/levels.py` (checks and packs the levels in every build) and the tests
- Node.js, for the tests of the level editor only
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
bash scripts/test.sh           # tests on the PC: the level files and their reader, the level editor, the SD card, the recipes, the levels won, the saves
```

The Rev1 build also makes `build/FactoryDesigner.chgame`: the program together with the levels for its SD card.

The scripts build with *USB: Upload only* (no `Serial`, which the game does not use: about 0.6 KB of flash less).
In the Arduino IDE it is a setting in the *Tools* menu.

VS Code: **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) builds. The sprite and scene headers the
build uses are written by the CHGame UI Designer extension when you save (see [Sprites](#sprites)).

## The code

What is planned is in [PLAN.md](PLAN.md), what is still open in [NOTES.md](NOTES.md). The game is in `FactoryDesigner/src/`:

| Folder | What |
|---|---|
| `level/` | what a level asks for, the reader of the level files, the SD card |
| `game/` | building and running, the clock, deliveries and ratings, saves, items, sounds |
| `map/` | the map, its view and the fence |
| `entities/` | drill, conveyor, splitter, ramp; the machines with recipes share `EntityProcessor` |
| `ui/` | title screen, cursor and bottom bars, messages, menu, result, list of levels, briefing, recipe book |
| `gfx/`, `audio/` | packed sprites; music and effects |

`scripts/test.sh` runs the real sources on the PC:

- **The level files.** Their rules are written three times, in `src/level/Level.cpp`, `scripts/levels.py` and `web/editor/level.js`. All read `tests/levels/good`,
  `tests/levels/bad` (with what is wrong in `bad.txt`) and thousands of files broken at random, and must say the same.
  `SMALL`, `WIDE` and `TALL` in `tests/levels/good` are maps for trying out the scrolling.
- **The level editor**: what it changes in the text of a level (`tests/editor`), and its recipes against the game's.
- **The levels themselves.** `tests/factories` has two factories for each, drawn in text: `01-FAST.TXT` must get three stars and
  `01-CHEAP.TXT` three coins. A new level needs both, and so do new limits, prices or times. `tests/sim/factory_test.cpp` describes the format.
- **The machines**: every recipe from every side, and the same time for the same factory. **The saves** and **the SD card**, on card images.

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
   `scripts/levels.py`, `ITEMS`, `PRICES` and `RECIPES` in `web/editor/level.js`, and the tables in `tests/level/run.py` and `tests/level/editor_check.js`.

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
[web build of CHGame Emulator](https://github.com/joyrider3774/chgame_emulator) and the level editor to GitHub Pages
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
