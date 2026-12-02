# Local field prototype — 2026-12-01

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
python -B tools/trainman/prepare_field.py --oracle ../Python --scratchpad ../Mobile/Scratchpads/Chapter3.sp --map 102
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
`b913dbefd22cb44987d5195b772adb431a9007ab` and no tracked modifications. It reads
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
- **ENHANCEMENT:** fixed 15 Hz controller, four ticks per tile, camera following,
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
