# Title screen, New Game, saves and options

Audit snapshot: 2026-12-21, FFTrainman 0.0.10. Executable: `fftrainman_game`
(`foundation/src/game_sdl.cpp`); launcher `Run FFTrainman.cmd`.

Confidence labels: HIGH / MEDIUM / LOW; M-ASSET = agrees with FFOracle on the supplied dumps;
ENHANCEMENT = FFTrainman's own design, not original behaviour. Nothing here is M-VERIFIED
(no original Mobile execution of this code).

## Screens

| Screen | What it does | Evidence |
| --- | --- | --- |
| Title | Logo, New Game, Load Game, Options, Prototype Map | Logo M-ASSET; layout and menu ENHANCEMENT |
| New Game | Runs the chapter through the native Mobile field runtime (below) | Runtime HIGH/MEDIUM per [MOBILE_FIELD_RUNTIME.md](MOBILE_FIELD_RUNTIME.md) |
| Name entry | Shown when a script asks for a name (op 0x6c); type a name or keep the default | ENHANCEMENT (the `class_5` screen is not ported) |
| Battle notice | Shown when a script starts a battle (op 0x50): debug continue or back to title | ENHANCEMENT; no battle system |
| Load Game | Three native slots; damaged / other-chapter slots are refused | ENHANCEMENT |
| Options | Window scale (auto, 1x-6x), fullscreen, help panel, language (ja/en) | ENHANCEMENT |
| Pause (Esc / Tab in play) | Resume, Save (only while the field is idle), Options, Back to title | ENHANCEMENT |
| Prototype Map | The runtime on map 500 with member 4 as a debug party | ENHANCEMENT start; runtime as New Game |

Keys: arrows/WASD move and move the cursor; Enter/Z/Space confirm and talk; X/Backspace is the handset's
cancel soft key in play; Esc/Tab open the pause menu;
F11 fullscreen; F10 quit. Japanese is the default; the language option only changes
FFTrainman's own UI strings (game text stays as recovered).

## Title picture

`img_etc.dat` entry 1 (216x168 `ic` picture). Chapter 1 does not carry it; Chapters 3, 5 and
Gladiator Hall do and are pixel-identical (CRC32 1898281498), so the launcher looks in the
selected `.sp` first and then in sibling `.sp` files. Without any, a text title is shown.
Background: black (MEDIUM; the Java title drawing was not compared pixel by pixel).

## New Game

Party state at New Game: `method_860` + `method_932`, jar-verified ([PARTY_STATE.md](PARTY_STATE.md)).

HIGH (Java + data): New Game is `class_20` state 2 case 0 → `class_10.method_176(start map)`; the
start map is boot section 0's `field_943`, 0 in all six dumps, loaded with mode 0 and the header
entry. From there everything is the chapter's own scripts running in the native field runtime
([MOBILE_FIELD_RUNTIME.md](MOBILE_FIELD_RUNTIME.md)). In Chapter 1 that is the intro text, the
airship flight (map 101, 3D), the forest (100), Falgabard (200), the world map (1) and the Forest
Path (300), with three name inputs and the first battle. Past the battle notice's debug continue,
the party reaches free play on the world map.

0.0.5's "stops at the 3D wall" notice and its `story.cpp` runner are gone; that runner had the
MapChange operands, WaitKey and the trigger scan wrong (see the runtime spec's corrections).

## Native save and options files (ENHANCEMENT)

These are FFTrainman-defined files in the saves folder (`saves` beside the working folder
via the launcher, `--saves DIR` to change). They never touch the Mobile `.sp` save slots and
are git-ignored.

- `slot1.ftsave` .. `slot3.ftsave`: `FTSAVE01`, u16 version **3**, chapter CRC32 (of the `.sp`),
  map, layer, x, y, facing, steps, 15 Hz ticks, unix time, all five event variable and flag banks
  (sizes checked), bank 5, the whole party state (every MEMBER_STATUS field of 20 members, both
  sides' slots, gil, inventories, learned magic/abilities, unlocked jobs, memory pool, chapter
  caps; [PARTY_STATE.md](PARTY_STATE.md)), the return point (op 0x5e), trailing CRC32. Slots,
  sides, jobs, equipment and ability counts are range-checked on load. Saving is allowed only from the pause menu
  while the field is idle (free mode, no blocking event, message, fade, menu or map change).
  Loading uses the continue load (mode 2: clears flag bank 0 and variable banks 0 and 2, queues
  trigger 31), so per-map setup such as event 261's 3D switch runs again. Older files (v1:
  0.0.5-0.0.7, v2: 0.0.8-0.0.9) are refused and shown as damaged. Any structural error or checksum mismatch
  marks the slot "damaged"; the file is never partly loaded.
- `options.ftopt`: `FTOPT001`, scale, fullscreen, help panel, language, CRC32.
- Writes go to `*.tmp` first and are renamed over the old file.

Not saved: NPC positions, battle state.

## Limits and verification

- Verified here: 17 CTest groups on Linux (`trainman_mobile_field_contracts` pins the scheduler,
  map-load, message, fade, party, hand-off and save rules), headless SDL smoke runs of title, New
  Game through the name inputs and the battle notice to the world map, save there, load back
  (3D restored), walking and collision. These need the retail inputs and are not in CTest.
- Not verified: MSVC/Windows build of this change, interactive play, real-time pacing.
