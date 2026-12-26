# FFTrainman handoff

Entry point for anyone continuing FFTrainman, human or agent. Updated 2026-12-26
for **0.0.46**. Original code is now GPL-3.0-or-later. See [NOTICE.md](NOTICE.md). Rules for changes are in [AGENTS.md](AGENTS.md).

0.0.46 (ENHANCEMENT, console updater). Give Nintendo workers larger stacks and keep Wii U exception handling separate per thread. No game timing or RNG change.

0.0.45 (ENHANCEMENT, console updater). Use the portable monotonic timer for TLS and verify downloaded bytes from storage before installation. No game timing or RNG change.

0.0.44 adds console updates for the Mobile player (ENHANCEMENT, based on 288c7b0). Options → Updates selects stable, preview or off. See console_update/README.md. Synthetic manifests, local files and controller actions exercise update selection and installation. The updater consumes no game RNG and pauses the 15 Hz simulation during prompts. No original Mobile execution or physical console verification.

0.0.43 fixes template deduction for the New 3DS integer ABI. Revival still consumes one random draw and clamps the result to at least one HP.

0.0.42 verifies the no-layout name screen using the bundled font and exact yellow pixels for OK, I, No and Yes. The name test uses the synthetic chapter only. The 3DS fixes retain the camera mask and wrapped gil limits. The macOS check requires both binary architectures.

0.0.41 adds experimental homebrew packages using the pinned FFSeraph SDL platform drivers. The player still runs Mobile code. See PORTS.md for data locations. The test target is compilation and archive validation. No timing or RNG change is intended.

## Portable player and name entry

The 0.0.40 Mobile changes are ENHANCEMENT. See [PORTS.md](docs/trainman/PORTS.md) for SDK builds,
controls and device checks. The Windows SDL dummy run passed 28 tests. The no-JAR name test selects
I, accepts SolI via the right soft key and confirms Yes. Isolated synthetic tones exercise the
lead timbre. No original Mobile execution, game RNG changes or change to the 15 Hz update clock.
Device playback, controller mappings and timings still need hardware tests. Keep Android audio off.
The rebuilder now checks the pinned FFOracle checkout before modifying its output.

## Reviewed field reference contract

Version 0.0.7 builds on `8e2f089` for the DoJa field prototype.
This optional presentation feature is an ENHANCEMENT. Treat any Android
stand-ins as A-FALLBACK. No original Mobile execution or M-VERIFIED claim.
There is no game RNG consumption or change to frame timing. Local I/O and PNG
decoding occur during scene construction. No battle, audio or menu changes.

The two SDL shells default to native only. With `--field-references DIR`,
an empty or out-of-range positive chpk entry may use a trusted FFOracle
receipt named `<spCRC>-<entry>-<palette>-<record>.ftref`. The two UTF-8
lines (LF) are `FTREF1 reviewed <spCRC> <entry> <palette> <record> <pngCRC>`
and an absolute local PNG path. CRCs are unsigned decimal CRC-32 of the entire
files and detect accidental changes. They provide no authentication. Trust only
your own reviewed directory. Review status and catalog locks are checked by
FFOracle at link creation. Withdraw obsolete links manually.

The runtime checks the receipt, CRCs, image limits and every slot-zero
rectangle before rendering. Other slots and invalid references fail closed.
Native entries, including undecodable ones, take precedence. External links
used appear in the scene report and console. The field shell rejects scene
export with this switch. Synthetic contracts use a one-pixel sample and
exercise priority, opt-in, stale data and bounds. Actual character identity
and in-game visual quality still require human review.

## What FFTrainman is

A native C++17 reference engine for the original DoJa (feature phone) Final Fantasy
Legends, running the user's own recovered JAR and scratchpads. It shares history with
FFSeraph (the Android engine) but is versioned and verified independently. FFOracle
(`sourmelee/FFOracle`) is the read-only research source; its Mobile models are
jar-verified through its JVM oracle. Nothing in FFSeraph or FFOracle is edited from here.

## Where it stands

| Area | State | Confidence |
| --- | --- | --- |
| Asset decoding | Native: maps, chips, tilesets, `ic`, GIF and BMP pictures (monsters, jar UI bitmaps), field animations, character sets, text, tags, boot_data record tables | M-ASSET, zero mismatches on six dumps |
| Battle | In progress: battles play to their end with Fight, spells, items, hand changes and status effects — layers 1, 2, 3a, 3b-1..3b-4, 3c, 3d done, every battle-script op ported (op 61, a guest joining, in 0.0.33). [BATTLE.md](docs/trainman/BATTLE.md) | **M-VERIFIED** (JVM oracle) on Chapter 1 and on battles of Chapters 3, 4, 5 and the Gladiator Hall |
| Party state and progression | `mparty::GameState` / `MemberStatus` (class_7), SetJobStatus/equipment/abilities/AddAp, New Game members from chara_set | New Game **M-VERIFIED** against the jar (7,000 member fields, 0 mismatches, 5 chapters); progression HIGH (FFOracle jar-verified model); [PARTY_STATE.md](docs/trainman/PARTY_STATE.md) |
| Field | Scene built at startup from any 2D map; provisional collision (layer-0 pass bits); 15 Hz walk; camera | Scene M-ASSET; movement/collision HYPOTHESIS |
| Mobile field runtime (`mobile_field.cpp`) | Native port of `class_10`: event scheduler with call stacks and waits, every opcode the six dumps use, map loads and changes, charas (player, wander, command lists, collision), message window, fades, shake, far backdrops, 3D view (op 0x42), party add/remove, name input and battle hand-offs | **M-VERIFIED** on every update of tours through all maps of Chapters 1, 3, 4 and 5 ([MOBILE_FIELD_RUNTIME.md](docs/trainman/MOBILE_FIELD_RUNTIME.md), [LATER_CHAPTERS.md](docs/trainman/LATER_CHAPTERS.md)); 3D pixels not compared |
| Original save slots (`mobile_saves.cpp`) | The 4,450-byte slot read and written, the slot list's view, a chapter started from another chapter's clear save, the recommended level | **M-VERIFIED**: 612 cases against the jar, the written image byte for byte ([MOBILE_SAVES.md](docs/trainman/MOBILE_SAVES.md)) |
| Events (older `field_events`, used by `fftrainman_field`) | 8 opcodes (0x00 0x04 0x32 0x36 0x3D 0x3F 0x57 0x6B) | 7 opcodes M-VERIFIED (narrow) |
| Dialogue | Field and system text; `<chaN>` resolved from `chara_set` names | MEDIUM for names |
| Menus and shops (`mobile_menu.cpp`) | Native port of `class_5`: main menu, jobs, abilities, items, magic, equipment, status, formation, options, help, shops, party chooser, name entry, the dialog; in the game | **M-VERIFIED** frame by frame against the jar (state, strings, pixels outside glyphs, sounds); [MOBILE_MENU.md](docs/trainman/MOBILE_MENU.md) |
| Playthroughs (`story_probe.cpp`): Chapters 1, 3, 4, 5, each from the clear save before it | An explorer plays each chapter to its end with the real field and battle code; ten orders of each, 128.2 million frames, 186,768 battles, nothing stops | Probe (no frame comparison), [STORY_PROBE.md](docs/trainman/STORY_PROBE.md) |
| Older read-only menu (`fftrainman_field`) | Chapter3 save-slot snapshot prepared through Python + JVM | Values HIGH, UI ENHANCEMENT |
| RNG | DoJa Rand | M-VERIFIED |
| Audio | In the game: class_1 port + streaming MFi player (FM approximation); title, field, battles. [AUDIO.md](docs/trainman/AUDIO.md) | Battle sound calls **M-VERIFIED** (JVM oracle); field opcodes synthetic; timbre unverified |
| Title, New Game, saves, options | `fftrainman_game`: the logos, the title, the soft key labels; New Game runs Chapter 1 natively through the 3D airship flight, the forest, Falgabard and three name inputs to free play on the 3D world map; 3 native save slots (format v4: party included, the original slot image inside); New Game in Chapters 3-5 from a clear save; Load Game from the dump's own slots; options; pause menu | Runtime as above; UI/save format ENHANCEMENT |
| 3D renderer | Ground sphere, view cone, fog, billboards (FFOracle `world_map.py` geometry); software affine raster | Geometry HIGH (FFOracle JVM numbers), raster MEDIUM |

Default first playable target: **Chapter 1** (Prologue/Dawn dump, app-data version 6),
starting from Lux Village (map 500). In Lux Village 11 of 21 villager scripts run on
the current opcodes.

## Build and run

Windows (MSVC, SDL2 via `tools/trainman/prepare_sdl2.py`):

```powershell
cmake -S . -B build-field -DTRAINMAN_WITH_SDL2=ON "-DSDL2_DIR=$((Get-Location).Path)/local/deps/SDL2-2.32.10/cmake"
cmake --build build-field --config Release
ctest --test-dir build-field -C Release --output-on-failure
& '.\Run FFTrainman.cmd'        # title screen
& '.\Run FFTrainman Chapter 1.cmd'   # straight into Lux Village
```

Linux also builds and passes all 27 CTest groups (GCC 13, system SDL2 2.30):
`cmake -S . -B build -DTRAINMAN_WITH_SDL2=ON && cmake --build build -j && ctest --test-dir build`.
Use `SDL_VIDEODRIVER=dummy` with `--smoke --replay ... --capture x.bmp` for headless runs.

Inputs live outside the repository: `..\Mobile\Final_Fantasy_Legends.jar` and
`..\Mobile\Scratchpads\*.sp`. Generated output goes under ignored `local/`.

## Verification commands

| What | Command (from the repository root) | Needs |
| --- | --- | --- |
| Synthetic contracts | `ctest --test-dir build-field -C Release` | nothing |
| Native decoding vs FFOracle | `python -B tools/trainman/verify_native_assets.py --oracle ../FFOracle --mobile ../Mobile --probe <build>/trainman_asset_probe --output local/native-assets` | Python, clean FFOracle at the pin |
| Native scene vs offline preparer | `python -B tools/trainman/verify_native_scene.py --oracle ../FFOracle --mobile ../Mobile --field-app <build>/fftrainman_field --output local/native-scene` | + Pillow, SDL2 build |
| New Game party vs the original jar | `python -B tools/trainman/verify_party.py --oracle <clean FFOracle at the pin> --mobile ../Mobile --probe <build>/trainman_party_probe --output local/party` | + JDK 11+, the research decompile folder (for the jar index) |
| Mobile field run on a real dump | `<build>/trainman_mobile_field_probe ../Mobile/Scratchpads/Chapter1.sp ../Mobile/Final_Fantasy_Legends.jar <font.ttf> 0 4000` (env `TRAINMAN_SKIP_BATTLES=1`, `TRAINMAN_FIELD_TRACE=1`; optional `key_every frames_dir frame_every` for BMP frames) | retail inputs |
| Menus and shops vs the original jar | `python -B tools/trainman/verify_menu.py --oracle ../FFOracle --game ../Mobile --native <build>/trainman_mobile_field_probe --font <font.ttf> --out local/menu --fuzz 1:400` (`--script`, `--setup`, `--map`, `--reopen`; see its docstring) | + JDK, Pillow, the research decompile folder |
| Chapter 1 played through natively | `<build>/trainman_story_probe ../Mobile/Scratchpads/Chapter1.sp ../Mobile/Final_Fantasy_Legends.jar --heal --level 30 --sustain --teleport 3` (8 s to about a minute; `--order S` for another route) |
| Save slots and chapter starts vs the original jar | `python -B tools/trainman/verify_saves.py --oracle ../FFOracle --game ../Mobile --native <build>/trainman_party_probe --out local/verify/saves --fuzz 40` (about a minute) | + JDK, the research decompile folder |
| Another chapter's field vs the jar | `python -B tools/trainman/verify_field.py ... --chapter Chapter4 --slot 0 --keys walk --tour 30:120:MAP,MAP,...` (`--inherit Chapter3:0 [--raise]` starts the chapter from a save instead) | as the field comparison |
| Another chapter's battle vs the jar | `python -B tools/trainman/verify_battle.py ... --chapter Chapter5:0 --formation 37` (`--inherit Chapter3:0` for the party a save brings) | as the battle comparison |
| Logos vs the original jar | `python -B tools/trainman/verify_logo.py --oracle ../FFOracle --game ../Mobile --native <build>/trainman_logo_probe --out local/verify/logo` | + JDK, Pillow, the research decompile folder |
| Screen change vs the original jar | `python -B tools/trainman/verify_screen_change.py --oracle ../FFOracle --game ../Mobile --native <build>/trainman_screen_change_probe --out local/verify/screen_change` |
| RNG, field events, import, audio | see RNG_VERIFICATION, FIELD_EVENTS, IMPORTER, AUDIO, MFI_* in `docs/trainman/` | + JDK for JVM comparisons |

FFOracle pin: `ead8b2c51698c78e43f06dcc869d0515239a8cd4` (`PIN` in
`tools/trainman/mobile_oracle_smoke.py`). Python tools refuse any other revision or a
dirty checkout; use a separate clean clone if the active one has edits.

## Direction and permissions (Jack, 2026-12-21)

- FFTrainman is to the Mobile (i-mode) version what FFSeraph is to Android: a complete C++
  reimplementation with every function decoded, backward-compatible with the `.sp` chapters, later
  able to recreate the missing chapters from Android data and to run English (and other)
  translations taken from the Android texts.
- The jar may be decompiled (CFR) and read as the authority; the decompiled source is never
  committed anywhere.
- FFOracle may be edited, committed straight to its `main`, to build the 1:1 Android-Mobile data
  and asset mapping (two-way conversion) for FFTrainman, FFSeraph and the preservation effort.
- Order: visible bugs, then battles, then audio as a native MFi/MLD synthesizer (snd.dat).
- Tags cannot be pushed from Claude's environment: releases need a tag pushed by Jack.

## Latest results (0.0.39)

- The game can be played in English ([ENGLISH.md](docs/trainman/ENGLISH.md)): a pack keyed by the Japanese text, made by FFOracle's `ffd/bridge/language.py`, looked up in `trainman/language.hpp`. Nothing changes without it.
  To look at screens: `TRAINMAN_LANGUAGE=english.ftlang` with `verify_menu.py --keep`, the field probe or the battle probe. New system texts that are too long go into FFOracle's `data/phone_texts.json`.
- Next: a player's test of the rebuilt chapters and of the English texts; pictures with words; French (the pack exists, `tools/bridge.py texts --language fr`, without the phone's own texts). Open: the jar's own save screens, 3D pixels, the server screens.

## Results (0.0.38)

- Players rebuild the lost chapters themselves: Title > Story select > "Rebuild the lost chapters..." starts `rebuilder/chapter_rebuilder` with the folders filled in ([LOST_CHAPTERS.md](docs/trainman/LOST_CHAPTERS.md)). CI packs it from
  FFOracle at `packaging/rebuilder/fforacle.json` (`tools/trainman/build_rebuilder.py`); that commit is separate from the research pin of the verification tools. The packed program writes the same bytes as FFOracle's source (13 of 13 files).
- Story select, `--game FOLDER`, the remembered chapter (`saves/chapter.txt`), Load Game across chapters.
- Decisions (owner, 2026-12-25): unreviewed monster drafts may be used in rebuilt chapters; the English texts are next.
- Releases: the workflow publishes on a `v*` tag only, and that tag is pushed by the owner.

## Results (0.0.37)

- All nine rebuilt chapters are played to their ends and equal the original program: every map, 1,095 battles without an exception, 61 battles pixel by pixel ([LATER_CHAPTERS.md](docs/trainman/LATER_CHAPTERS.md)).
- **Fight the battles, do not only watch them**: `verify_battle.py` with `--keys` (a pressing player) and `--poke FRAME:ACTOR:696=HP` (weak monsters) found six faults in the battle port that
  no battle without a player showed ([BATTLE.md](docs/trainman/BATTLE.md), "Found by fighting"). The research decompile is another build than the jar in places; the jar's bytecode decides.
- Next: the English texts. Open: the jar's own save screens, 3D pixels, the server screens.

## Results (0.0.36)

- The rebuilt chapters run in the original program: `verify_field.py --chapter R02 --inherit ... --raise --keys walk --tour ...` enters every map of each (LATER_CHAPTERS.md, "Against the original program"). This found faults in the
  builder (FFOracle, `ffd/bridge`), which stopped the phone, and three in FFTrainman, all fixed.
- The Finale's open world works across chapter files ([OPEN_WORLD.md](docs/trainman/OPEN_WORLD.md)).
- Next: battles of the rebuilt chapters against the jar, and the English texts. Open: the jar's own save screens, 3D pixels, the server screens.

## Results (0.0.35)

- Chapter files up to 4 MiB are read (`doja::scratchpad_limit`). FFOracle (0.58.0 and later) rebuilds the nine lost
  chapters from Android's data (`tools/bridge.py build lost`, its `docs/development/bridge.md`); eight of them
  are larger than a phone's 800,000 bytes. The original jar reads all nine (1,018 maps, tables, pictures).
- Dragoon, Memorist, Paladin and the Ending run to their end with the story probe (LATER_CHAPTERS.md,
  "Rebuilt chapters"); the others stop without an error where the probe finds no next step. They are reconstructions, not originals: never
  use them as evidence for the original's behaviour.
- Next: those open routes, and the English texts. Open: the jar's own save screens, 3D pixels, the server screens.

## Results (0.0.34)

- The two logos before the title are ported and equal the jar (12 runs, 817 frames, every pixel;
  `verify_logo.py`, contract `trainman/logo-v1`).
- The soft key labels of every ported screen are ported, shown in a strip under the picture and equal
  to the jar's in every frame compared (contract `trainman/soft-keys-v1`, TITLE_AND_SAVES.md). The
  comparison found one fault: the abilities and equipment screens ran in the frame in which entering
  them opens a dialog.
- The routes that got stuck are traced: both causes were in the explorer, not in the engine. All forty
  runs (Chapters 1, 3, 4 and 5, ten orders each) reach their end (STORY_PROBE.md, "Stuck routes").
- In battles C (the whole-party or whole-group target), Q and P (the pause) now reach the battle; they
  were not passed on before.

## Results (0.0.33)

- Chapters 3, 4 and 5 equal the jar on every map (49,330 updates) and in the battles compared
  (docs/trainman/LATER_CHAPTERS.md, which lists the seven faults this found, all fixed).
- The original save slots are read and written byte for byte; a chapter starts from another chapter's
  clear save, in the library and in the game (docs/trainman/MOBILE_SAVES.md).
- Chapters 1, 3, 4 and 5 play through one after another with the story probe.

## Results (0.0.32)

- The screen change between states is ported (`class_20.method_1013`): bars close when a game
  starts from the title, close and open on the way back to the title. It equals the jar on three
  changes (41 frames: registers, the frame of the state change, every pixel;
  `verify_screen_change.py`, contract `trainman/screen-change-v1`, TITLE_AND_SAVES.md).

## Results (0.0.31)

- Items and spells with a field event equal the jar through the closing frame and the event's
  script: tent, cottage (world map), Teleport (dungeon with a return point) and three refusals;
  2,360 updates, no difference (MOBILE_MENU.md).
- The explorer can leave a dead end by Teleport (`--teleport 3`): ten orders reach the end of
  Chapter 1 without `--avoid`; the pocket of map 1804 is left by Teleport in four of them.

## Results (0.0.30)

- Chapter 1 plays natively from New Game to its end (map 2902) with `trainman_story_probe`, an
  explorer that walks to events, answers choices, fights every battle with the battle port and
  flees what weapons cannot hurt. Ten exploration orders (`--order 0..9 --heal --level 30 --sustain
  --avoid 2:8`) all reach the end: 39,188,288 frames, 160 of 163 maps, 36,077 battles (34,742 won,
  1,335 fled), no field error, no battle error, nothing skipped by the battle port
  (docs/trainman/STORY_PROBE.md, contracts/trainman-story-probe-v1.json).
- Found and fixed with it: an enemy with a death script never died (script op 255 in mode 3 must
  run `method_667`); formations 154 and 159 could not be won. Checked against the jar.
- It is a probe, not a proof: it shows that nothing stops, not that every frame equals the jar
  (that is what the field, menu and battle comparisons do). Its cheats are levels, healing after
  battles and full HP during them; equipment, magic and items are not used.
- Map 1804 entered from the second world map (event 8, reached by airship) puts the party at 11,45
  in a closed pocket of 73 cells without events; the return point (op 0x5e) is map 2 at 96,23 and
  Teleport is the way out (0.0.31). Maps 3000..3002 (from map 2517, event 6) were not reached.
- Without cheats the explorer loses early (formation 29 on map 702): it only uses Fight.

## Results (0.0.29)

- The original's menus run natively: main menu, jobs, abilities, items, magic, equipment, status,
  formation, options, help, shops (items, arms, magic), the party chooser and the name entry.
  They equal the jar on every compared frame (contract `trainman/mobile-menu-v1`,
  `tools/trainman/verify_menu.py`): registers, party, bag, every string's text / place / colour,
  every pixel outside the glyphs, the sounds. Seeded random walks cover each screen.
- The jar's build is newer than the research decompile; three small class_5 differences were found
  and follow the jar (MOBILE_MENU.md).
- The save row and the suspend save open FFTrainman's slot screen; "title" returns to the title.
  Soft key 1 (C) is the volume key in the field and the options; Q / E are the phone's 1 / 3.
- Field: opcodes 0x14..0x16 (waiting members, the party chooser), the closing frame of a menu also
  runs the field (as the jar's loop does).
- Not ported: the jar's own save screens (the screen change came in 0.0.32, the soft key labels in 0.0.34).

## Repository changes (0.0.28)

- FFOracle moved to `sourmelee/FFOracle` with the same commit ids; clone it to `../FFOracle`. Pass
  `--oracle ../FFOracle` to the verification tools. Evidence records keep the repository name they ran
  against. Inherited FFSeraph evidence scripts still name `../Python`, the frozen old checkout.
- Inherited captures with game graphics left the tree (earlier commits still contain them).

## Results (0.0.27)

- The field equals the original jar on every update of New Game's opening and of a tour through all 163
  Chapter 1 maps (about 22,400 updates: charas, events, variables, messages, RNG;
  contract `trainman/mobile-field-runtime-v2`, `tools/trainman/verify_field.py`). 2D screens equal the
  jar's pixels outside text glyphs.
- Every opcode Chapter 1 uses is ported, with the mode machine, choices, field effects, transitions,
  damage floors and the minimap. The oracle needs keys held *and* released (BATTLE.md, "Jar ground truth").

## Results (0.0.26)

- Field palette ops 0x27..0x29 (class_2 bank for slots 27..60, live-palette drawing); the
  intro's sheet palette equals the jar on 40 updates (contract `trainman/mobile-field-palette-v1`,
  `tools/trainman/verify_field_palette.py`).
- The game over: mode 1 after a defeat opens the title (the jar has no other game-over screen).

## Results (0.0.25)

- Battle layers 3b-4 and 3d: all battle-script ops but 61 (guest), action kinds 13 / 21 / 22 /
  23 / 29 / 32 / 33, the bottom message. Nine battles exact against the jar (contract
  `trainman/mobile-battle-layer3b4-3d-v1`); `verify_battle.py --poke` / `--member` reach scripted
  turns and party abilities. The 16 older records stay exact.
- Not reached by any record yet: ops 25, 52, 54, 56, 60, 105, 220 / 221 (summons), 250..253,
  kinds 13, 23, 29, 33.

## Results (0.0.24)

- Status side effects (3b-3): petrification, poison and its tick, confusion, sleep and paralysis
  exact against the jar (formations 171 / 40 / 130 / 7 / 175); regen, doom, stop and completed
  petrification ported but not reached.
- Next: 3b-4 (kinds 32 / 33, the battle-script palette / effect / show-hide / move ops), 3d (the
  bottom message), the field palette ops, the game over (main-loop mode 1).

## Results (0.0.22)

- The list screens (`mobile_battle_list.cpp`): spells, items, hands; an item, a spell and a hand
  swap exact against the jar (`verify_battle.py --bag`). Kind 10 now follows the jar build.
- Next: 3b-3 (status side effects: sleep / stop, poison, confuse / berserk, petrify, toad / mini;
  the automatic command; the battle-script palette / effect ops), 3d (the bottom message).
- `v0.0.22` was tagged but its Windows build failed (fixed in 0.0.23); tag `v0.0.23` for a release.

## Results (0.0.21)

- Audio (`mobile_sound`, `mobile_synth`, [AUDIO.md](docs/trainman/AUDIO.md)): the chapter's own
  snd.dat plays in the game — title, field scripts and battles. The class_1 port is M-VERIFIED for
  the battle's calls (eight battles, 319 jar events); the field opcodes are synthetic-only; the
  timbre is an approximation (two-operator FM per GM family), not the handset's.
- Next: 3b-2b (party magic / items, statuses), the bottom message (3d), the field palette ops.
- Tags `v0.0.16`..`v0.0.21` needed pushing by Jack.

## Results (0.0.20)

- The end of a battle (`mobile_battle_end.cpp`): victory, treasure, level-up and defeat battles exact
  against the jar to the hand-over (`verify_battle.py`, formations 6 / 186 / 85 / 218).
- The game returns to the field after a victory; after a defeat it shows a labelled notice and goes
  to the title (`class_20` mode 1, the game over, is not ported).
- Next: 3b-2b (the list screens: party magic and items, the status side effects), then the
  bottom message (3d), then the field palette ops 0x27..0x29.
- Tags `v0.0.16`..`v0.0.20` needed pushing by Jack.

## Results (0.0.19)

- Magic (`mobile_battle_magic.cpp`): monsters cast; three casting formations exact against the jar
  (`verify_battle.py --formation 155 / 191 / 186`).
- Next: 3c (victory `method_566` with the result window, defeat `567`, escape `568`, back to the
  field), then the list screens (party magic, items) and the status side effects.
- Tags `v0.0.16`..`v0.0.19` needed pushing by Jack.

## Results (0.0.18)

- Battle layer 3b-1: the command window, targets, the party's Fight with weapon swings, monster
  defeats; verified with key input on three battles to the victory (`verify_battle.py --keys`).
- Sweep: all 260 Chapter 1 formations with Fight on every command run 600 frames without an
  exception; 147 reach a monster's magic (kind 2, `method_767`) — next, with the list screens.
- Then 3c: the victory sequence (`method_566`, result window), defeat / escape, back to the field.
- Tags `v0.0.16`..`v0.0.18` needed pushing by Jack.

## Results (0.0.17)

- Palettes (`mobile_palette`, [PALETTE.md](docs/trainman/PALETTE.md)): 400/400 jar vectors.
- Battle layer 3a: monsters attack (Fight, hit, damage numbers, HP, KO); the whole battle state
  equals the jar on every frame of a monster's attack (`verify_battle.py --seed 18 --frames 130`).
- Next (3b): the command window (`method_571` / `582`; in the jar the ATB keeps running while it
  is open), party Fight (`method_766`), magic and items (`method_767`, `763`..`778`), the bottom
  message, victory / defeat / rewards. Then the field palette ops (the module is ready) and the
  MFi synth.
- Tags `v0.0.16` and `v0.0.17` needed pushing by Jack.

## Results (0.0.16)

- Battle layer 2 (`mobile_battle_vm.cpp`): the bsc.dat script VM, the scheduler, phase 0's
  message and phase 2's ATB. M-VERIFIED on two jar battles (`verify_battle.py --seed 20261221`
  and `--seed 18`): ATB every frame, 73 VM fields at the stop, screen outside text. The game now
  stops at the first command or action (`Battle::stop()`).
- Next: layer 3 = the command menu (`method_582` ...), action execution (`method_739`, the first
  step pushes `field_671`), damage and effects through `mobile_battle_math` / `mobile_effects`, the
  bottom message (`method_595`..`597`), victory / defeat / rewards; then the MFi synth.
- Tag `v0.0.16` still needed pushing by Jack (`v0.0.15` is released).

## Results (0.0.15)

- Battle layer 1 (`mobile_battle`, `mobile_ui`): start, setup, entrance and the battle screen,
  M-VERIFIED against the jar (`tools/trainman/verify_battle.py`: actors, state, RNG and 39 frames'
  battle area exact). The game shows real battles up to where the command window would open,
  then a debug win; skipped later-layer paths are named on screen (battle 150: its opening script).
- Next: layer 2 = the battle-script VM (`method_782` / `785`) and phase 2's ATB clock
  (`method_565`), then commands and actions, victory / defeat / rewards; then the MFi synth.
- FFOracle's clone moved past the pin (only non-`ffd/mobile` commits); verification uses a local
  clone checked out at the pin (`git clone --no-checkout` + `checkout <pin>`).

## Results (0.0.14)

- The Mobile effect engine (`mobile_effects`, class_12 / class_4 / class_18 / class_16 loop) is
  ported: 595 effect frames equal FFOracle's model; it is the base of the battle port.
- The title screen is the jar's: picture composed by the bank-7 effects (pixel-exact with the jar
  under the JVM oracle in 5 chapters), copyright, blinking PUSH ANY KEY, the jar's menu window.
  Smoke replays now begin with one key for PUSH ANY KEY. Details: docs/trainman/EFFECTS.md.
- Next: the battle port (class_16 / class_7 against the jar decompile), then the MFi/MLD synth.

## Results (0.0.13)

- Field rendering fixes from Jack's 0.0.12 test: layer 1 drawn from the other tileset slot,
  animated chips, shake cleared on every map load, battle return as the jar's keep reload.

## Results (0.0.12)

- Build guide `BUILDING.md`; release packages and CI (`.github/workflows/release.yml`): MSVC
  (windows-2022) and GCC (ubuntu-22.04) builds with CTest on every push; `v*` tags publish the
  Windows zip, Linux tar.gz and AppImage. The CI run is the first MSVC build of 0.0.8+ code.

## Results (0.0.11)

- Battle resolution routines (`mobile_battle_math`): the 90 FFOracle jar vectors replay with 0
  mismatches (new CTest `trainman_battle_math_contracts`, 18 groups).

## Results (0.0.10)

- Record tables: native boot_data tables agree with FFOracle on all six dumps (0 mismatches,
  version-6 magic included).
- Party state: `verify_party.py` runs the original jar's New Game (`j.o()V` = research
  `class_20.method_862`) under FFOracle's JVM oracle and compares every member field: 7,000
  fields + 50 party values, 0 mismatches (Chapter1, 3, 4, 5, Gladiator Hall).
- Correction: New Game starts with §0 `v951` in slot 0 (0.0.8 had an empty party).
- Field ops 0x10-0x13 (member HP/MP, condition repair, full heal) implemented; gil is per
  inventory side. ftsave v3 keeps the whole party state; v1/v2 saves are refused.
- 17/17 CTest; the Chapter 1 probe chain and the game smoke (New Game → world map, save,
  load, walk) are unchanged.

## Results (0.0.9)

- Native GIF/BMP decoding: `verify_native_assets.py` agrees with FFOracle on all six dumps
  with 0 mismatches (Chapter1 and Online now 11,761 values each, the 52 GIF monsters with
  4 palette variants included) and on the jar's seven GIF/BMP pictures. New synthetic
  contracts cover LZW, interlace, palette variants, 1/4/8-bit and top-down BMP, rejection.
- Battle port (next): the full `class_16` port was chosen. FFOracle's jar-verified models
  (tables, progression, battle math, bsc) take precedence over the research decompile,
  which is an older build than the jar (FFOracle `mobile_runtime.md`, `progression.py`).

## Results (0.0.8)

- 17/17 CTest on Linux GCC 13; the new `trainman_mobile_field_contracts` pins the scheduler,
  map-load, message, fade, party, name/battle hand-off and save v2 rules on a synthetic chapter.
- `trainman_mobile_field_probe` on the Chapter 1 dump: map 0 → 101 → 100 → 101 → 200 → 1 → 300
  → 1, reaching free play on map 1 at (66, 84) in 3D; 12,000 updates with no runtime error
  (with `TRAINMAN_SKIP_BATTLES=1` for the one battle).
- Headless `fftrainman_game` smoke: title → New Game → name inputs → battle notice (debug
  continue) → world map; save there, load back (3D restored via the continue load); walking
  collides with the world map's mountain chips as the data says.
- **Not built with MSVC, not played interactively, no audio, no battles, no menus.**

## Results (0.0.5)

- 0.0.5's `story.cpp` runner and `verify_story.py` are removed in 0.0.8: the runner had the
  MapChange operands, WaitKey and the trigger scan wrong (see the runtime spec).

## Results (0.0.4)

- Windows (MSVC, Release): builds clean; 16/16 CTest after the 0.0.3 `/utf-8` fix (reported by the owner; not re-run in the cloud workspace). 0.0.4 (walk cadence) is Linux-tested only.
- Walk cadence 0.0.4: `verify_walk_cadence.py` agrees with FFOracle on all six chapters; 16/16 CTest on Linux. Not eyeballed by the owner yet.

- Native decoding: Chapter1 11,189, Chapter3 9,174, Chapter4 9,837, Chapter5 8,820,
  Gladiator Hall 9,901, Online 11,189 agreeing values; 0 mismatches; 439 `sysmes`
  messages and 53,024 CP932 samples agree. [NATIVE_ASSETS.md](docs/trainman/NATIVE_ASSETS.md)
- Native scenes: Chapter1 maps 500, 501, 503, 400, 200, 600, 700 and Chapter3 map 102
  identical to the offline preparer in every decoded field; game-text glyphs identical.
  [FIELD_PROTOTYPE.md](docs/trainman/FIELD_PROTOTYPE.md)
- CTest 16/16 on Linux GCC 13. **Not yet rebuilt or run with MSVC on Windows.**

## Known limits and open questions

- No battle system (`class_16`): op 0x50 stops at a notice; the debug continue fakes a win
  without the post-battle map reload or rewards. The battle port is in progress (full port
  chosen); tables and party state are its foundation.
- No field menu, shops, choices (0x3b/0x3c) or item selection (the state they edit exists).
- Opcodes outside the implemented list stop the field with a named error (the notice shows it);
  field effect ops 0x25 / 0x26 are counted but skipped.
- Rendering: PixelMplus font and drawn window frames stand in for the jar's font and frame
  bitmap; DoJa's 3D rasteriser and billboard scaling are approximated (MEDIUM); animated chips
  and palette animation are not drawn; far-backdrop rects are LOW.
- Play time (target 11) is derived from updates; the handset clock is not modelled.
- Under FFOracle's JVM oracle the jar's intro does not get past map 0's WaitKey (mask 0x1f) with
  SELECT or digit 1, while FFTrainman's intro advances on confirm; see BATTLE.md "Jar ground truth".
  Unresolved: oracle input form vs a real difference in key handling.
- The intro's text layout: the jar left-aligns the lines after the first, FFTrainman centres them.
- FFOracle's `events.py` labels MapChange as map, x, y, dir, mode; the Java reads map, layer,
  x, y, dir. Recorded here; FFOracle is not edited from this repository.
- The older `fftrainman_field` shell (Lux Village / Chapter3 menu scene) is unchanged and still
  uses the 8-opcode event subset.
- Online dump: its `snd.dat` is a truncated ZIP; it otherwise mirrors Chapter1's data.

## Suggested next steps

1. Rebuild on Windows (MSVC) and play New Game to the world map; report anything that differs.
2. The battle system (`class_16`, full port): actors (`class_17`), the damage routines against
   FFOracle's `mobile_battle_vectors.json`, bsc VM (`method_785`), the turn loop
   (`method_553`), effects (`class_12`) and drawing (`method_555`). Jar-verify each layer with
   the oracle the way `verify_party.py` does.
3. Differential checks of the field runtime against FFOracle's JVM-verified Mobile models
   (`world_map.py`, `field_screen.py`, `field_vm.py` vectors) as native regression tests.
4. The field menu (`class_5`) with member stats, items and saves through the original flow.
5. The jar's own font and window bitmaps; palette ops 0x25-0x29; animated chips.

Park audio until the AUDIO.md completeness condition is met.

## Repository map

- `foundation/` — all FFTrainman code (`include/trainman`, `src`, `tests`).
- `tools/trainman/` — preparation, verification and test scripts.
- `docs/trainman/` — specifications and evidence; `contracts/` holds reviewed records.
- `third_party/` — vendored, pinned dependencies with SOURCE files.
- Everything else (`src/`, `tests/`, `launcher/`, `reports/`, `docs/*.md` outside
  `trainman/`) is inherited FFSeraph reference material, built only with
  `TRAINMAN_BUILD_INHERITED=ON`.
