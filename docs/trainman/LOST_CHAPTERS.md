# Rebuilding the lost chapters

Five chapters of Final Fantasy Legends are known as `.sp` dumps of the last version (1, 3, 4, 5 and the Gladiators' Hall; an older Prologue is a sixth file). FFTrainman can make the other nine from files that you own:
Dragoon, Memorist, Dancer, Paladin, Ninja, Dusk, the two parts of the Finale and the Ending.

## What you need

- `main.obb` of the Android version (Final Fantasy Dimensions),
- your `.sp` dumps, under any name: they are known by their header. All of them give the best result; one of Chapter 3, 4, 5 or the Gladiators' Hall is the least,
- the phone's `Final_Fantasy_Legends.jar` if you have it.

## How

1. Title > **Story select** > **Rebuild the lost chapters...**. A window opens with the folders filled in; choose `main.obb` (one that lies in the `game` folder is found by itself).
2. *Rebuild the chapters*. About five minutes. Your files are only read.
3. The English texts come along ([ENGLISH.md](ENGLISH.md)); *English texts only* makes just these.
4. Back in FFTrainman the new chapters are in the list, marked as rebuilt.

Without the window: `rebuilder/chapter_rebuilder --run --obb main.obb --dumps game --out game`. The same is in FFOracle under *Ports > Lost chapters* and as `tools/bridge.py rebuild`.

## What they are

New work after the Android version, not recovered originals. `report.json` lists every picture that stands in for a lost one, `README.txt` says how the files belong together. Files "with doors" are the dumped chapters for visits from
the Finale; Story select offers the dump itself. How they are made: FFOracle, `docs/development/bridge.md`. How they were checked: [LATER_CHAPTERS.md](LATER_CHAPTERS.md), [OPEN_WORLD.md](OPEN_WORLD.md).
**Never use them as evidence for the original's behaviour**, and do not share them: they hold game data.

## For developers

`App::open_stories`, `rebuild_chapters` (`game_sdl.cpp`), `mshelf::Shelf::stories`, `start_program` (`launch.cpp`). The program is looked for at `rebuilder/chapter_rebuilder(.exe)` beside the game; without it a notice names FFOracle.
