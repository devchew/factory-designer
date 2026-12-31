# Notes

What came up while building the stages of [PLAN.md](PLAN.md) and is not settled there. Remove what is done.

## After stage 6 (saving)

### Not tried

- **A real console.** The card has been read in the web emulator and, on the PC, from card images only.
- **Saving on a real console**, and in the VS Code emulator: tried in the web one and on the PC only.
- **A write to flash that fails.** It should say *Saving failed*.
- **The emulator panel in VS Code** with the levels from the `.chgame`.
- **No card and an exFAT card on the screen itself.** The reader's answers are tested on the PC; the web emulator always
  has a good card in.
- **rpiconsole.** The VS Code task now sends `Factory Designer.chgame`, the program with its levels, but has not been run.
  Whether its emulator fills the card from it is not known. The old `Factory Designer.chg` probably stays beside it on the
  console: remove it by hand.
- **Levels 2 and 3** open, but have not been played to the end.

### Saving

- The question before another level's factory is given up comes with the first machine of nearly every new level, right after
  *Next level* too. That is the plan's rule; if it proves a nuisance, it could be left out when that level is completed.
- After a level file is changed, its old factory still counts as *another level's*, though no level can open it any more. The
  question comes once and is gone with the next save.
- The list opens on the first level after power-on. It could open on the one with the saved factory.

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

Flash 43,288 of 50,432 B: 7 KB for the recipe book and three machines, which the plan puts at about 4 KB. RAM 16,748 of
18,416 B, and the stack lives in what is left over.
