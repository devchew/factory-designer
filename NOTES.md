# Notes

What came up while building the stages of [PLAN.md](PLAN.md) and is not settled there. Remove what is done.

## After stage 9 (level editor)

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
- **The six levels by a person.** A script has built and run two factories in each; how hard they are to a new player is not known.

### Level editor

- Tried in Chrome only, and with a finger not at all: the map takes the touch, so the page scrolls beside it.
- *Play it* uses functions inside the emulator's page (`ready`, `FS`, `addToSd`): try it again when `EMU_VERSION` changes. If they are
  gone, it says so and the file can still be saved.
- The emulator empties its card in the browser after every deploy, with the players' own levels: GitHub Pages gives `sdcard.zip` a
  new date each time. The editor and the README warn; a link from the editor to a list of one's own levels would be better.
- Nothing in the game or the emulator's page links to the editor: the README does.
- It checks that the ores and machines for an order are there, not that there is a way for the belts between the rocks.

### Saving

- The question before another level's factory is given up comes with the first machine of nearly every new level, right after
  *Next level* too. That is the plan's rule; if it proves a nuisance, it could be left out when that level is completed.
- After a level file is changed, its old factory still counts as *another level's*, though no level can open it any more. The
  question comes once and is gone with the next save.
- The list opens on the first level after power-on. It could open on the one with the saved factory.

### New machines

- The sprites are first drafts, to be touched up in the UI Designer. Their headers were written by a script in its format, which
  gives the other headers byte for byte; the extension has not opened the new `.chgspr` files yet.
- The speed of a full map at x4 was measured in stage 4, without the new machines. Many assemblers waiting for their second item,
  with jammed belts on all sides, may be slower than the worst case then. Ratings do not depend on it.
- The menu fills the screen from top to bottom: a tenth row would have to scroll.

### Levels

- The limits for three stars and three coins are a little over the best factories found by hand (`tests/factories`), which are not
  proven to be the best. Tighten them if they turn out too easy.
- A splitter right beside two machines sorts: what one has no use for goes to the other. One smelter can then serve iron and copper.
  Tried once in level 5: it jams after 4 motors, when one metal gets ahead, and with its belts it would save next to nothing.
- Smelter, crusher and roller take items from the back only. A belt that turns right before one is easily forgotten: then the
  machine stands still, and nothing says why.
- A web browser or the VS Code emulator that has the old levels gets the new ones in their place: the names 01-03 are the same.

### Room left

Flash 47,264 of 50,432 B: 3 KB. RAM 16,780 of 18,416 B, and the stack lives in what is left over.
