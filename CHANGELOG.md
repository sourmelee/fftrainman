# Changelog

FFTrainman follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). The
canonical version is `VERSION` (mirrored in `CMakeLists.txt` and
`foundation/include/trainman/foundation.hpp`). FFSeraph's inherited history is in
[docs/FFSERAPH_BASELINE_CHANGELOG.md](docs/FFSERAPH_BASELINE_CHANGELOG.md).

## [Unreleased]

## [0.0.46] - 2026-12-26

- Give Nintendo workers larger stacks and keep Wii U exception handling separate per thread.

## [0.0.45] - 2026-12-26

- Use the portable monotonic timer for TLS and verify downloaded bytes from storage before installation.

## [0.0.44] - 2026-12-26

- Added optional startup checks, stable and preview channels and verified downloads for console builds.

## [0.0.43] - 2026-12-26

- Made the revival amount compile with devkitARM's 32-bit long return type.

## [0.0.42] - 2026-12-26

- Fixed the fallback name layout and tested the visible cursor. Corrected the universal macOS architecture check and 3DS integer portability.

## [0.0.41] - 2026-12-26

- Added PS3, PS4 and Xbox 360 packages and set C++17 explicitly for SDKs that otherwise select C++20 UTF-8 paths.

## [0.0.40] - 2026-12-26

- Added a visible name-entry selection, fallback labels, direct OK shortcuts and a delete key.
- Adjusted Mobile synth timbres with band-limited pulse voices and cheaper modulation envelopes.
- Added SDL controller input, small-screen scaling, Android touch keys and portable build jobs.
- Reject a dirty or mismatched FFOracle checkout before packaging the chapter rebuilder.

## [0.0.39] - 2026-12-25

### Added
- **The game in English**: story, names, menus, shops, battles, help and name entry, with the texts of the Android version from your own `main.obb`. Story select > Rebuild the lost chapters > *English texts only* makes
  `english.ftlang` in some seconds; Options > Language: English uses it. Japanese stays the default and equals the original as before. See [ENGLISH.md](docs/trainman/ENGLISH.md).
- Saves work in both languages.

### Fixed
- A battle that began while the game drew fewer frames than it played (a slow machine, a window being moved) could crash: the picture that the transition starts from was never drawn.
- The rebuilder makes door files that keep their own dump's battle pictures, whatever was built before them, and the Dancer chapter shows its name on the title.

## [0.0.38] - 2026-12-25

### Added
- **Rebuild the lost chapters** (Title > Story select): opens a small window that makes the nine chapters of which no dump is known, and the dumped ones with the doors of the Finale, from your own
  Android `main.obb` and your `.sp` files. About five minutes. The window is FFOracle's `tools/chapter_rebuilder.py`, packed into the Windows and Linux packages at a pinned commit; it can also be started by itself (`rebuilder/`).
- **Story select** on the title (the jar's entry; its server list is the chapter files in the folder here). The chapter is remembered; New Game, Load Game and the title picture belong to it.
- Load Game opens the chapter that a save belongs to, also when that chapter was rebuilt since.
- `--game FOLDER` (also several): all chapters of a folder; the launchers use it, so Chapter 1 is no longer required.

### Changed
- The packages grow by about 42 MB (the rebuilder brings its own Python).

## [0.0.37] - 2026-12-25

### Fixed
- Found by fighting battles of the rebuilt chapters in both programs, with a pressing player and weak monsters, frame by frame:
  - An effect that a battle script lays on the background (the prologue's battle, the last boss) is drawn twice and runs at double speed.
  - A monster that changes its form a second time vanished.
  - A defeated boss sinks into the ground, trembling; another kind of defeat tears the picture into three strips; a member who is hard to hit has after-images. None of the three was drawn.
  - The count above the head of whoever is sentenced to death, and floating members (they bob, with a shadow), were not drawn. All bits of the four status words now look the same in both programs.
  - The flags of worn items that a battle asks for are the item's last field (the jar build; the research decompile names another), and the flag "no limit to the damage" belongs to the main action only.
- An event that is stopped while it waits still counts as waiting for the scene's lock, and scripts read the line where an event ended: the original works in the stack's own array. Found in rebuilt chapters 9 and 10 against the original program.

### Changed
- Story probe: a region with several ways to try (ice, a floor that carries the player) counts as done when each was tried; after 1.5 million frames without news it goes on in another order; it prints the chapter's variables and flags.

## [0.0.36] - 2026-12-25

### Added
- The open world of the Finale (rebuilt chapters): a door into another chapter opens that chapter's file, with its own page of flags and variables, its own sounds and pictures; saving and loading work there. Docs: `docs/trainman/OPEN_WORLD.md`.
- The gate at a chapter's end goes on with the next chapter when its file lies beside the running one.
- Clear saves are kept (`saves/cleared_N.slot`); Dusk starts from two saves, one of each side, as the phone's table asks. Save format 5; 3 and 4 are still read.
- Story probe: `--world`, `--only`, `--pages`, ways across chapters, landing from ships, choices one after the other, a list of figures that scripts name and the map lacks.
- `verify_field.py --stalls` says in which frames the original stood still; the field probe names figures that are missing.

### Fixed
- Found by comparing the nine rebuilt chapters with the original program: a jump that turns the figure in the air (commands 20 to 25 inside 48 to 49), and the chapter's number as a value for scripts (reference 11, group 2), which decides among
  others which encounters a map has from chapter 10 on.
- A fade over zero frames divided by zero; a battle whose background is not in the file stopped the program; a script that names a figure the map does not have stopped the field (the phone stops there, FFTrainman goes on).

## [0.0.35] - 2026-12-24

### Added
- Chapters rebuilt from the Android version (FFOracle 0.58.0, `tools/bridge.py build lost`) are read and played:
  a chapter file may be larger than a phone's scratchpad, up to 4 MiB. Chapter files of the phone's size are read
  as before. Docs: `docs/trainman/LATER_CHAPTERS.md`, "Rebuilt chapters".

## [0.0.34] - 2026-12-24

### Added
- The two logos before the title (`class_20`'s state 0, `mobile_logo.cpp`): fades, holds, the skip with the
  confirm key and the white change to the title. Read from the user's jar. `tools/trainman/verify_logo.py`
  with `trainman_logo_probe`: 12 runs, 817 frames, registers and every pixel equal the jar. Contract
  `trainman/logo-v1`.
- The soft key labels (`class_20.method_1060`) of the field, menus, shops, dialogs, battles, logos and
  title, in a strip under the picture with the keys that stand for the soft keys; an option hides it. The
  volume key shows its step there and works on the title and in the pause of a battle too.
  `verify_field.py`, `verify_menu.py` and `verify_battle.py` compare the labels in every frame. Contract
  `trainman/soft-keys-v1`.
- The title's question before quitting (the right soft key, 終了, on PUSH ANY KEY); in the title menu the right
  soft key goes back.
- Options file version 3 (the label strip); versions 1 and 2 are still read. Smoke replays: `O` plays the logos.

### Fixed
- Menus: the abilities and equipment screens do nothing in the frame in which entering them opens a dialog,
  as in the jar.
- `fftrainman_game`: C (all / one target), Q and E, and P or 0 (the pause) reach the battle.
- The title plays the jar's sound when a key is taken.
- `trainman_story_probe`: a target that could not be reached once, because somebody stood in the way, was
  put behind all others for good, and the explorer circled; it is now tried again after six plans. Aboard a vehicle
  the explorer keeps to the ways the chapter's own script allows and learns on which ground it can land.
  All ten orders of Chapters 1, 3, 4 and 5 reach their end. The limits are 6,000,000 frames without
  something new and 60,000,000 in all.

### Corrected
- STORY_PROBE.md of 0.0.33 said that four orders of Chapter 1 were slow because the airship stops where the original stops
  it. That was wrong: they were stuck for the reason above, and finish in under a minute.

## [0.0.33] - 2026-12-24

### Added
- The original save slot (`mobile_saves.cpp`, namespace `msave`): reading and writing the 4,450-byte
  image (`class_20.method_1091` / `1090` / `1093`), the slot list's view, and the way a chapter starts
  from another chapter's clear save (`method_1081`, `method_1099`) with the recommended level
  (state 122 of `method_1082`). `.sp` files are read, never written.
- `tools/trainman/verify_saves.py` with `trainman_party_probe --load | --inherit [--raise]`: the jar's
  own routines on the dumps' slots and on random slots: 612 cases, no difference, the written image
  byte for byte. Contract `trainman/mobile-saves-v1`, synthetic contracts
  `trainman_mobile_saves_contracts`, [MOBILE_SAVES.md](docs/trainman/MOBILE_SAVES.md).
- `fftrainman_game`: New Game in Chapters 3, 4 and 5 lists the clear saves the chapter can start
  from (native slots and the slots of the `.sp` files beside the open one) and asks the
  recommended-level question where the original does; Load Game also lists the open dump's own two
  slots and continues them; a fitting clear save of another chapter starts this chapter.
- Native save file v4: holds the original slot image of the same moment. Saves made where the
  original saves load through it (load mode 1); v3 files are still read.
- Chapters 3, 4 and 5 against the jar: every map of each entered from the dump's save (126, 115 and
  104 maps; 49,330 updates, no difference), battles of each and of the Gladiator Hall, chapter starts
  from saves. Contract `trainman/later-chapters-v1`, [LATER_CHAPTERS.md](docs/trainman/LATER_CHAPTERS.md).
- Battle: a guest joins (script op 61 and the formation's guest rows); the HUD's icons and names of
  lasting states (clock, raised element), in the party window too.
- Field opcodes 0x0b (give a job), 0x0c (a member's battle commands), 0x1a (a member's field
  picture), 0x40 (a jump in the script to one of several places, by chance), 0x6f (the two sides' bags become one); eight opcodes that do
  nothing in the jar are passed over. Every opcode the six dumps use is ported.
- `trainman_story_probe`: `--from SAVE [--raise | --resume]`, `--save-out FILE` (the chapter's clear
  save), `--gear`; each cell inside a long region is a choice of its own. Chapters 1, 3, 4 and 5 are
  played to their ends one after another, each from the clear save of the one before.
- `verify_field.py --chapter`, `--slot N`, `--inherit CHAPTER:SLOT [--raise]`; `verify_battle.py
  --chapter CHAPTER:SLOT`, `--inherit SOURCE:SLOT`; `TRAINMAN_FIELD_TRACE_AT` in the field probe.

### Fixed
- A map whose first script leaves at once: the next load no longer clears pictures, message, choice,
  effects and camera (the jar clears them only when a load begins).
- "Which ways are open" asked for another layer or a neighbouring cell (expression target 6,
  group 4) answered for the chara's own cell.
- A random turn in a walking command drew once from the game's Random instead of twice.
- The star of the boss transition is painted with the game's Random; the battle after it began from
  another state than in the original.
- Confusion on a member who is choosing or has chosen gave no automatic command that turn.
- Opcode 0x0d (learn / forget an ability) did not rebuild the innate ability slots and job status.
- Opcode 0x18 with member -1 (empty a slot) stopped the field (Chapter 4, map 202).
- Jobs above the twenty (guests) read past the job tables in the menu, the battle end and two probes.
- New Game left variable bank 5 (the chapter number) and the return point unset.
- README: two stale rows ("Battle: in progress", "Menus: not started") removed.

## [0.0.32] - 2026-12-24

### Added
- The screen change between states (`mobile_screen_change.cpp`; `class_20.method_1013`, the
  `field_905` block and the cover `method_851`): bars closing and opening with soft edges, white
  and black fades, the kept picture, the frames in which the logic is skipped. `fftrainman_game`
  uses it from the title to the field (New Game, Load Game, Prototype Map) and back to the title
  (menu options, pause menu, the chapter's end).
- `tools/trainman/verify_screen_change.py` with `trainman_screen_change_probe`: three changes of the
  jar (logo to title, New Game, options to title), 41 frames — registers, the frame of the state
  change and every pixel equal. Contract `trainman/screen-change-v1`, synthetic contracts
  `trainman_mobile_screen_change_contracts`.

## [0.0.31] - 2026-12-24

### Added
- Evidence: the field events of items and spells against the jar — tent and cottage on the world
  map, Teleport in a dungeon, and three refusals; 2,360 updates, no difference
  (`trainman-mobile-menu-v1.json`, MOBILE_MENU.md). `verify_menu.py` setup word `return MAP X Y LAYER`
  (the return point, `class_20.field_1011`).
- `trainman_story_probe --teleport N`: at a dead end with a return point set the explorer starts the
  Teleport spell's field event. Ten orders reach the end of Chapter 1 without `--avoid`; four of them
  leave the pocket of map 1804 this way.

## [0.0.30] - 2026-12-24

### Added
- `trainman_story_probe` (`foundation/src/story_probe.cpp`): plays a chapter natively from New Game
  with an explorer in place of a player and reports what stops it — field or battle errors, things
  the battle port skipped, dead ends, battles not ended. Ten exploration orders play Chapter 1 from
  New Game to its end (map 2902): 39,188,288 frames, 160 of the 163 maps, 36,077 battles fought to
  their end (34,742 won, 1,335 fled), nothing skipped. Doc `STORY_PROBE.md`, record
  `trainman-story-probe-v1.json`.
- Tool queries on the field (`mobile_field.hpp`): the events that appear, what a step from a cell
  meets and where it leads, the open choice, a cell's attribute and open sides.

### Fixed
- Battle: an enemy with a death script never died. When that script ends (script op 255 in mode 3)
  the jar runs `method_667` without the hook; the port had left this out, so such battles (the
  Chapter 1 bosses of formations 154 and 159) could not be won. Compared with the jar through a
  boss's death to the end of the battle: 440 frames, no difference.

## [0.0.29] - 2026-12-24

### Added
- The original's menus (`mobile_menu.cpp`, `mobile_menu_draw.cpp`; class_5 with class_20's lists and
  dialog): main menu, jobs, abilities, items, magic, equipment, status, formation, options, help, shops,
  the party chooser and the name entry. `fftrainman_game` opens them for the field's requests.
- `tools/trainman/verify_menu.py`: the jar's menus and the native ones side by side — registers, party,
  bag, every string drawn (text, place, colour), every pixel outside the glyphs, the sounds; key scripts
  or seeded random walks. Contract `trainman/mobile-menu-v1`, doc `MOBILE_MENU.md`, synthetic contracts
  `trainman_mobile_menu_contracts`.
- Field opcodes 0x14 / 0x15 (who waits outside the party) and 0x16 (the party chooser).
- The phone's volume key: soft key 1 (C) in the field when no save label shows, and in the options.
  Q and E are the phone's 1 and 3 (previous / next member, page) in the menus.

### Changed
- The save row and the suspend save of the menu open FFTrainman's slot screen; the options' last row
  returns to the title. The typed name prompt is replaced by the original's kana table.
- A menu's closing frame also runs the field's frame, as the jar's main loop does.

### Removed
- The "not ported yet" notice for menu, shop, help and party requests.

## [0.0.28] - 2026-12-22

### Changed
- FFOracle is read from its new repository `sourmelee/FFOracle`, in a sibling `FFOracle` folder. A
  sibling `Python` folder still works, and `FFORACLE_ROOT` overrides both for CMake and
  `tools/oracle_checkout.py`. The pinned revision and its commit id are unchanged.

### Removed
- 248 inherited FFSeraph captures under `reports/` that showed game graphics. The text reports, logs and
  test inputs stay. Repository images show only FFTrainman's own interface ([NOTICE.md](NOTICE.md)).

## [0.0.27] - 2026-12-22

### Added
- The field's mode machine (`mobile_field_modes.cpp`, class_10.method_180): choices, item hand-over, menu /
  shop / help / save / chapter-end requests, the chapter gate, waits that stop the field.
- Every remaining opcode Chapter 1 uses, field effects 0x25 / 0x26, member / item / event references,
  appear conditions on items, members and the timer, damage floors and poison steps.
- Drawing: choice, gil, timer and item windows, the world minimap, wipes, battle transitions, the jar's
  window frames, wait mark and hand cursor, effects between the layers by priority.
- `tools/trainman/verify_field.py`: the jar's field and the native one side by side; contract
  `trainman/mobile-field-runtime-v2`.
- Soft key 1 (C) in play; a scripted save opens FFTrainman's slots; the chapter's end returns to the title.

### Fixed
- Differences the comparison found: tilt / zoom reset per map, message and choice state, picture slots
  counted by use, conditions re-evaluated inside an event, unknown animations ignored, animated tiles one
  frame early, tile-sheet auto-scroll and shake order, item and variable tags in field texts, stale
  palette fades after a map change, the blend rounding.

## [0.0.26] - 2026-12-22

### Added
- Field palette ops 0x27..0x29: a class_2 bank for the field's picture slots (charas 27..58,
  tile sheets 59 / 60), stepped per update; wait kind 13; the 2D renderer draws those slots with
  their live palettes (the intro's background is now the jar's dark blue).
- `tileset_paletted` (a tileset as a picture slot) and `tools/trainman/verify_field_palette.py`
  (`trainman_mobile_field_probe` prints palettes with `TRAINMAN_PALETTE_SLOTS`); contract
  `trainman/mobile-field-palette-v1`.
- The game over: a lost battle that hands over mode 1 now returns to the title, as the jar does,
  instead of a notice.

## [0.0.25] - 2026-12-22

### Added
- Battle layer 3b-4: every remaining battle-script op but 61 (palettes, fades, background tint,
  effects, shakes, background, transform, party model, move, command, turn reset, attack,
  show / hide, event marks) and action kinds 13, 21, 22, 23, 29, 32, 33.
- Battle layer 3d: the bottom message (`method_595`..`597`) with its key icon.
- `verify_battle.py --poke` and `--member`; field_595 / 596 in the per-frame comparison;
  `trainman_battle_probe` writes the ops and action kinds it ran (`_coverage.txt`).
- Contract `trainman/mobile-battle-layer3b4-3d-v1`: nine battles M-VERIFIED every frame.

### Fixed
- The field_595 block clears absent or unflagged actors' results too (jar build).
- Battle text tags: `abc` names the command and `abp` the ability; `bsv` / `blv` resolved.
- A shake leaves the uncovered screen pixels as they were; the enemy / party windows are
  redrawn when field_608 asks.

## [0.0.24] - 2026-12-22

### Added
- Battle layer 3b-3: status side effects — cancelling charges at status changes, the automatic
  command of confused / berserk actors, regen, poisons and their ticks, doom, petrification,
  stop, the status timers. Verified against the original jar on five battles, every frame exact
  (contract `trainman/mobile-battle-layer3b3-v1`).

### Fixed
- A death during the timed status checks ends that actor's checks for the frame, as in the jar.

## [0.0.23] - 2026-12-22

### Fixed
- The Windows (MSVC) build: the list screens' colour constants were used inside lambdas
  without being captured (0.0.22's release build failed; v0.0.22 has no binaries).

## [0.0.22] - 2026-12-22

### Added
- Battle layer 3b-2b (`mobile_battle_list.cpp`): the command menu's spell and item lists and the
  hand lists (change what a hand holds mid-battle), with item use. Verified against the original
  jar: an item, a spell and a hand swap, every frame exact (contract
  `trainman/mobile-battle-layer3b2b-v1`).
- The jar's equipment checks (class_5: can equip, equip, unequip, free slot) in `Progression`.
- `verify_battle.py --bag id:count,...`; the battle comparison includes the party's equipment and
  the bag while an item or hand list is open.

### Fixed
- Kind 10 follows the jar build (not the research decompile): item-list commands skip the spell
  combination roll; `method_680` sets `field_609` bit 16.
- The battle reads and changes the item side's bag (`field_1006`), not the party side's.
- The battle probe holds the keypad mask the oracle holds (key repeat now matches the jar).

### Changed
- `Progression::add_item` returns what did not fit (as `method_888`).

## [0.0.21] - 2026-12-22

### Added
- In-game audio from the chapter's own `snd.dat`: a port of the jar's sound class (class_1:
  requests, the per-frame start, volumes, fades) and a native streaming MFi player (two-operator
  FM voices per General MIDI family, an approximation of the handset's sound) with seamless BGM
  loops. The title, field scripts (opcodes 0x34..0x38, 0x75, 0x77) and battles play their music,
  jingles and sound effects; the options gain a volume setting (the jar's 0 / 33 / 66 / 100).
- The battle's sound calls verified against the original jar: eight battles, 319 presenter
  events, every frame equal (contract `trainman/mobile-sound-v1`).
- `MfiNotePlan` marks where an endless loop repeats (`loops`, `loop_microseconds`, indices).
- `TRAINMAN_SOUND_LOG=1` logs the sound requests the game takes.

### Changed
- The options file is version 2 (adds the volume); version 1 files still load.
- Battles queue their sound calls in one list (`Battle::sound_requests`).

## [0.0.20] - 2026-12-22

### Added
- Battle layer 3c (`mobile_battle_end.cpp`): victory with gil, EXP, level-ups, AP / job levels
  and what they teach, the treasure window, defeat, escape, the end fades, the key waits, the pause
  and the hand-over to the main loop. Battles in the game now play to their end: a victory returns
  to the field with the battle's result flags; a defeat shows a labelled game-over notice (the
  main loop's mode 1 is not ported). Verified against the original jar on four battles, every
  frame exact (contract `trainman/mobile-battle-layer3c-v1`).
- `verify_battle.py` compares the end phases (gil, the party's EXP / level / HP / MP / job level),
  masks the treasure window's text and lists the first pixel differences.
- `TRAINMAN_PROBE_NO_IMAGES` lets the battle probe skip its frame images (sweeps).

### Fixed
- The pose (`method_742`) and the battle setup re-tint actors' palettes for their statuses
  (`method_659`), as the jar does.

## [0.0.19] - 2026-12-22

### Added
- Battle layer 3b-2a (`mobile_battle_magic.cpp`): magic — the cast, the spell (targets,
  reflectors, Reflect, hit checks, damage), its animation (screen fades, per-target and group
  effects, palette shimmer), scans, screen shakes and the spell-icon message. Monsters cast their
  spells. Verified against the original jar on three spell-casting formations, every frame exact
  (contract `trainman/mobile-battle-layer3b2a-v1`).
- `verify_battle.py --formation N` replaces the world-map battle's formation in the jar.

### Fixed
- `method_693` keeps its target flags (`field_633`) for Reflect.

## [0.0.18] - 2026-12-22

### Added
- Battle layer 3b-1 (`mobile_battle_command.cpp`): the command window (command list, row commands,
  target selection, member switch), queuing commands, the party's turn (kind 10 with the
  combination roll) and Fight with the weapon swing, monster defeat animations. Battles are
  playable with Fight. Verified against the original jar with key input on three battles to the
  victory: every frame's state and the screen match (contract `trainman/mobile-battle-layer3b1-v1`).
- The battle keeps the jar's key state (pressed, held, repeat) and draws through class_0's priority
  queue (menus, cursors, flash).
- Weapon pictures in swing effects (boot §13 and the item's `bip.dat` picture).
- `verify_battle.py --keys` drives the jar and the probe with the same key presses.

### Changed
- In the game, keys reach the battle; the `K` smoke replay key plays the battle with Fight.

### Fixed
- The battle's init follows `method_551` (commands allowed, `field_581`, the formation script's hook
  4 check, `field_559` kept).
- `method_711`'s equipment check reads the party's members (was an exception).
- The end check closes the command window and hides the party's overlays like the jar.

## [0.0.17] - 2026-12-22

### Added
- Palettes (`mobile_palette`): class_2's per-slot base / current / target palettes, fades, colour
  transforms, blends and rotations, and the field ops 0x27..0x29, from FFOracle's jar-verified
  model; 400 jar-recorded vectors replay exactly (`trainman_mobile_palette_contracts`, fixture from
  `tools/trainman/convert_palette_vectors.py`). Pictures keep their indices and the jar's palette
  size (`pack_entry_paletted`, `render_paletted`; equal to the existing renderer on 4 036 pictures).
- Battle layer 3a (`mobile_battle_action.cpp`): the action dispatch, a monster's turn and Fight,
  the damage display and commit blocks (hit effects, damage numbers, HP, statuses, KO, revival,
  rewards), the damage and return steps, the escape keys and the battle pictures' palette flashes
  and tints. Verified against the original jar through a monster's attack: every frame's VM and
  actor state and the screen match (`verify_battle.py --seed 18`, contract
  `trainman/mobile-battle-layer3a-v1`).
- `verify_battle.py` compares the whole battle state on every frame up to the stop (`--trace` also
  writes the jar's per-frame state).

### Changed
- Battles in the game now run monsters' attacks and stop at the first party command.
- VM ops 102 / 103 (the impact effect), 245 / 246 (show / commit damage) are ported.
- The effect engine waits only for non-background effects (`method_630`) and can stop and chain
  single effects (`method_629`, `method_537`).

### Fixed
- `method_738` (popping an action) keeps `field_541` in step.

## [0.0.16] - 2026-12-22

### Added
- Battle runtime, layer 2 (`mobile_battle_vm.cpp`): the battle-script VM over `bsc.dat` /
  `bem.dat` (`class_16.method_782` / `785`; flags, vars, targets, the action queue), the battle
  scheduler and its waits, the pre-emptive / back-attack message of phase 0, and the ATB clock of
  phase 2 with status ticks, script hooks and the end check. Verified against the original jar on
  two battles (`verify_battle.py --seed`, contract `trainman/mobile-battle-layer2-v1`): ATB values
  every frame, the VM state at the stop, the top message and the screen match.
- VM contracts in `trainman_mobile_battle_tests` (FLAG, CALC, IF, ACTION_RANDOM, the scheduler).
- `trainman_battle_probe` writes a per-frame trace, the top message and the VM state at the stop.

### Changed
- Battles now run until the first party command, the first action or the end, and the screen names
  which of these the port stops at (formation scripts such as battle 150's opening now run).

### Fixed
- bem.dat is read with its own one-byte string lengths.

## [0.0.15] - 2026-12-21

### Added
- Battle runtime, layer 1 (`mobile_battle`): battles start from the field's 0x50 command with their
  formation (`form.bin`), party and monster actors, pictures, background, pre-emptive and
  back-attack rolls, the party's walk-in and the battle screen (enemy and party windows, HP, MP,
  ATB gauges). Verified against the original jar: actor and state fields, RNG draws and 39 frames
  of the battle area match exactly (`tools/trainman/verify_battle.py`, contract
  `trainman/mobile-battle-layer1-v1`).
- `mobile_ui`: the jar's windows, string anchors and layout records, shared by the screens.
- Battle contracts (`trainman_mobile_battle_tests`) and `trainman_battle_probe`.

### Changed
- The battle notice is replaced by the battle itself; when it reaches the commands (not ported
  yet) the debug win is offered, naming any skipped later-layer step (e.g. an opening script).

## [0.0.14] - 2026-12-21

### Added
- The Mobile effect engine (`mobile_effects`): effect records, objects, pictures and the battle
  frame loop, transcribed from FFOracle's jar-verified model; 595 effect frames match it pixel for
  pixel. Contract `trainman/mobile-effects-v1`, tests and `trainman_effects_probe`.

### Fixed
- The title screen is now the jar's: the logo is composed by the chapter's title effects (it was
  the raw sheet of logo pieces), with the copyright line, blinking PUSH ANY KEY and the jar's menu
  window; the cursor starts on Load Game when a save exists. Pixel-exact with the original jar
  (JVM oracle) in Chapters 1, 3, 4, 5 and Gladiator Hall, apart from the font.

## [0.0.13] - 2026-12-21

### Fixed
- Map layers without their own tileset (header tileset -1) are drawn from the other slot; the
  forest's tree layer and the holes it covers (e.g. Chapter 1 map 300) now show.
- A map load clears the screen shake (`method_314`), so the Forest Path rumble no longer carries on.
- The debug battle continue performs the jar's battle return: a mode-3 keep reload of the map
  (charas stay, bank 2, triggers and event stacks cleared, scripts continue from load mode 3).

### Added
- Animated map chips (`method_359`) with the field frame counter (`field_319`).

## [0.0.12] - 2026-12-21

### Added
- `BUILDING.md`: step-by-step Windows (MSVC) and Linux builds, running, packaging, releasing.
- Release packaging (`tools/trainman/package_release.py`, `packaging/`): Windows x64 zip, Linux
  x86_64 tar.gz and AppImage with a launcher, the font, licences and an empty `game` folder; no
  game files.
- GitHub Actions (`.github/workflows/release.yml`): MSVC and GCC builds with CTest on every push
  and pull request; tagged versions publish the packages as a GitHub release.
- Docs: jar ground-truth findings for the battle port (oracle title sequence, intro key-handling
  question, the intro's blue background) in BATTLE.md and HANDOFF.md.

### Known issues
- The title logo is drawn wrongly (broken letters, a stray block after the subtitle).
- Some map layers are missing (for example a black cell on the forest map) and the screen keeps
  shaking where the original does not.
- No battles (a notice offers a labelled debug "continue as if won"), no music or sound, no field menu.

## [0.0.11] - 2026-12-21

### Added
- Battle actor (`class_17`) and resolution routines (`mbattle::Math`: physical damage, normal
  attack, spells, magic hit, ability damage, statuses, side modifiers, target lists), ported
  from FFOracle's jar-verified model.
- `trainman_battle_math_contracts`: FFOracle's 90 Mobile battle vectors (jar outputs on synthetic
  actors) replayed with 0 mismatches; `tools/trainman/convert_battle_vectors.py`.
- `docs/trainman/BATTLE.md`: battle port plan and status.

## [0.0.10] - 2026-12-21

### Added
- Native boot_data record tables (`mdata::read_tables`): items, magic (version 6 and 8),
  abilities, commands, jobs, §6, monsters, levels, chapters, magic tree; verified per record
  against FFOracle by `verify_native_assets.py`.
- Party state and progression (`mparty::GameState`, `MemberStatus`, `Progression`):
  SetJobStatus, SetMemberEquipStatus, abilities, AddAp (FFOracle jar-verified model), New Game
  from chara_set (`method_860` + `method_932`).
- `trainman_party_probe` and `tools/trainman/verify_party.py`: New Game compared with the
  original jar under FFOracle's JVM oracle (7,000 member fields, 0 mismatches).
- Scratchpad chapter id (`Chapter::chapter_id`, byte 8).
- Field ops 0x10/0x11 (member HP/MP), 0x12 repair, 0x13 full heal.

### Changed
- The field's party is the shared `mparty::GameState`; gil is per inventory side.
- ftsave v3 stores the whole party state; v1 and v2 saves are refused.

### Fixed
- New Game starts with the chapter's leader in slot 0 (0.0.8 started with an empty party).

## [0.0.9] - 2026-12-21

### Added
- Native GIF (LZW, interlace, first image) and uncompressed 1/4/8-bit BMP decoding with
  DoJa's transparent index 0 (`decode_gif`, `decode_bmp`, `render_indexed`); picture-pack
  GIF entries with palette variants (Chapter1/Online monsters) through `pack_entry_image`.
- `trainman_asset_probe --jar` reports the jar's GIF/BMP pictures; `verify_native_assets.py`
  compares them and no longer skips GIF pack entries.
- Synthetic GIF/BMP contracts in `trainman_native_asset_contracts`.

## [0.0.8] - 2026-12-21

### Added
- Native Mobile field runtime (`trainman_mobile_field`), ported from the decompiled `class_10`:
  event scheduler (stacks, waits, trigger queue, blocking-frame drop), ~45 opcodes, map loads
  with the load-mode bank clears, map changes, charas (player, wander, command lists,
  collision `method_263`), message window, text boxes, fades, flash, shake, auto-scroll, far
  backdrops, party add/remove (`class_20`), name-input and battle hand-offs.
- 3D view (op 0x42) with FFOracle `world_map.py` geometry: sphere-bent ground, view cone, fog
  (op 0x6e), billboards; software affine rasteriser.
- `trainman_mobile_field_contracts` (synthetic chapter) and `trainman_mobile_field_probe`.
- Name entry and battle notice screens in `fftrainman_game`; the battle notice offers a
  labelled debug continue (as if won) or a return to the title.
- `docs/trainman/MOBILE_FIELD_RUNTIME.md`.

### Changed
- New Game runs Chapter 1 natively to free play on the 3D world map instead of stopping at a
  3D notice. Prototype Map uses the same runtime with a debug party.
- Native saves are version 2 (layer, gil, party slots and members, return point); loading uses
  the continue load (mode 2). Version-1 slots are refused.
- Saving is allowed only while the field is idle (`Field::can_save`).

### Fixed
- MapChange operands are map, layer, x, y, dir (0.0.5 read map, x, y, dir, mode); flag 0x800 is
  not the 3D switch; WaitKey waits on a key mask; kind 5 starts at pc 0; common events take part
  in the trigger scan.

### Removed
- The 0.0.5 story runner (`story.hpp/.cpp`, `trainman_story_probe`,
  `tools/trainman/verify_story.py`).

## [0.0.7] - 2026-12-18

- Add explicit `--field-references DIR` support to the field and game shells.
  Reviewed local PNGs can supply missing field sheets only. Native entries
  retain priority. Check the scratchpad, sheet, palette, record, PNG checksum
  and sprite bounds, report usage and block scene export in this mode.

## [0.0.6] - 2026-12-18

- Publish the GPL-3.0-or-later license for original code and credit the research, engine and third-party components.

## [0.0.5] - 2026-12-15

### Added
- `fftrainman_game` and `Run FFTrainman.cmd`: a title screen (original logo, New Game, Load
  Game, Options, Prototype Map), a pause menu in the field, native save slots and an options
  screen. See `docs/trainman/TITLE_AND_SAVES.md`.
- New Game runs the chapter's real start scripts (`foundation/src/story.cpp`): map 0, the
  common-event pack, text boxes, fades, waits, calls, variable and flag opcodes and
  `MapChange`. Chapter 1 reaches map 101 and then stops at a notice because that map is 3D.
- `trainman::save` (`FTSAVE01` slots and `FTOPT001` options, CRC-checked, written
  atomically; never touches the Mobile save slots).
- `Walker::place`, `PanelFont::line`, `NativeSceneRequest::help_text`.
- `trainman_story_probe` and `tools/trainman/verify_story.py` (FFOracle differential:
  49-command Chapter 1 opening, trace, MapChange and variables agree) and the
  `trainman_story_contracts` CTest group.

### Changed
- Saves and options are git-ignored (`/saves/`, `*.ftsave`, `*.ftopt`).

## [0.0.4] - 2026-12-14

### Fixed
- Walking skipped the first walk frame and flashed the standing pose at the end of each
  tile (the held-key loop moved and ticked together, and the pose was keyed to step
  progress). The pose now comes from the decoded walk clock: four frames of two ticks,
  running continuously across steps in one direction, with the finished step staying
  drawn until the next update.

### Changed
- A tile now takes 7 ticks (was 4) with positions `16*n/7` px, per the decoded Mobile
  walk duration (`field_constant[56]`). `Walker::ticks_per_tile` is the single constant;
  headless replays use it.

### Added
- `tools/trainman/verify_walk_cadence.py` compares the cadence constants and pose
  sequence with FFOracle on all six chapter dumps (all agree).

## [0.0.3] - 2026-12-14

### Fixed
- MSVC builds now compile the foundation with `/utf-8`. Without it, BOM-less UTF-8
  sources were read in the ANSI code page, mangling `u8""` literals and failing three
  `trainman_native_asset_contracts` checks on Windows (CP932 replacement, font
  advances, wrap width). Confirmed 16/16 CTest on Windows afterwards.

## [0.0.2] - 2026-12-14

### Added
- Native C++ readers for recovered Mobile chapters: boot_data sections, map and chip
  pack directories, map records, `capk.dat`, `cpk` tilesets, `ic` picture packs with
  palette variants, `class_18` field animations, `chara_set.dat`, field and system text,
  CP932 decoding and `<tag N>` expansion (`trainman_mobile_assets`).
- `trainman_asset_probe` and `tools/trainman/verify_native_assets.py`: item-by-item
  comparison with FFOracle on all six dumps (zero mismatches), `sysmes.dat` and
  53,024 CP932 samples. Record: `docs/trainman/contracts/doja-native-assets-v1.json`.
- `fftrainman_field --sp CHAPTER.sp [--map ID] [--jar JAR] [--font TTF] [--write-scene OUT]`
  builds the field scene in C++ at startup; no Python or offline bundle needed.
- `Run FFTrainman Chapter 1.cmd`: Lux Village (Chapter 1, map 500) from the user's files.
- Member-name tags in dialogue resolve to default `chara_set` names (MEDIUM).
- `tools/trainman/verify_native_scene.py`: native bundles compared with the offline
  preparer (identical content on eight maps). Record: `doja-native-scene-v1.json`.
- `trainman_native_asset_contracts`: asset-free CTest group for the new readers.
- Vendored `stb_truetype.h` 1.25 (pinned commit and SHA-256) for native text panels;
  the build copies PixelMplus12 and its licence beside the field executable.
- `HANDOFF.md` as FFTrainman's own continuation entry point.

### Changed
- FFOracle pin moved from `b913dbef` to `ead8b2c5`; the Mobile models differ only in
  documentation. Earlier evidence records keep their revision.
- `prepare_field.py` gains `--output` and opt-in `--expand-member-names`.
- README, charter, roadmap, provenance, build and field documentation describe the
  current state, including the audio work they were behind on.
- Window titles use the version constant.

### Moved
- FFSeraph's root `CURRENT.md`, `HANDOFF.md` and `CHANGELOG.md` to
  `docs/FFSERAPH_BASELINE_*.md`.

## [0.0.1] - 2026-11-30 to 2026-12-03

Summarised from the git history.

### Added
- Independent private repository with pinned FFSeraph ancestry; provenance rules,
  charter and roadmap.
- Inventory of the supplied Mobile recovery set and original-JVM smoke runs.
- DoJa Rand verified against original bytecode (4,470 calls).
- Bounded JAR/JAM/SP container inspection with native ZIP/DEFLATE.
- Android leftover MFi audit (incomplete set; Android audio stays disabled).
- Native MFi layout, event decoding, bounded loop dispatch, tempo timeline, note
  routing, channel volume, pitch bends and pan; diagnostic WAV and SDL2 preview.
- Walkable SDL2 field prototype for Chapter3 map 102 from offline-prepared bundles.
- Bounded field event runner with eight opcodes (seven verified in narrow scope).
- Read-only field menu from a Chapter3 save-slot snapshot.
- Local checkpoint format and the original Weather Station Survey demo.
