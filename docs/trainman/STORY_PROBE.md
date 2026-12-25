# Story probe: the chapters played through natively

`trainman_story_probe` plays a chapter from New Game (or from a save) with an explorer in place of a
player. Chapter 1 since 0.0.30; Chapters 3, 4 and 5, each from the clear save of the one before,
since 0.0.33; ten orders of each since 0.0.34. It
exists to find what stops the native engine between the places the frame-by-frame comparisons
cover: a script command that is missing, a battle that cannot end, a map that cannot be left.

It is a probe, not a proof. It shows that nothing stops; it does not show that a frame equals the
original. Frame equality is the business of `verify_field.py`, `verify_menu.py` and
`verify_battle.py`.

```
trainman_story_probe Chapter.sp game.jar --heal --level 30 --sustain --avoid 2:8 [--order S]
trainman_story_probe Chapter3.sp game.jar --from ch1.sav --gear --heal --sustain --save-out ch3.sav
```

The output holds map, event and formation ids and counts, no game text.

## What the explorer does

**Field.** It looks at the events that appear on the map now and walks (breadth-first over layer,
x, y, with the field's own step test) to the one it has tried least in the current state: talk to
it, bump it, step into its region, stand in it or confirm in it. Inside a region of several cells
(stairs, a floor that carries the party on) each step to a next cell is a choice of its own. The state is the story's flags and
variables (banks that outlive a map), the party's members and the map's own flags, so a puzzle that
needs two things in order is tried in every order. "Select on the spot" is one more thing to try
(it leaves a vehicle). Aboard something that flies or sails, when nothing on its layer can be
reached, it presses select beside what lies on the other layers, to land. There it keeps to the ways the
chapter's own filter event (270) allows, and prefers ground on which landing has worked before. Choices are answered in
turn, name entries keep the default, shops are left at once. One plan in four is drawn from all
least-tried events instead of the first, because a fixed order can circle for ever; `--order S`
gives another order. The run is deterministic for given arguments.

**Battle.** The real battle port runs every battle. The explorer confirms Fight on every turn. An
enemy that eight attacks in a row have not hurt is passed over for another target; when no target
is left, or nothing was hurt for `--flee-after` frames (1,500), it holds the escape keys and
cancels an open target choice for up to 900 frames.

**Cheats**, so that weak play does not hide a stop in the engine: `--level N` raises the party's
levels (the chapter caps at 20), `--heal` restores the party after a battle, `--sustain` keeps
living members at full HP during one, `--gear` gives each member the strongest arms of the item table
its job can wear. Magic and items are never used. A battle of more than 8,000 frames is fled from (an enemy that
only a spell finishes, say); one that has not ended after `--battle-limit` frames (40,000) stops the run. `--carry-on`
(a lost or unended battle counts as won) and `--skip-battles` exist for looking past a stop.

**It stops** at the chapter's end, at a field or battle error, at a dead end (nothing but "select
on the spot" for 3,000 plans), or after `--quiet` frames (6,000,000; 1,500,000 up to 0.0.33) without a new map or state.

**Starting from a save.** `--from SAVE` starts the chapter the way the original does from another
chapter's clear save (`class_20.method_1099`; [MOBILE_SAVES.md](MOBILE_SAVES.md)); `--raise` takes
the recommended level where the original offers it; `--resume` continues the save instead. SAVE is
`CHAPTER.sp:SLOT` (a dump's own slot) or a file written by `--save-out FILE`: the chapter's clear
save as a 4,450-byte slot image, taken at the save the chapter's last script asks for. Such files
hold names and progress and stay local.

**Across chapters (0.0.36).** `--world FOLDER` lets the explorer go through the doors of the Finale into the other chapters of that folder ([OPEN_WORLD.md](OPEN_WORLD.md)); `--only CH:MAP` (repeatable)
keeps it to some places, `--pages SAVE` (repeatable) gives clear saves of earlier chapters. Visited maps count as (chapter + 1) * 100000 + map. At the end it lists figures that a script named and the map does not have.

## Result on Chapter 1 (0.0.30)

Ten orders, `--heal --level 30 --sustain --avoid 2:8 --order 0..9`: each reaches the chapter's end
(the request the script of map 2902 makes).

| Order | Frames | Maps seen | Battles | Won | Story states |
| --- | --- | --- | --- | --- | --- |
| 0 | 1,991,336 | 160 | 2,487 | 2,420 | 375 |
| 1 | 2,757,878 | 158 | 3,122 | 2,992 | 378 |
| 2 | 2,131,056 | 152 | 1,850 | 1,820 | 367 |
| 3 | 5,341,828 | 159 | 4,925 | 4,704 | 407 |
| 4 | 7,351,574 | 157 | 5,846 | 5,623 | 398 |
| 5 | 2,648,360 | 156 | 2,312 | 2,246 | 407 |
| 6 | 3,226,138 | 159 | 2,244 | 2,185 | 356 |
| 7 | 4,926,456 | 156 | 5,117 | 4,935 | 403 |
| 8 | 5,480,626 | 159 | 4,344 | 4,154 | 397 |
| 9 | 3,333,036 | 156 | 3,830 | 3,663 | 389 |

Together: 39,188,288 frames; 160 of the chapter's 163 maps; 36,077 battles in 163 formations, all
fought to their own end (34,742 won, 1,335 fled, none lost, none cut short); no field error, no
battle error, nothing skipped by the battle port (`Battle::unported()` stayed empty).

The battles fled are formations 69, 70, 76, 98, 122, 123, 128, 132 and 133. They hold an enemy
that weapons cannot hurt (monster 22: defence 255, damage taken 1 %, 32 HP), which is the game's
data, not a fault: the party's attacks land and do 0.

### With Teleport instead of `--avoid` (0.0.31)

`--heal --level 30 --sustain --teleport 3 --order 0..9`: all ten reach the chapter's end again
(46,770,662 frames, 40,208 battles, nothing skipped). Orders 2, 4, 6 and 8 enter the pocket of map 1804
and leave it by Teleport once each.

## Chapter to chapter (0.0.33)

`--gear --heal --sustain --teleport 3 --carry-on --battle-limit 12000`, each chapter from the clear
save of the one before (`--save-out` / `--from`; Chapter 4 with `--raise`):

| Chapter | Order | Frames | Maps seen | Battles | Won | Fled | End |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 1 | 3,511,618 | 160 | 3,295 | 3,295 | 0 | reached |
| 3 | 1 | 8,164,978 | 118 | 9,895 | 9,895 | 0 | reached |
| 4 | 0 | 606,146 | 99 | 707 | 707 | 0 | reached |
| 4 | 2 | 788,942 | 100 | 1,052 | 1,052 | 0 | reached |
| 5 | 0 | 629,416 | 85 | 289 | 277 | 12 | reached |
| 3 | 0 | 2,629,855 | 84 | 2,396 | 2,396 | 0 | not reached: nothing new for 1,500,000 frames, map 800 |
| 5 | 6 | 1,506,445 | 17 | 3 | 3 | 0 | not reached: nothing new for 1,500,000 frames, map 106 |

No field error, no battle error, no battle lost or cut short, nothing skipped by the battle port. The
two orders that did not finish were stuck for a reason in the explorer ("Stuck routes" below). Chapter 5's fled battles are formations
33, 34, 36, 37 and 39; formation 37 holds a boss that revives itself unless a certain spell or job
finishes it, which equals the jar.

## Stuck routes, and ten orders of every chapter (0.0.34)

In 0.0.33 some orders went round in known places until their time was up, and this page blamed the
airship. That was wrong. Traced to the cause:

1. **A target blocked once was given up.** When somebody stood in the way, the target was put behind every other
   one for good. If it was the only way on (the gate of map 100 in Chapter 5, event 1), the explorer
   circled through everything else; when the counts of the other tries grew past the penalty, it stood still. A refusal now lasts six plans.
2. **A vehicle's limits were not known to the explorer.** Where a vehicle may go is decided by the
   chapter's own script (common event 270), and where it may be left by another (267: open on all
   sides, and ground of a kind that differs per vehicle). The explorer planned flights the script
   stops and landings it refuses. It now asks the first script for each cell, and learns the second from its tries.

Both are faults of the explorer. The engine did in these places what the scripts say; nothing in it was changed for this.

Chapter 1: `--heal --level 30 --sustain --teleport 3`. Chapters 3, 4 (`--raise`) and 5, each `--from` the clear save of
the one before: `--gear --heal --sustain --teleport 3 --carry-on --battle-limit 12000`. `--order 0..9`.
**All forty runs reach the chapter's end.**

| Chapter | Orders | Frames, fewest to most | Frames, all | Maps seen, per order | Battles | Won |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 10 | 1,229,040 to 7,451,836 | 33,418,734 | 153 to 160 | 39,376 | 37,780 |
| 3 | 10 | 3,888,282 to 21,785,320 | 84,613,898 | 116 to 119 | 135,572 | 135,572 |
| 4 | 10 | 331,442 to 671,190 | 5,031,676 | 96 to 101 | 7,225 | 7,225 |
| 5 | 10 | 320,948 to 878,474 | 5,173,936 | 83 to 86 | 4,595 | 4,351 |

Together 128,238,244 frames and 186,768 battles: no field error, no battle error, no battle lost or cut
short, nothing skipped by the battle port, no dead end (Teleport was never needed). Battles not won were fled from. The
single runs are in the contract `trainman/story-probe-v1` (`all_chapters_runs`).

## What it found

- **An enemy with a death script never died** (battle port). Formations 154 and 159 could not be
  won. Fixed and compared with the jar: [BATTLE.md](BATTLE.md), "Death scripts".
- Everything else that stopped the explorer was the explorer: puzzles that need an order (the map's
  own flags joined the state), a path that lost its place when an event moved the player, a new plan
  made in the frames before a talk's script starts, victory screens held up by the escape keys,
  circling in a fixed order.

## Open

- **Map 1804 from the second world map.** Event 8 of map 2 (96,22; a closed valley that only the
  airship reaches) sends the party to map 1804 at 11,45. From there 73 cells can be walked and no
  event can be reached: the pocket is walled off by the chips' closed sides. The return point
  (op 0x5e, `class_20.field_1011`) is then map 2 at 96,23: the way out is Teleport. With
  `--teleport 3` the explorer starts the Teleport spell's field event at such a dead end, as a
  player casting it would, and plays on (below). Teleport from map 1804 equals the jar
  ([MOBILE_MENU.md](MOBILE_MENU.md)). Without `--teleport` or `--avoid 2:8`, order 2 ends there
  ("dead end") after 1,887,385 frames.
- Maps 3000, 3001 and 3002 (entered from map 2517, event 6) were reached by no order.
- Without cheats the explorer loses early (formation 29 on map 702 after 32,323 frames): Fight
  alone, at the starting levels and with the starting equipment, is not enough.
- The menus, saving and the field events of items and spells are not exercised here.

## Looking closer

`--trace` prints each plan and story state; with `TRAINMAN_STORY_STEPS=1` each step, with `=2` each
frame. `TRAINMAN_STORY_TRACE_AT=tick` (and `TRAINMAN_STORY_TRACE_N=frames`) prints the script
commands the field ran in those frames. `TRAINMAN_STORY_BATTLE_LOG=formation` prints each change of
HP, state and phase in that formation's battles. `TRAINMAN_STORY_AROUND=1` prints the cells around
the player at the end (reached cells, attributes, open sides). `--avoid MAP:EVENT` keeps the
explorer from one event; `--teleport N` lets it start field use event N at a dead end.
