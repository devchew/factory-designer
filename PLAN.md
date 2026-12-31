# Factory Designer: plan

A factory puzzle game for the CHGame handheld, grown out of the Diamond Mine clone in this repository.
Each level gives a map, a list of allowed machines and an order. Design a factory, start it, and get rated on how
fast it delivers and how little it costs.

## 1. Decisions

| Topic | Decision |
|---|---|
| Goal | Deliver 1-3 kinds of item in given amounts |
| Machines | Each level lists the allowed ones; no limit on how many; each has a price |
| Ratings | 0-3 stars for time and, separately, 0-3 coins for cost; the best of each is kept, also from different runs |
| Cost | The sum of the prices of what stands when the order is complete; removing gives the full price back |
| Phases | Build with time stopped, then run. While it runs you can only watch, scroll and stop |
| Stop | Back to building: belts and machines emptied, clock and deliveries at zero, the factory stays |
| Speed | x1 / x2 / x4 while running; the clock counts game time, so ratings do not change |
| Losing | Not possible |
| Levels | Text files on the SD card, all open from the start; players can add their own. The card is required |
| Map | Size set by the level; scrolls both ways; a fence around it |
| Terrain | Ore and rock (permanent). Water is reserved in the format and comes later |
| Loading bay | 6 cells wide (was 8), 3 ramps, at the top; its column is set by the level |
| Ramps | Take everything; items not ordered, or over the order, vanish |
| Belts | One speed |
| Recipe book | A grid of item icons; each item shows its machine and ingredients, and the ingredients open in turn |
| Removed | Story, contracts, money, shop, stock, land for sale, dynamite, belt upgrades |
| Language | Game, README and code comments in English; level texts are up to their author (ASCII only) |

## 2. Hardware limits

| | Limit | Now | Expected at the end (estimate) |
|---|---|---|---|
| Flash | 50,432 B (keeps both save pages) | 47,264 B | about 47 KB |
| Static RAM | 18,416 B | 16,780 B | about 17 KB |
| Save record | 244 B, one record | 240 B | 240 B |

- Stage 9 needs no flash: the editor is a web page.
- The card library `CHSd` **only reads**, so ratings and the factory stay in the console's flash.
- Every PR states flash and RAM from the build output.

## 3. Playing

Title → level list → briefing → build ⇄ run → result → next level / improve / list.

- **Level list:** a scrolling list in the style of the old shop, with stars and coins on the right. Ordered by file name.
- **Briefing:** the level's text and its order.
- **Result:** time, cost, ratings and the next thresholds to beat; then *Next level*, *Improve*, *Levels*.
- **No card:** a screen that says what is wrong (no card, exFAT: format as FAT32, no `FACTORY` folder, no levels) and
  a button to try again.

### Controls

| Button | Building | Running |
|---|---|---|
| D-pad | move the cursor, the map follows | scroll the map |
| A | place the machine, or remove with REM picked | |
| hold A + D-pad | lay a line of belts, or remove along the way | |
| B on a machine | rotate it | next speed |
| B on an empty cell | next machine | next speed |
| hold B + left / right | scroll through the machines | |
| SELECT | start the factory | stop it |
| START | menu | menu (pauses) |

B acts when it is **released** and only if the D-pad was not used, so scrolling machines never rotates one. While B is
held the cursor stays. *Swap A/B* stays in the menu.

Menu: *Resume*, *Recipes*, *Briefing*, *Clear factory* (asks), *Levels*, *Alt mode*, *Swap A/B*, *Sound*, *Music*.

### Screen

```
+--------------------------------+
|                                |
|   map: 8 x 6 cells, no top bar |
|                                |
+--------------------------------+
| <[icon]> Assembler | (i)10 (i)5   |   18 px, building: the picked machine and its price;
|          $120      | $245         |   the order, the factory's cost
+--------------------------------+
| (A) Place  (B) Rotate (SEL) Start |      12 px: button hints
+--------------------------------+

+--------------------------------+
| (i)3/10    (i)0/5              |   running: what is in, over the whole width,
| $245       0:42       x2       |   the cost, the clock, the speed
+--------------------------------+
| (B) Speed  (STA) Menu (SEL) Stop |
+--------------------------------+
```

Only the picked machine is shown. The list holds the level's machines, then REM. Orders use the 8x8 item icons, so three fit: by
their amounts alone while building, when nothing is in yet, and as 999/999 while running, when nothing can be picked.

### Recipe book

A window over the game, opened from the menu or the briefing; the game is paused behind it.

```
+--------------------------+     +--------------------------+
| Recipes                  |     | Motor                    |
|  (coal)(iron)(copp)(silv)|  A  |  [Assembler]             |
|  (diam)(crsh)(ibar)(cbar)| --> |                          |
|  (sbar)(wire)[MOTR](circ)|     |  >(i) Iron bar           |
|  (ring)(robo)            |     |   (i) Wire               |
| Motor                    |     |                          |
| (A) Show      (B) Close  |     | (A) Show       (B) Back  |
+--------------------------+     +--------------------------+
```

- **Grid:** every item by its icon, the name of the picked one below. It opens on the first item ordered.
- **Item page:** the item, the machine that makes it, and its one or two ingredients. Pick an ingredient and press A for
  its own page, down to the raw ore: Motor → Wire → Copper bar → Copper ore → *Drill on copper ore*.
- B goes back one page at a time, then to the grid, then closes.
- A machine the level does not allow is greyed, with *not in this level*.
- The pages are made from `RECIPES` and `mapTileOre`, the tables the machines run on, so they cannot disagree with the game.
  This needs each item to have exactly one recipe, checked while compiling.

## 4. Items and machines

| Machine | Makes | Price |
|---|---|---|
| Belt | | $3 |
| Splitter | shares one belt left and right | $20 |
| Drill | the ore under it | $25 |
| Smelter | iron ore → iron bar, copper ore → copper bar, crushed silver → silver bar | $60 |
| Crusher | silver ore → crushed silver | $80 |
| **Roller** (new) | copper bar → wire | $70 |
| **Assembler** (new) | iron bar + wire → motor; silver bar + wire → circuit; circuit + motor → robot | $120 |
| **Jeweller** (new) | silver bar + diamond → ring | $150 |

- New items: wire, motor, circuit, ring, robot. Coal is only ever ordered.
- At most two ingredients. `EntityProcessor` already does this (`RECIPES`, `PROCESSOR_IO_TWO`): the new machines are table
  entries and sprites, not new logic.
- A level can override any price.

## 5. Level files

One file a level, `FACTORY/*.TXT` on a FAT16/FAT32 card, 8.3 names, plain ASCII, LF or CRLF, at most 2 KB.
The game shows the first 32 by name.

```
; FACTORY/03.TXT
name  Copper wire
text  Roll copper bars into wire.
need  wire 10
need  iron_bar 5
use   belt drill smelter roller
time  90 120 180      ; seconds for 3, 2, 1 stars
cost  300 400 600     ; $ for 3, 2, 1 coins
price belt 5          ; optional
map
..BBBBBB..
..BBBRRR..
..........
.p....s...
....i.....
.p..i..s..
```

| Key | Rules |
|---|---|
| `name` | required, up to 18 characters |
| `text` | optional, up to 95 characters; the game wraps it between words and it must fit in 5 lines of 19 |
| `need` | 1 to 3 lines: item, amount 1-999; each item once |
| `use` | required: machines, in the order of the bar |
| `time`, `cost` | required: three rising numbers, 1-60000. Above the third: 0 stars or coins, the level still counts as done |
| `price` | optional, any number of lines: machine, price 0-999 |
| `map` | last; every row the same width |

- **Map:** `.` earth, `c` coal, `i` iron, `p` copper, `v` silver, `d` diamonds, `s` rock, `w` water (reserved: an error for now),
  `B` bay, `R` ramp. The bay is exactly `BBBBBB` over `BBBRRR` in the top two rows, in any column.
- **Size:** at least 8x6, no side over 32, at most 240 cells with the bay.
- **Items:** `coal iron_ore copper_ore silver_ore diamond crushed_silver iron_bar copper_bar silver_bar wire motor circuit ring robot`
- **Machines:** `belt splitter drill smelter crusher roller assembler jeweller`
- `;` starts a comment. Unknown keys are errors, and so is a key given twice, but for `need` and `price`. Blank lines and
  blanks around a line do not matter. A line has at most 120 characters, without its comment.
- A bad file stays in the list; opening it shows the line number and what is wrong. A missing key is reported at the `map`
  line; a missing map, or too few rows, at the last line with something on it.

## 6. Architecture

| Area | Change |
|---|---|
| `src/level/` (new) | `Level.h/.cpp`: the current level and the text parser, fed a block at a time, with no Arduino code so it also builds on a PC. `Card.h/.cpp`: scan, sort, read blocks, reasons for failure |
| `src/map/` | Width and height from the level; one array of 240 cells; `mapScrollX` / `mapScreenX` beside the vertical ones; `scrollToRow` becomes `scrollToCell`. The fence is a ring one cell wide outside the map, drawn as the locked land is now (dithered earth, dashed gold line), without the sign, on all four sides |
| `src/entities/` | One machine a cell, in the order of the map: no `entitiesMap`, and what a factory does depends only on its layout, not on the order it was built in; every `x * GRID_SIZE` goes through `mapScreenX`; draw only what is on screen in both directions; a reset that empties all machines |
| `src/game/` | `Game` becomes the level's state: phase, clock, deliveries, cost, ratings. `gameDeliver` counts instead of paying |
| `src/ui/` | New: level list, briefing, result, recipe book (`Recipes.h/.cpp`; `EntityProcessor` gets a lookup of a recipe by what it makes). Rebuilt: bottom bars, menu, input. `Shop` goes; its row drawing becomes the list |
| `src/ui/Title.cpp` | New name, the scene behind it fitted to the narrower bay |

- **Card access** only between `gfx_wait()` and the next flush, with `gfx_chunkScratch()` as the buffer (the screen shares
  the bus). Only on the list and when a level opens, never while playing.
- **Clock:** counts `updateEntities` calls, 60 a second. x2 and x4 call it 2 or 4 times a frame; drawing stays at 30 a second.
- **Determinism:** the same factory must always give the same time. Nothing in the simulation may depend on
  `frameCount`, scrolling or speed.

### Save (at most 244 B)

| Part | Bytes |
|---|---|
| Settings, reserved, the level's fingerprint, cursor | 6 |
| Factory: 240 cells of 6 bits (type, direction) | 180 |
| Ratings of 18 levels: fingerprint (2), stars and coins (1) | 54 |

- The fingerprint is a CRC-16 of the whole file: any change to a level starts its rating anew.
- With 18 rated levels the one completed the longest ago makes room.
- One factory is kept. Placing the first machine in another level replaces it, after a question.
- Saved on start, on leaving a level, on a result, on closing the menu, and once a minute; written only if it differs from the
  last save, the cursor aside.
- The magic stays `FACT`; `SAVE_VERSION` goes up.

## 7. Tools

- `levels/*.TXT`: the official levels, as they go on the card.
- `scripts/levels.py`: checks every level, then packs `sdcard.zip` (web) and a `.chgame` cart with the program and its card files (VS Code).
- **Web:** `scripts/web.sh` puts `sdcard.zip` beside the page; the emulator fills its card from it.
- **VS Code:** `rom_path` in `chgame.ini` points at the cart.
- `tests/factories/NN-FAST.TXT`, `NN-CHEAP.TXT`: factories that get three stars and three coins; `scripts/test.sh` runs them.
- `scripts/test.sh`: builds the parser on the PC and runs it on `tests/levels/good` and `tests/levels/bad`. The Python checker
  and the browser editor run on the same files, so all three agree.
- **Level editor** (`web/editor/`): one static page, published with the game. Paint the map, fill in the rest, see errors,
  open and save `.TXT`.

## 8. Stages

One branch and one PR each. Every stage builds, runs and can be played.

- [x] **1. New name.** Sketch and folder `FactoryDesigner/FactoryDesigner.ino`, scripts, `.vscode/tasks.json`, `chgame.ini`, workflow,
  palette file, README, title screen, web page.
  *Done when:* the build, the web page and the VS Code emulator work under the new name.
- [x] **2. Card trial.** `CHSd` in the build, a plain screen listing `FACTORY/*.TXT` and why it cannot, the web card and the VS Code cart.
  *Done when:* both emulators list the files, and a missing card, an exFAT card and a missing folder each show their message.
  *Result:* the web emulator lists them from `sdcard.zip` and from the cart. No card and exFAT are tested on the PC only
  (`scripts/test.sh`): the web emulator always has a FAT card in. Flash 43,096 B, RAM 16,292 B.
- [x] **3. New map.** Any size, scrolling both ways, fence, 6-cell bay, cursor and drawing in both directions. Story, contracts, shop,
  land and dynamite go. One level built into the code for now; saving is off until stage 6.
  *Done when:* 8x6, 24x10 and 10x24 maps scroll to the fence on every side with nothing drawn outside the map area.
  *Result:* checked in the web emulator, also in mid-scroll (`Builtin.h` has the three maps). A sandbox until stage 4: machines
  are free, the controls and the hotbar are the old ones. The save code is gone from the sources; stage 6 can take its packing
  of cells from `git show 921a2cb:FactoryDesigner/src/game/SaveGame.cpp`. Flash 34,424 B, RAM 16,316 B.
- [x] **4. Build and run.** Phases, orders, clock, cost, speeds, new controls, bottom bars, menu, result screen.
  *Done when:* the same factory gives the same time at x1, x2 and x4, and after a stop and a restart. A full 240-cell map keeps up at x4;
  if not, the top speed drops to what does.
  *Result:* `tests/sim` runs the real machines on the PC: the same time at every speed, with the speed changed on the way, after a
  stop at any moment, and built in another order. The web emulator, whose timing is measured on a real console, shows a full 24x10 map
  at x4 at 60 updates a second, with its belts moving or all jammed. A made-up worst case, with a quarter of the map jammed splitters
  and a quarter smelters with belts against their sides, gets 56 (x3.7), so x4 stays. Ratings are shown but not kept until stage 6; the
  result offers only *Improve* and the menu has no *Recipes*, *Briefing* or *Levels* until their stages. The star and the coin
  are first drafts. Flash 36,716 B, RAM 16,276 B.
- [x] **5. Levels from the card.** Parser, tests, checker, level list, briefing, error messages. The built-in level goes.
  *Done when:* a new file on the card can be played without a rebuild, and every bad test file names the right line.
  *Result:* played in the web emulator from the card: list, briefing, result, next level; 4 bad files show their line and
  mistake. 64 bad files and 3000 broken at random get the same answer from the game's reader and `scripts/levels.py`. `tests/sim`
  takes its level from a file and its time has not changed. The list has no stars and coins until stage 6, and leaving a level
  loses its factory (the menu asks first). Flash 41,032 B, RAM 16,456 B.
- [x] **6. Saving.** Settings, factory, ratings.
  *Done when:* after a restart the factory and ratings are back; a changed level file has no rating and does not load the old factory.
  *Result:* seen in the web emulator with the browser closed in between, also for the settings, the save made by itself within a
  minute and the question before another level's factory is given up. `tests/save` runs the saves on the PC with the library's
  own `Save.cpp`: full maps of six shapes, 18 ratings and the one that drops out. The list shows the stars and coins, and an icon
  on the level the saved factory is in. *Levels* in the menu no longer asks. Flash 43,288 B, RAM 16,748 B.
- [x] **7. New machines and the recipe book.** Roller, assembler, jeweller, five items, icons. First drafts of all sprites as `.chgspr`, to be
  touched up in the UI Designer.
  *Done when:* every recipe works from every side and mixed belts do not break a machine;
  from the robot, the recipe book leads to every raw ore under it and back.
  *Result:* `tests/sim/recipe_test.cpp` runs the 9 recipes on the PC, turned every way, with the items from every pair of sides or in
  turn on one belt, and with all 14 items at random on every belt: nothing is lost, and a machine only takes what it can use. In
  the web emulator motors and rings were made and delivered, and the book was gone through from the robot to copper ore and back.
  Facing down is facing up mirrored, as with the crusher, so there is no third drawing. No level uses the new machines until
  stage 8; `tests/levels/good/NEW.TXT` has them all. Flash 47,264 B, RAM 16,780 B.
- [x] **8. First levels.** The six below, thresholds set from real play, README rewritten.
  *Done when:* each can be finished and three stars and three coins are both possible.
  *Result:* `tests/factories` has a fast and a cheap factory for each level, and `scripts/test.sh` runs them: the fast ones get three
  stars and one coin, the cheap ones three coins and one or two stars. All twelve were also built by key presses in the web
  emulator, with the same times and costs. The limits leave a little room over these; no person has played the levels yet. The
  prices and times of the new machines stay. The first machine placed now faces up, to the ramps. Flash 47,264 B, RAM 16,780 B.
- [x] **9. Level editor.** *Done when:* a level made in the browser passes the checker and plays from the card.
  *Result:* a level made with mouse and keys in a headless Chrome was saved and passed `levels.py check`; another was put on the web
  emulator's card with *Play it* and played to three stars. The editor's reader gives the same answers as the game's on the 13 good, 64
  bad and 3000 random files. It works on the text of the file, so comments stay. The program is the same as after stage 8.

### First levels

| # | Name | Order | Teaches |
|---|---|---|---|
| 1 | First coal | coal | drill, belts, start |
| 2 | Iron bars | iron bars | smelter, speed against cost |
| 3 | Around the rocks | coal, iron bars | rocks, two lines, three ramps |
| 4 | Silver | silver bars | crusher, a map wider than the screen |
| 5 | Motors | motors | roller, assembler, two ingredients |
| 6 | Grand order | rings, robots | jeweller, splitter, everything, a large map |

### Sprites to draw

- Roller, assembler, jeweller: 16x16, up / right with 2 idle and 2 working frames; down and left are mirrored. First drafts are in.
- Items 8x8: wire, motor, circuit, ring, robot. Icons 8x8: the three machines. First drafts are in.
- UI: a star and a coin, full and empty.

Drawn from scratch in the present style. The licence of the pack in `Assets/` forbids redistributing its art on its own.

## 9. Risks

| Risk | What we do |
|---|---|
| `CHSd` has, by its README, never read a real card, and there is no console to test on | Trial in stage 2, in emulators only. Reading on real hardware stays **unverified** until someone runs it |
| The VS Code emulator may not take card files from a cart | The same emulator core does so on the web page (stage 2). It never deletes old files from its card |
| The task that copies the game to rpiconsole sends only the `.chg`, without the levels | Done: it sends the `.chgame`, which the console's list of formats has. **Not tried** on it yet |
| x4 on a full map may be too slow | Measured in stage 4 in the emulator: it keeps up. To be tried on hardware when possible |
| Flash or RAM runs out | Numbers in every PR; first to go: `robot`, then the title scene |
| Best cost and best time can come from different factories | Intended: two separate challenges |

## 10. Later

Water (blocks machines, belts may cross it), underground belts, crossings, sorters, a fast belt as a machine, level packs in
folders, more levels.
