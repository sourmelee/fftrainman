# Mobile field runtime (native port of `class_10`)

Audit snapshot: 2026-12-24, FFTrainman 0.0.33 (written for 0.0.13; later sections say what changed). Code: `foundation/include/trainman/mobile_field.hpp`,
`foundation/src/mobile_field.cpp` (state, scheduler, opcodes, charas), `foundation/src/mobile_field_draw.cpp`
(software renderer, 2D and 3D), `foundation/src/mobile_field_probe.cpp` (headless run),
`foundation/tests/mobile_field_tests.cpp` (synthetic contracts).

**Authority.** The Mobile (DoJa) game logic is the authority: the user's decompiled `class_10.java` /
`class_20.java` / `class_16.java` (Mobile `i` / `j` / battle), read method by method; line numbers
below are that decompile's. Where FFOracle (pin `ead8b2c`) has a JVM-verified Mobile model it is
ported instead and cited (`ffd/mobile/*.py`). FFSeraph (Android) code was not used for behaviour.
Labels: HIGH = read from the decompile and consistent with FFOracle or retail data; MEDIUM =
decompile reading only; LOW = a gap FFTrainman fills; ENHANCEMENT = FFTrainman's own design.
When written, nothing here was M-VERIFIED. Since 0.0.27 the runtime is compared with the jar on every
update (Chapter 1), since 0.0.33 also on Chapters 3, 4 and 5 ([LATER_CHAPTERS.md](LATER_CHAPTERS.md)).

## Corrections to 0.0.5 (HIGH)

| 0.0.5 assumption | What the Java does |
| --- | --- |
| MapChange (0x41) operands map, x, y, dir, mode | map, **layer**, x, y, dir (`method_189` → `field_320`; `method_190`: layer −1 = header entry; `method_214` → `method_221`). FFOracle `events.py` has the old label (contradiction recorded here; FFOracle not edited). |
| Map flag 0x800 = 3D | 0x800 = "no paletted tile sheets" (line 2469). Only op 0x42 asks for the 3D view (`method_503`, applied at the end of the update by `method_504`); a map change resets to 2D (`method_502`). Common event 261 (kind 5) issues 0x42 on every flag-0x800 map (map 101, the world maps). |
| Kind 5 starts at entry 1 | All triggered events start at pc 0 (`method_455` → `method_456(owner, 0, kind5, event, 0)`); kind 5 only marks the frame non-blocking. |
| Only map events are scanned | Map events then the common pack (`field_378 + field_382`); common events have kinds too (258, 262, 265, 274 kind 4; 261, 267, 272 kind 5). |
| WaitKey (0x67) waits s32 frames | The s32 packs bank `>>> 24`, index `>> 8 & 0xFFFF`, key mask `& 0xFF`; the wait (kind 2) resumes when one of the masked keys is held and stores the held mask in that variable. |

## Event scheduler (HIGH; `method_481`, lines 8659-8996)

Per event a stack of ≤ 10 frames `int[7]`: [0] active, [1] owner, [2] common, [3] state, [4] 1 =
non-blocking, [5] event whose commands run, [6] pc. Each update, events in index order: start
when idle (map flag 8192 clear) — kind 1 trigger (30, id) talk, 2 (25, id), 3 (26, id), 4/5 the
appear conditions (`method_446`), 6/7/8 triggers 27/28/29 — then pop the top frame; a blocking
frame is **dropped** when an earlier blocking event already yielded this update. Run: state 0 → 1;
commands until the end, a call (push caller, push callee), or a wait (push back in state 3,
yield). State 3 checks the owner's wait record: kind 1 counts down and queues (1, owner); kind 11
queues (12, 0); kind 18 queues (21, event) when no chara it commands is in mode 4; kind 2 queues
(2, held keys); then any queued trigger of type `field_374[kind]` ends the wait (kind 1 compares
the owner, 2 the key mask, 13/15/17/18 the argument). `field_374`: 36, 1, 2, 4, 7, 7, 7, 8, 9, 10,
11, 12, 13, 14, 15, 16, 17, 20, 21, 24, 32, 33, 35, 34. The queue (32) is emptied after the event
loop, so triggers queued later in an update reach the next update's events.

A blocking frame that waits requests mode 0x20100 (player frozen); the field returns to 0x20000
when that event's base frame is no longer waiting and its depth is ≤ 1.

## Map loads (HIGH; `method_180` 65536..65539, `method_190`)

| Load mode | Used by | Clears |
| --- | --- | --- |
| 0 | MapChange, New Game | flag bank 2, variable banks 3 and 2 |
| 1 | continue from a save slot (`method_177`, 0.0.33) | flag bank 0, variable banks 0 and 2 |
| 2 | continue from the suspend record and from FFTrainman's saves made anywhere (queues trigger 31) | flag bank 0, variable banks 0 and 2 |
| 3 | the reload after a battle | variable bank 2 |

Then variable 0[const 39] = the mode, the fade is cleared, the view is 2D. The view, camera, shake,
message, choice, text boxes, scroll, effects and loaded pictures are cleared by `method_180`'s block
for mode 65536, which runs only when the load *begins*: when a map's first scripts ask for the next
map at once, that load follows in the same mode and they stay (0.0.33; M-VERIFIED on Chapter 4's
maps 709 to 705). The map loader builds
charas for NPC records with byte 7 = 0 (position 2/3 + 54/55, layer 46, direction 51, §19
record 40, animations 41/42, sheet s16 43 + palette 45, kind 48, speed classes 49/56, move type
50, flags 52 | byte 6, walk class 53, motion set 57), hidden until their conditions pass
(`method_447`). The player is slot 0, id const[11]; its picture is the party leader's sheet,
loaded at every map load (`method_190`, `method_293`). **Correction (0.0.10):** New Game already
has §0 `v951` in slot 0 (jar-verified, [PARTY_STATE.md](PARTY_STATE.md)); 0.0.8 wrongly started with
an empty party. The intro hides the player through its own script. The map-load frame itself
draws the player once before the first event update (LOW: the jar's load frame is not compared).

## Update order (`method_180`, HIGH)

Region triggers (kind 6/7/8 on the player's layer: (28, id) always, (27, id) after a finished
step, (29, id) on confirm) → `method_447` → event loop → queue cleared → shake → fade → charas →
message window → text boxes → map-name dismissal → camera → far backdrop → 3D tilt/zoom → talk
(mode 0x20000: confirm facing a cell queues (30, id), counters reach one cell further) → mode
return → view switch.

## The mode machine (0.0.27, M-VERIFIED: [record](contracts/trainman-mobile-field-runtime-v2.json))

`mobile_field_modes.cpp` runs one mode per update, as `method_180` does. A request (`field_314`) is entered
at the next update, so every hand-over takes the original's number of frames.

| Mode | What it does |
| --- | --- |
| 65536..65539 | Map load (0 change, 1 resume, 2 continue, 3 after a battle) |
| 131072 | Free play: talk, soft key 1 = save where common event const[29] allows it, soft key 2 = menu, damage floors, poison steps |
| 131328 / 131329 / 131330 | An event waits / a choice / handing over an item |
| 196608..196612, 196613, 196614 | Menu, party swap, shop, name input, help; save; chapter-end save. 196608 + n goes to var0[const 40]; 200704 closes: flag const[36], trigger 32 |
| 262144..266240 | The way into a battle (op 0x74: type, frames), the battle, the reload |
| 327680..331776 | The chapter gate (op 0x61). The server is gone: the gate opens when its chapter is the one running (ENHANCEMENT) |
| 393216 / 393217 | Waiting for the jingle / the message with the field standing still |
| 1048576.. | The chapter's end: back to the title |

`Field::ui_request()` names the screen a mode wants; the shell reports the end with `finish_ui`,
`finish_name` or `finish_battle`. Since 0.0.29 the menu, shop, party chooser, name entry and help run
natively ([MOBILE_MENU.md](MOBILE_MENU.md)); the frame that closes them also runs the field's 200704 frame,
as the jar's loop does. The label pass at the head of the frame (`label1176`) also decides whether soft
key 1 is the volume key this frame (`class_20.method_863`: free play without the save label, and the
393216 group); `Field::volume_key()` reports it.

## Charas (HIGH; `method_213`..`method_263`)

Modes 1 face, 2 wander (`method_237`/`239`, region-bounded for move type 2), 3 player (keys →
`method_239`; the movement-filter common event const s16[12] | const[28] runs synchronously
and its variable 2:0 masks directions; bumping an idle NPC queues (25, id); a finished step
queues (19, 0)), 4 command list (0x68; done → (20, slot)), 5 animate only. Actions come from
the 66-entry `field_322` word table (type, direction selector, argument, speed, walk class,
alpha, flag set/clear); walking takes const[54 + walk class] updates, turns const[65 + speed].
Jumps use `j.method_1011` (`arch`). Collision is `method_263`: pass bits of both cells, chip
attributes 1 / 2 / 512, blocking regions (record byte 6 bit 0), other charas and their targets.
Verified against retail data: map 1's x ≤ 64 at row 84 are wall chips (pass 0, attribute 1).

## Opcodes

Implemented: 0x00 message, 0x01 text box, 0x03, 0x04, 0x07 gil (per inventory side), 0x10 /
0x11 member HP / MP, 0x12 member condition (with repair), 0x13 full heal, 0x18 party add/remove, 0x1b camera, 0x1f
walk class, 0x20 teleport, 0x21 visibility, 0x22/0x23 offsets, 0x24, 0x2a fade, 0x2b flash, 0x2c
shake, 0x2e auto-scroll, 0x32 wait, 0x34 BGM fade (the wait is kept, no audio), 0x3d, 0x3f,
0x41 map change, 0x42 view, 0x43 tilt, 0x50 battle (hand-off), 0x57, 0x5a sprite change (kinds
0 and 3), 0x5e return point, 0x64 map flags, 0x66 call, 0x67 key wait, 0x68 / 0x69 command
lists, 0x6b, 0x6c name input (hand-off), 0x6e fog colour, 0x72 zoom, 0x74 encounter transition.
Since 0.0.27 also 0x02 map name, 0x06 timer, 0x08 item, 0x09 equip, 0x0d / 0x0e abilities and spells, 0x17 whole
party, 0x25 / 0x26 field effects (`mfx::Engine`, `field_281`), 0x2f cell patch, 0x30 gil window, 0x31, 0x39, 0x3a,
0x3b / 0x3c choices, 0x3e hand over an item, 0x4f shop, 0x51 save, 0x53 / 0x61 gate, 0x54 chapter end, 0x55, 0x5c,
0x6d job, 0x70 menu rows, 0x71 side, 0x73 hero points, 0x76 help, 0x78, 0x79 rename, 0x7a chara patch, 0x7b, 0x7c.
Since 0.0.29 also 0x14 / 0x15 (who waits outside the party, `class_20.field_1005`) and 0x16 (the party chooser), read
from the decompile; no dumped Chapter 1 script runs them. Chapter 1 uses no other opcode. Commands that change flags, variables, items or the party re-evaluate the appear
conditions at once when the map uses that kind of condition (`method_486`). Palette ops 0x27-0x29 run since 0.0.26 ([PALETTE.md](PALETTE.md)); audio 0x34-0x38 since 0.0.21 ([AUDIO.md](AUDIO.md)).
Since 0.0.33, for the other chapters: 0x0b give a member an unlocked job, 0x0c a member's five battle
commands, 0x1a a member's field record and picture, 0x40 jump to one of several places in the script by
chance (`method_1055`), 0x6f the two sides' bags, gil and lists become one (`method_897`); 0x18 with
member -1 empties the slot; 0x0a, 0x0f, 0x19, 0x1c, 0x1d, 0x1e, 0x2d and 0x44 do nothing in the jar
and are passed over. Every opcode the six dumps use is ported.
Any other opcode stops the field with `opcode_0xNN_not_implemented` (the shell shows it).

References (`method_407`): targets 0, 1, 2, 3, 4 (member values, `method_401`), 5 (party values,
`method_410`), 7 (item values, `method_411`), 6 (event queries — the decompile merges locals here, MEDIUM), 8 (`method_412`; group 3
= the battle outcome `class_16.field_608`), 9, 10, 11 (`method_413`; play time is derived from
updates, LOW), 14 (cell queries), 15, 16, 17 (`method_402`), 18 (encounter areas). Others block.

## Fixes in 0.0.13 (from Jack's 0.0.12 play test)

- **Missing layers** (HIGH, FFOracle `field_layers.draw_layers`): a chip's high byte names the
  tileset slot. A layer whose own header tileset is -1 (Chapter 1 map 300, layer 1: the trees)
  still draws its chips from the other slot; 0.0.8-0.0.12 skipped the whole layer, which also left
  holes where layer 1 covers layer 0.
- **Animated chips** (HIGH, `method_359` / `field_layers.anim_chip`): a chip record with [3] = 1
  shows [0] + step, step = frame / const[144 + [6]] looping ([4] = 0) or ping-pong ([4] = 1) over
  [5] frames; frame = `field_319`, reset at each map load and counted per field update.
- **Shake that never stopped**: the Forest Path script starts a sustained rumble (op 0x2c envelope 1,
  0 frames), which never ends by itself in the jar either. Every map load clears the shake
  (`method_180` mode 65536 → `method_314`); the battle that follows reloads the map, so in the jar
  the rumble ends there. FFTrainman's debug battle continue skipped that reload.
- **Battle return** (`method_180` mode 266240): `method_189(3, field_351, -1, 0, 0, 0, keep)` then
  trigger (8, 0). The keep reload (mode 3) clears variable bank 2, the trigger queue and the event
  stacks, keeps every chara where it was (only pictures reload, `method_216`), keeps the header's
  BGM fields and the map-name flag; the map's scripts continue from var0[const 39] = 3. The debug
  continue now does exactly this (the battle itself is still not implemented).

## Hand-offs to the shell

Member stats, gil and inventories live in `mparty::GameState` (`Field::party`), shared with saves
and the coming battle port.

`Field::ui_request()` freezes the field (see the mode machine). `skip_battle()` is a labelled debug
continue that counts the battle as won.

## Rendering (`mobile_field_draw.cpp`)

2D: far backdrop or the background colour, layer 0, charas (priority 1), layer 1, charas
(priority 4), map name, message window, text boxes, fade and flash (`method_197` order;
FFOracle `field_layers`, `field_charas`, `field_text`, `field_screen`, `display`). Flag-0x800 maps
draw no tile layers in 2D. Fonts are PixelMplus 12 and window frames are drawn bands and greys
(ENHANCEMENT; the handset font and the jar's corner bitmap are not used).

Far backdrop (map flag 0x100000; HIGH): boot §16 template (header byte 28), images from
`feimg.dat` in the header palette (byte 29); layer 0 at (0, 0), further layers tiled with the
camera parallax of `display.update_far` / `draw_far`. The rect of animation 0 is taken from its
first frame's part bounds (LOW).

3D (op 0x42; geometry HIGH from FFOracle `world_map.py`): camera (`method_509`: 45°, distance
160 / tan 22.5° · zoom / 4096, tilt, the camera chara's height, linear fog to sin(const[157]) ·
160 in `field_419`), ground rows bent over the sphere with the view-cone half-widths
(`method_365`, `514`..`519`), one textured quad per cell (texels inset by one), drawn by
FFTrainman's software rasteriser — affine texture mapping (the ground primitives are not
perspective-corrected) with per-vertex fog (MEDIUM: DoJa's own rasteriser is not reproduced).
Charas are billboards (`method_370`/`510`/`512`: view-cone test, depth push, far-edge fade),
drawn screen-aligned at the projected scale (MEDIUM).

## Found on the later chapters (0.0.33, M-VERIFIED)

- Expression target 6, group 4 ("which ways are open for this chara", `method_238`): selector 1 / 2
  asks as if the chara stood on layer 0 / 1, selectors 3..10 from the cell beside it in each
  direction on layer 0 or 1. The port had answered every selector for the chara's own cell and
  layer, so an airship flew on where the original stops it (Chapter 3, map 1).
- A walking command draws its random turn when it is checked and again when it acts
  (`method_248` / `250`): two draws from the game's Random, not one.
- The boss transition (op 0x74 type 2) paints its star with the game's Random (`method_181`):
  two draws per point and frame. The draws are made in the update and kept for the picture.
- The player takes the leader's picture again after a battle in which a guest took a place up to
  the leader's (`method_288`).

## Results (2026-12-21, Linux, Chapter 1 dump)

- New Game runs map 0 → 101 → 100 → 101 → 200 → 1 → 300 → 1 → 300, two name inputs (members 0,
  7), the first battle (formation 150, debug-continued), a third name input (member 6), and
  reaches free play on the world map (map 1, (66, 84), 3D) after ~2,000 updates; 12,000
  updates with no runtime error.
- Saving there and loading back restores the 3D world map (load mode 2 re-arms event 261).
- 17/17 CTest; `trainman_mobile_field_contracts` covers the scheduler rules above.

## Not done

(State of 0.0.13; battles, menus, choices, audio, palette effects and animated chips are done since.) The jar font; shadows on
billboards; encounter rolls beyond what scripts do (common
event 262 runs, its `StartBattle` reaches the hand-off). No differential run against FFOracle's
`world_map.py` / `field_screen.py` vectors yet — the next verification step.
