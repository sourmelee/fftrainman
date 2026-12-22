# Local field prototype — updated 2026-12-14

## Native scenes from your own files (Chapter 1 default)

`fftrainman_field` can now build its scene directly from a scratchpad, in C++, with
the [native asset readers](NATIVE_ASSETS.md). Python, FFOracle and the offline
preparation step are no longer needed to play. The default is Chapter 1 (the
Prologue/Dawn dump), map 500, Lux Village.

Double-click `Run FFTrainman Chapter 1.cmd`. It reads `..\Mobile\Scratchpads\Chapter1.sp`
and `..\Mobile\Final_Fantasy_Legends.jar` read-only and writes nothing. Pass another map:

```powershell
.\build-field\foundation\Release\fftrainman_field.exe --sp ..\Mobile\Scratchpads\Chapter1.sp --jar ..\Mobile\Final_Fantasy_Legends.jar --map 400
```

Options: `--sp` scratchpad, `--map` id (default 500), `--jar` for system-text
messages, `--font` to override the bundled PixelMplus12 (copied beside the
executable by the build), and `--write-scene out.ftf` to export the bundle without
opening a window. Controls are unchanged (table below). The field menu needs a
prepared `--menu` snapshot, which still comes from Chapter3 through Python and the
JVM, so the Chapter 1 launcher starts without a menu.

Chapter 1 maps that build: 200 Falgabard, 400 the checkpoint, 500/501/503 Lux Village
and its interiors, 600, 700 and others. 300 (Forest Path) and 100 are refused because
their default entry tile is blocked under the provisional collision policy; 1, 2 and
101 are 3D maps and are refused. In Lux Village 11 of 21 villagers' scripts run on
the current opcode subset; the rest show the unsupported-event notice.

### Native builder versus the offline preparer

`tools/trainman/verify_native_scene.py` builds each scene both ways and compares the
decoded bundles. On Chapter1 maps 500, 501, 503, 400, 200, 600 and 700, and Chapter3
map 102, these are **identical**: grid, spawn, collision masks, both tile layers, the
avatar atlas, every object position and sprite, every event program and every message
binding with its page count. Game text (map names, dialogue) matches glyph for glyph
at 50% coverage. Evidence: [contracts/doja-native-scene-v1.json](contracts/doja-native-scene-v1.json).

Deliberate differences:

- **Member names (MEDIUM).** `<chaN>` tags expand to member N's default `chara_set`
  name, so villagers address the party by name. Renames by event op 0x79 are not
  modelled. The offline preparer refused every map with a tag; it now has an opt-in
  `--expand-member-names` that does the same for comparison.
- **Unresolvable messages are skipped, not fatal.** Lines needing game state
  (`<tmp>` and other tags) are left unbound; talking to that character shows the
  unsupported-event notice. The builder reports them as `skipped_messages`.
- **Crisp text (ENHANCEMENT).** stb_truetype coverage is thresholded at 50% instead of
  Pillow's anti-aliased fringe. On FFTrainman's own help panel, 19 pixels of ASCII
  punctuation fall one row differently.

## Offline-prepared scene (Chapter3, 2026-12-01)

The first native walkable scene uses recovered Mobile forest map 102 from the
supplied Chapter3 scratchpad. It offers animated four-direction movement, camera
following, provisional blocked tiles, one blocking save point, Japanese help,
reset, fullscreen and a collision overlay. Its first bounded event sequence now
displays the recovered save-point explanation and tracks its flag for the session.
It is an exploration prototype, not a playable chapter. Map exits, general events
and dialogue, battles, inventory use, saves and audio remain pending. A native
[read-only field menu](MENU.md) now offers inventory, equipment and status views
from the supplied save-slot snapshot, plus working display settings.

## Play on the prepared Windows checkout

Double-click `Run FFTrainman Field.cmd` in the FFTrainman root. The launcher uses
the existing local build and scene; it performs no download, conversion or upload.
Python and FFOracle are not needed while playing the prepared scene.

| Input | Action |
| --- | --- |
| Arrows / WASD | Walk or face a direction |
| Enter / Z / Space | Inspect the tile ahead; advance/dismiss a message |
| H | Toggle Japanese help |
| Tab / X | Open the field menu; return one level inside it |
| C | Show provisional collision masks |
| R | Reset the scene and position |
| F11 | Toggle fullscreen |
| Esc | Dismiss a notice, open the field menu, or return one menu level |
| F10 | Close the prototype |

The save point's explanation comes from recovered Mobile field text. Unsupported
events show newly written prototype text. Saving itself is not implemented.

## Reproduce from local source files

Requirements: Windows x64, Visual Studio 2022 C++ tools, CMake, Python with Pillow,
the clean pinned FFOracle checkout, and the user's Chapter3 recovery. From the
FFTrainman root (substitute the installed Python interpreter if `python` is an alias):

```powershell
python -B tools/trainman/prepare_sdl2.py
python -B tools/trainman/prepare_field.py --oracle ../FFOracle --scratchpad ../Mobile/Scratchpads/Chapter3.sp --map 102
cmake -S . -B build-field -DTRAINMAN_WITH_SDL2=ON "-DSDL2_DIR=$((Get-Location).Path)/local/deps/SDL2-2.32.10/cmake"
cmake --build build-field --config Release
ctest --test-dir build-field -C Release --output-on-failure
& '.\Run FFTrainman Field.cmd'
```

The SDK helper retrieves the official SDL2 2.32.10 Visual C++ development archive
from the [SDL release](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10).
It requires SHA-256
`af347939395a58b365846aaea27391e69f9ec9d4dd650d6ac40802159b418a6e`, validates archive
paths, and refuses to replace modified SDK files. Installation is confined to
`local/deps`; no system or account configuration changes. CMake copies SDL2.dll
beside the field executable. The default build still needs no SDL2 or retail data.

The scene preparer verifies FFOracle HEAD
`ead8b2c51698c78e43f06dcc869d0515239a8cd4` (the `PIN` in `mobile_oracle_smoke.py`;
this scene was first prepared at `b913dbef`) and no tracked modifications. It reads
the selected scratchpad through those research helpers with Python bytecode writes
disabled. It checks the input hash before and after preparation. Every generated
pixel bundle, preview, report and downloaded dependency stays in ignored `local/`.
Never add them to Git, upload them to GitHub releases, or redistribute the local
bundle. The root launcher and implementation contain no recovered game payloads.

## Evidence and limits

- **M-ASSET:** map grid 27×32, 16-pixel tiles, map layers, character/object graphics,
  default entry coordinates (12,16), field text and chip attributes come from Chapter3.sp,
  SHA-256 `1b78a67543ff365e810a05438de3fdd136790be8202a0c693a85e4aee4169123`.
  The local preparer records exact bundle identity in `local/field/manifest.json`.
- **HYPOTHESIS:** collision checks both cardinal edge bits of layer-0 attributes
  and blocks visible objects. Elevation, conditional visibility, invisible event
  regions, vehicles and script state are not modeled. The avatar is selected
  member 4 for this demonstration, not a recovered canonical party/save state.
- **MEDIUM (decompile read + FFOracle model, not executed):** walk cadence. The game
  loop runs at 15 Hz (`class_20`, `field_882 = 15`). A walking chara (action 2,
  `class_10.method_230`) covers a tile in `field_constant[52 + speed class + 2]` ticks,
  moving `16*n/ticks` pixels after tick *n*; the retail value for the default class 2 is
  **7 ticks** (boot section 18 byte 56, identical in all six dumps). The finished step stays
  drawn until the next update, and the next step starts on that update with no idle gap.
  The pose is the party-template animation 5-8 (record 1): four frames of duration 2,
  loop 0..3, clock speed `field_constant[75]` = 16, so frames hold 2 ticks and show
  A, stand, B, stand. `method_244` replays the animation only when its id changes, so the
  cycle keeps running across steps in the same direction (7-tick steps against an 8-tick
  cycle) and restarts after a turn or a stop. Checked by `tools/trainman/verify_walk_cadence.py`
  against FFOracle and by `trainman_field_contracts`. Not verified: the speed class for
  other movement states (running, scripted moves) and whether original input latency
  differs from the 15 Hz held-key poll.
- **ENHANCEMENT:** the fixed 15 Hz controller (held-key polling), camera following,
  help, adjacent interaction, message layout/reset and debug overlay are prototype choices. They
  are not measurements of original handset movement or rendering behavior.
- **UNKNOWN:** composition/animation fidelity against original execution. Pixels
  are baked offline with FFOracle/Pillow, not decoded from Mobile packs by C++.
  The runtime is portable C++17 with SDL2, but only Windows x64 was built here.
- RNG consumption is zero. No audio device, Android resources, original JVM,
  network or source-directory access is required by the running prototype.

This does not promote the full field to M-VERIFIED or complete M7. The narrow
dispatcher comparison is documented in [FIELD_EVENTS.md](FIELD_EVENTS.md).
Original JVM field input/frame comparisons remain required, followed by broader event decoding,
transitions, battle integration and independent saves.
Exact local hashes and the successful `RU` movement/object-blocking replay are
recorded in [the evidence record](contracts/doja-field-prototype-v1.json).

## Validation

MSVC 19.44 Release build and all eleven CTest groups pass, including asset-free tests
for edge collision, boundaries, facing/interaction, object blocking, movement
progress/reset, damaged/truncated bundles, bounded events, menu navigation/settings
and SDL rendering of known pixels. Eleven Python integration tests run the actual field executable using SDL's dummy
video driver; no game assets are involved in that regression suite.

The real local Mobile scene also loads and renders successfully through SDL2.
Its captured frame was visually inspected. A visible prototype window was opened;
the desktop inspection tool timed out while attaching, so a manual keyboard session
was not confirmed. This is separate from the passing controller/replay tests.

Optional local smoke (no visible window):

```powershell
& .\build-field\foundation\Release\fftrainman_field.exe --scene local/field/scene.ftf --menu local/field/menu.ftm --smoke --replay M --capture local/field/smoke.bmp --report local/field/smoke.json
```

Scene bundles now use `FTFIELD2`, preserving support for the older pixel-only
`FTFIELD1`. Both have a CRC32 body checksum, bounded grid/surface dimensions,
an aggregate eight-million-pixel budget, at most 64 objects, exact surface sizes
and no trailing bytes. Version 2 adds bounded local command arrays and at most
128 message bindings/32 pages per binding. CRC detects corruption, not authenticity.
Imported commands can run only the explicit native subset in FIELD_EVENTS.md.
Smoke replay uses `I` for the same inspect/advance handler and `.` for one simulation tick.
With a menu bundle, `M` opens the menu or goes back, `B` goes back, and directions/
`I` navigate/confirm inside the menu. `--menu` is optional for headless legacy scenes.
