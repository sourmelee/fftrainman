# Title screen, New Game, saves and options

Audit snapshot: 2026-12-21, FFTrainman 0.0.14. Executable: `fftrainman_game`
(`foundation/src/game_sdl.cpp`); launcher `Run FFTrainman.cmd`.

Confidence labels: HIGH / MEDIUM / LOW; M-ASSET = agrees with FFOracle on the supplied dumps;
ENHANCEMENT = FFTrainman's own design, not original behaviour. M-VERIFIED = compared with the
original jar running under FFOracle's JVM oracle (limits in [EFFECTS.md](EFFECTS.md)).

## Screens

| Screen | What it does | Evidence |
| --- | --- | --- |
| Title | The jar's title: picture, copyright, PUSH ANY KEY, then the menu window with New Game, Load Game, Options, 試作マップ | Picture M-VERIFIED; window, positions, colours HIGH (jar); font, entries 3 and 4 ENHANCEMENT |
| New Game | Runs the chapter through the native Mobile field runtime (below) | Runtime HIGH/MEDIUM per [MOBILE_FIELD_RUNTIME.md](MOBILE_FIELD_RUNTIME.md) |
| Name entry, menu, shops | The original's screens (class_5), opened when the field asks; the menu's save row and suspend save open the slots below | M-VERIFIED, [MOBILE_MENU.md](MOBILE_MENU.md); the slot screen is ENHANCEMENT |
| Battle notice | Shown when a script starts a battle (op 0x50): debug continue or back to title | ENHANCEMENT; no battle system |
| New Game in Chapters 3, 4, 5 | A list of the clear saves this chapter can start from (native slots, the slots of the `.sp` files beside the open one), then the recommended-level question where the original asks it; last row: start without a save | Carry-over M-VERIFIED ([MOBILE_SAVES.md](MOBILE_SAVES.md)); the list is ENHANCEMENT |
| Load Game | Three native slots and the open dump's own two save slots (read only); damaged slots are refused; a fitting clear save of another chapter starts this chapter | Dump slots M-VERIFIED; the screen is ENHANCEMENT |
| Options | Window scale (auto, 1x-6x), fullscreen, help panel, language (ja/en) | ENHANCEMENT |
| Pause (Esc / Tab in play) | Resume, Save (only while the field is idle), Options, Back to title | ENHANCEMENT |
| Prototype Map | The runtime on map 500 with member 4 as a debug party | ENHANCEMENT start; runtime as New Game |

Keys: arrows/WASD move and move the cursor; Enter/Z/Space confirm and talk; X/Backspace is the handset's
cancel soft key in play and opens the original's menu; C is the left soft key; Q/E the phone's 1 and 3; Esc/Tab open the pause menu;
F11 fullscreen; F10 quit. Japanese is the default; the language option only changes
FFTrainman's own UI strings (game text stays as recovered).

## Screen change (0.0.32)

Between the main loop's states the jar keeps the last picture and closes or opens a cover over
it while the frame's logic is skipped (`class_20.method_1013(next, out, in)`, the `field_905`
block, cover `method_851`). Kinds: 0 bars from top and bottom with soft edges (8 frames), 1 white
fade (6), 2 black fade (6), 3 none. `mobile_screen_change.cpp` ports it; `fftrainman_game` uses it
where the jar does:

| From | To | Change | In the jar |
| --- | --- | --- | --- |
| Title: New Game, Load Game (a slot), Prototype Map | field | bars close (3, 0, 3) | `class_10.method_189` from another state |
| Menu options "title", pause "Back to title", the chapter's end | title | bars close and open (1, 0, 0) | `class_5`, field mode 1052672 |
| Field | battle | none (4, 3, 3) | the battle has its own start |
| Battle lost | title | none | `method_641` hands the state over |

M-VERIFIED against the jar (`tools/trainman/verify_screen_change.py`, contract
`trainman/screen-change-v1`): logo to title (white fade out and in), New Game (bars close) and
options to title (bars close and open) — 41 frames, registers equal in each, the state changes
in the same frame, and every pixel of every frame equals when the native fills are laid over the
jar's kept picture. In the game the cover is drawn with SDL's blending over the shell's own
picture (ENHANCEMENT for FFTrainman's own screens). Not ported: the logo before the title.

## Title picture

Composed like the jar by the effect engine; see [EFFECTS.md](EFFECTS.md). Icons (©, window
corners, hand) come from `icon_all.bmp` and strings from `sysmes.dat` in the jar (`--jar`); without
the jar the strings fall back to built-in copies and the icons are left out. Smoke replays start
with one key for PUSH ANY KEY.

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

- `slot1.ftsave` .. `slot3.ftsave`: `FTSAVE01`, u16 version **4** (0.0.33; v3 is still read), chapter CRC32 (of the `.sp`),
  map, layer, x, y, facing, steps, 15 Hz ticks, unix time, all five event variable and flag banks
  (sizes checked), bank 5, the whole party state (every MEMBER_STATUS field of 20 members, both
  sides' slots, gil, inventories, learned magic/abilities, unlocked jobs, memory pool, chapter
  caps; [PARTY_STATE.md](PARTY_STATE.md)), the return point (op 0x5e), trailing CRC32. Slots,
  sides, jobs, equipment and ability counts are range-checked on load. Saving is allowed from the pause menu
  while the field is idle, from the original menu's save row where the map allows it, and at the scripted save points (free mode, no blocking event, message, fade, menu or map change).
  v4 adds the original's 4,450-byte slot image of the same moment (`msave::save`) and one byte that
  says whether the save was made where the original has none. Saves made at save points, from the
  menu's save row and at the chapter's end load through the image with load mode 1, as the original
  loads its slot; saves from the pause menu and the suspend row load with
  the continue load (mode 2: clears flag bank 0 and variable banks 0 and 2, queues
  trigger 31), so per-map setup such as event 261's 3D switch runs again. The image is also what a
  later chapter starts from; a v3 file can still be carried over when its chapter's `.sp` lies
  beside the open one (the image is then made from the stored state). Older files (v1:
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
