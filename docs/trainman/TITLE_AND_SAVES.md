# Title screen, New Game, saves and options

Audit snapshot: 2026-12-15, FFTrainman 0.0.5. Executable: `fftrainman_game`
(`foundation/src/game_sdl.cpp`); launcher `Run FFTrainman.cmd`.

Confidence labels: HIGH / MEDIUM / LOW; M-ASSET = agrees with FFOracle on the supplied dumps;
ENHANCEMENT = FFTrainman's own design, not original behaviour. Nothing here is M-VERIFIED
(no original Mobile execution of this code).

## Screens

| Screen | What it does | Evidence |
| --- | --- | --- |
| Title | Logo, New Game, Load Game, Options, Prototype Map | Logo M-ASSET; layout and menu ENHANCEMENT |
| New Game | Runs the chapter's real start scripts (below) | Data/flow M-ASSET vs FFOracle; timing MEDIUM |
| Load Game | Three native slots; damaged / other-chapter slots are refused | ENHANCEMENT |
| Options | Window scale (auto, 1x-6x), fullscreen, help panel, language (ja/en) | ENHANCEMENT |
| Pause (Esc / Tab / X in the field) | Resume, Save, Options, Back to title | ENHANCEMENT |
| Prototype Map | The existing walkable field (default map 500) | As in [FIELD_PROTOTYPE.md](FIELD_PROTOTYPE.md) |

Keys: arrows/WASD move and move the cursor; Enter/Z/Space confirm; Esc/Backspace/X back;
F11 fullscreen; F10 quit. Japanese is the default; the language option only changes
FFTrainman's own UI strings (game text stays as recovered).

## Title picture

`img_etc.dat` entry 1 (216x168 `ic` picture). Chapter 1 does not carry it; Chapters 3, 5 and
Gladiator Hall do and are pixel-identical (CRC32 1898281498), so the launcher looks in the
selected `.sp` first and then in sibling `.sp` files. Without any, a text title is shown.
Background: black (MEDIUM; the Java title drawing was not compared pixel by pixel).

## New Game: the real chapter start

HIGH (Java reading + data): New Game runs `class_20` state 2 case 0, which clears the resume
record and calls `class_10.method_176(start map)`. The start map is boot section 0's detail
`field_943`, which is **0 in all six dumps**. Map 0 is a 5x5 black map; its scripts and the
shared "common events" (map pack id from boot section 18 offset 140, event ids 256-275) are
executed by `foundation/src/story.cpp`:

1. Autorun NPC 0 (kind 4) checks a flag and plays BGM (skipped: no audio).
2. The region event at the player's start tile runs the intro: fades, the opening text
   (field text bank 0, message 53, "key ends it"), waits, a key wait, then `BulkSetVars` and
   `CallEvent 260`.
3. Common event 260 copies the destination into bank 0 and ends in `MapChange` to **map 101**.
4. Map 101 has map flag bit 2048: a **3D map**. The native scene builder is 2D only, so the
   game shows a notice and returns to the title ("run the real intro, stop at the 3D wall").

Supported opcodes: 0x01 text boxes (the JVM-verified `sentence.setup/move` state machine),
0x03, 0x04, 0x2a fade, 0x32, 0x3d, 0x3f, 0x41, 0x57, 0x66, 0x67, 0x6b. Counted but **not
drawn or played**: 0x21, 0x25, 0x26, 0x27 (palette), 0x34-0x37 (audio), 0x5a, 0x5e. Any other
opcode blocks with a named error rather than being guessed. `GetReference` target 17 (map
flag queries) is implemented from `class_10.method_402`; FFOracle does not model it.

Open points: the "once per entry" rule for autorun/region events, region firing while the
player stands in the region, and `WaitKey` = frames **or** key are decompile readings
(MEDIUM/LOW). Text colour fades follow FFOracle's `field_text._box`; font and exact
placement are not verified. Chapters other than 1 stop on opcodes this runner does not
implement (e.g. 0x18 in Chapters 3-5) and show the error in a notice.

Differential check: `tools/trainman/verify_story.py` runs the same chain on FFOracle's
`field_vm.run_op` (data layer) beside a Python dispatcher and compares the executed command
trace, the MapChange and the final variables with `trainman_story_probe`: Chapter 1 map 0,
49 commands, **agree**.

## Native save and options files (ENHANCEMENT)

These are FFTrainman-defined files in the saves folder (`saves` beside the working folder
via the launcher, `--saves DIR` to change). They never touch the Mobile `.sp` save slots and
are git-ignored.

- `slot1.ftsave` .. `slot3.ftsave`: `FTSAVE01`, u16 version 1, chapter CRC32 (of the `.sp`),
  map, x, y, facing, steps, 15 Hz ticks, unix time, all five event variable and flag banks
  (sizes checked), bank 5, trailing CRC32. Saving is allowed only from the pause menu while
  the field is idle. Loading rebuilds the map's native scene, so only maps the 2D builder
  supports can be restored. Any structural error or checksum mismatch marks the slot
  "damaged"; the file is never partly loaded.
- `options.ftopt`: `FTOPT001`, scale, fullscreen, help panel, language, CRC32.
- Writes go to `*.tmp` first and are renamed over the old file.

Not saved (not modelled yet): party, inventory, gil, NPC state, time of day, battle state.

## Limits and verification

- Verified here: 17 CTest groups on Linux (new `trainman_story_contracts`), the story
  differential, and headless SDL smoke runs of title, options, New Game through to the
  3D notice, save/pause/load round trip, damaged-slot refusal and option persistence on a
  real Chapter 1 dump. These smoke runs need the retail inputs and are not in CTest.
- Not verified: MSVC/Windows build of this change, interactive play, real-time pacing.
