# Notes

What came up while building the stages of [PLAN.md](PLAN.md) and is not settled there. Remove what is done.

## After stage 5 (levels from the card)

### Not tried

- **A real console.** The card has been read in the web emulator and, on the PC, from card images only.
- **The emulator panel in VS Code** with the levels from the `.chgame`.
- **No card and an exFAT card on the screen itself.** The reader's answers are tested on the PC; the web emulator always
  has a good card in.
- **rpiconsole.** The VS Code task now sends `Factory Designer.chgame`, the program with its levels, but has not been run.
  Whether its emulator fills the card from it is not known. The old `Factory Designer.chg` probably stays beside it on the
  console: remove it by hand.
- **Levels 2 and 3** open, but have not been played to the end.

### For stage 6 (saving)

- Leaving a level takes its factory down, so *Levels* in the menu asks first (`Menu.cpp`). Once the factory is saved, that
  question can go.
- The list has room for stars and coins on the right, but a name of 18 characters fills the first line: they fit on the
  second, beside the file name.
- The fingerprint (CRC-16 of the whole file) can be counted in `takeText` (`Levels.cpp`), which gets every byte. For the
  ratings in the list each file on screen has to be read whole; now only its first 512 bytes are, for the name.
- The message about the controls shows once after each power-on. With settings saved, it could show only once ever.

### For stage 7 (new machines)

- The names in the level files are in three places: `Level.cpp`, `scripts/levels.py` and `tests/level/run.py`. The tests fail
  if they differ and a file uses the name, so add a good level with every new item and machine.
- The menu has 8 rows. *Recipes* makes 9: at 11 pixels a row that is 125 of the 128 pixels, if it moves up to the top.

### For stage 8 (first levels)

- Level 1 is too easy: one drill and two belts give three stars and three coins at once (0:23, $31, with limits of 30 s and
  $40). There is no choice between speed and cost in it.
- The first machine placed faces right, not up to the ramp. In the first level a new player has to rotate the drill or lead
  the belt round; the briefing does not tell.

### Room left

Flash 41,032 of 50,432 B. RAM 16,456 of 18,416 B, and the stack lives in what is left over.
