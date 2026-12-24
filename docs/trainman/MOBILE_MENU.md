# Mobile menus (native port of `class_5`)

Audit snapshot: 2026-12-24, FFTrainman 0.0.29. Code: `foundation/include/trainman/mobile_menu.hpp`,
`foundation/src/mobile_menu.cpp` (logic), `foundation/src/mobile_menu_draw.cpp` (pictures),
`foundation/tests/mobile_menu_tests.cpp` (synthetic contracts), `tools/trainman/verify_menu.py`
(comparison with the original), contract `contracts/trainman-mobile-menu-v1.json`.

**Authority.** The jar. The logic was read from the research decompile (`class_5.java`, with the
list and dialog helpers of `class_20.java`) and then compared with the running jar frame by frame;
where the jar's build differs from that decompile the jar wins (see "Differences from the research
decompile"). The pictures follow FFOracle's jar-verified model `ffd/mobile/menu_text.py` (pin
`ead8b2c`). Registers keep their decompile numbers (`f93` = `class_5.field_93`, `f915` =
`class_20.field_915`) so the port can be read against the source.

**Status: M-VERIFIED** for the screens and inputs listed under "Verification", by execution of the
original jar in FFOracle's JVM oracle (desktop JVM, stub DoJa graphics, virtual clock). Glyph
shapes are FFTrainman's font (ENHANCEMENT); what is compared for text is the string, its place and
its colour.

## The main loop's order (HIGH, M-VERIFIED)

Each frame the jar runs exactly one of: the dialog (`field_1052`), the save screen
(`field_1080`), class_5 (`field_91`), the field.

- A field frame in mode 196608 + k calls `method_85(code)`; the menu's first frame is the next one.
  Codes: 0 main menu, 13 shop, 14 party chooser, 15 name entry, 11 help.
- A screen change is asked by writing `field_94`; the next frame's `method_88` enters it, then the
  screen's own frame runs in the same pass.
- Closing: a screen sets `field_92`; the next frame is `method_86` (the menu is off) **and the
  field's mode-200704 frame runs in that same pass**. The shell and the probe do the same.
- While a dialog is open (`method_1124`) only the dialog runs: state 0 → 1 (one frame), 2 on an
  answer, off the frame after. Results 100 yes / OK, 101 no, 102 cancel.
- The paint follows the logic in the frame. It is not free of effects: the main menu asks the
  field whether saving is allowed (`method_416`), which runs a filter event that writes a
  temporary variable. The menu must therefore be painted every frame, as the shell does.
- `field_883` (the frame counter the blinks use) moves after the paint; the play time shown is the
  one the frame began with.
- The volume key: a screen that calls `method_863` (the options; in the field, every free frame
  without the save label) lets soft key 1 step the volume 0..3 — after that frame's paint.

## Screens

| `f93` | Screen | States `f100` | Notes |
| --- | --- | --- | --- |
| 0 | Main menu / formation (7) / suspend (9) | 0 rows, 1 member | ten rows; rows 0, 1, 3, 4, 5 ask for a member; soft key 1 turns the party panels to the job view |
| 1 | Jobs | 0 command, 1 job, 2 preview / level list, 10 dialog | job change continues into abilities, then equipment (`f1048` bits 1, 2) |
| 2 | Abilities | 0 slots, 1 list, 20 / 21 sort notice | a hand-changing ability strips and refits the equipment |
| 3 | Items | 2 command row, 0 list, 1 picked, 3 discard dialog, 4 who can wear it, 5 target, 6 memory items, 10 pause, 12 sort notice | the list opens first; soft key 2 leaves it for the command row |
| 4 | Magic | 0 command, 1 spell, 2 target, 3 after a cast | spells with a field event (`f160`) run it and may close the menu |
| 5 | Equipment | 0 command, 1 slot, 2 list, 10 / 11 sort notice | best gear, strip, stat preview |
| 6 | Status | 0 | two pages |
| 8 | Options | 0, 1 title dialog | volume, battle mode, speeds, cursor memory, help |
| 11 | Help | `f146[0]` 1 topics, 2 pages | boot section 11 |
| 13 | Shop | 0 buy / sell / leave, 1 goods, 2 amount, 3 spell, 4 / 5 thanks, 6 sell list, 7 amount, 8 thanks | item, weapon / armour and magic shops |
| 14 | Party chooser | `f147[0]` 0 lists, 1 status | opcode 0x16; no Chapter 1 script uses it |
| 15 | Name entry | 0 table, 1 dialog | kana table from sysmes 213..222 |

A sheet the chapter lacks is drawn from chpk entry 2 (`class_16.method_646`); a picture whose
image could not be loaded keeps the animation it had.

## What the shell does (ENHANCEMENT where marked)

`fftrainman_game` opens the menu for the field's menu, shop, party chooser, name entry and help
requests and keeps one `Menu` for the whole game, so the cursor memories and sort orders live on
as the jar's statics do. Keys: arrows, Z / Enter (select), X / Backspace / Esc (soft key 2),
C (soft key 1), Q and E (the phone's 1 and 3: previous / next member, page).

- Main-menu row 10 (save) and the suspend row ask the shell (`Want::save`, `Want::suspend`), which
  shows FFTrainman's slot screen (ENHANCEMENT; the jar has its own save screens and a separate
  suspend file). After a written suspend save the jar's notice (sysmes 40) is shown and the game
  returns to the title, as in the jar.
- The options' last row and that notice ask for the title (`Want::title`).
- The options' volume is the shell's volume setting.
- In the field, soft key 1 steps the volume when the save label is not shown (`Field::volume_key`).

## Differences from the research decompile (jar wins; found by the comparison)

- Jobs screen, state 0: the job figures are freed only by a confirm that also leaves; soft key 2
  leaves them loaded.
- Party chooser: soft key 2 from the waiting list repaints the still parts; opening a member's
  status turns to the first page; left and right turn the status pages there.

## Verification (M-VERIFIED; `verify_menu.py`)

New Game runs in the jar; a quiet map is entered and the party prepared with the same operations
on both sides (members, items, gil, jobs, job levels, conditions, spells). A key script, or a
seeded random walk that reopens the screen whenever it closes, drives both. Every frame the field
or the menu ran is replayed natively with the same keys, and compared:

- registers `class_5` 91..147 and `class_20` 914..919, 1003, 1004, 1021, 1048, the dialog
  (1052, 1053, 1055, 1058, 1059), picture keys (144), options, gil, party slots, the bag;
- each party member: HP, MP, condition, job, row, hero points, hand flags, equipment, the 13
  totals, the ability slots;
- the field's own state (as `verify_field.py`) and the Random draw count;
- every string drawn: text, left edge, baseline, colour (the jar's display list);
- every pixel outside the strings;
- the sound each channel started.

The record (`contracts/trainman-mobile-menu-v1.json`): 22 runs, 66,409 compared updates, 64,494 of them
menu frames on 14 screens, 63,995 pictures; no differences. The field's own regressions (the opening and
the four tours) are unchanged with this build.

The party chooser and the name entry are opened by the same call on both sides
(`class_5.method_125` / `method_127` with the mode request), since no Chapter 1 script reaches
the chooser.

Not compared, or different by design:

- Glyph shapes (font).
- The jar's save screens: the save row and the suspend save hand over to the shell; in the
  comparison the suspend save is taken as written at once, the save screen as closed at once.
- The comparison stops when the native menu asks for the title; the screen change that follows
  (`class_20.method_1013`) has its own comparison ([TITLE_AND_SAVES.md](TITLE_AND_SAVES.md)).
- Soft key labels (`method_1060`) are compared since 0.0.34 (22 runs, every frame); where they are shown is
  FFTrainman's ([TITLE_AND_SAVES.md](TITLE_AND_SAVES.md)).
- Opcodes 0x14 / 0x15 (who waits outside the party) and 0x16 (the chooser) are ported from the
  decompile; no dumped Chapter 1 script runs them.

## Field events of items and spells (0.0.31)

An item or spell with a field event (`method_458`; items 435 tent and 436 cottage, spell 12
Teleport) closes the menu and starts the field's use event. Six runs follow that through the
closing frame and the event's script on the field: tent and cottage on the world map (the event
runs 148 frames), Teleport in a dungeon with a return point (43 frames, then the map change to the
world map), and the three refusals (tent in a dungeon, Teleport without a return point, item 441).
2,360 updates, no difference (field state, party, bag, RNG draws; pictures in the menu frames).
`verify_menu.py` got the setup word `return MAP X Y LAYER` for the return point
(`class_20.field_1011`, op 0x5e). Not run: save-point maps, use while riding a vehicle.
