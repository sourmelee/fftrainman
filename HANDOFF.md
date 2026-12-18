# FFTrainman handoff

Entry point for anyone continuing FFTrainman, human or agent. Updated 2026-12-18
for **0.0.7**. Original code is now GPL-3.0-or-later. See [NOTICE.md](NOTICE.md). Rules for changes are in [AGENTS.md](AGENTS.md).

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
(`sourmelee/ffl-ffd-analysis`) is the read-only research source; its Mobile models are
jar-verified through its JVM oracle. Nothing in FFSeraph or FFOracle is edited from here.

## Where it stands

| Area | State | Confidence |
| --- | --- | --- |
| Asset decoding | Native: maps, chips, tilesets, `ic` pictures, field animations, character sets, text, tags. Not GIF/BMP pictures | M-ASSET, zero mismatches on six dumps |
| Field | Scene built at startup from any 2D map; provisional collision (layer-0 pass bits); 15 Hz walk; camera | Scene M-ASSET; movement/collision HYPOTHESIS |
| Events | 8 opcodes (0x00 0x04 0x32 0x36 0x3D 0x3F 0x57 0x6B); no call stack, map change, scheduler, NPC movement | 7 opcodes M-VERIFIED (narrow) |
| Dialogue | Field and system text; `<chaN>` resolved from `chara_set` names | MEDIUM for names |
| Menu | Read-only, Chapter3 save-slot snapshot prepared through Python + JVM | Values HIGH, UI ENHANCEMENT |
| RNG | DoJa Rand | M-VERIFIED |
| Audio | MFi to diagnostic tones; no handset instruments, not in game | M-ASSET (independent parser) |
| Title, New Game, saves, options | `fftrainman_game`: title with original logo, real Chapter 1 opening via `story.cpp` (stops at the 3D map 101), 3 native save slots, options, pause menu | Opening data/flow M-ASSET vs FFOracle (`verify_story.py`); timing MEDIUM; UI/save format ENHANCEMENT |
| 3D map renderer, battle, chapter flow beyond the opening | Not started | — |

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

Linux also builds and passes all 17 CTest groups (GCC 13, system SDL2 2.30):
`cmake -S . -B build -DTRAINMAN_WITH_SDL2=ON && cmake --build build -j && ctest --test-dir build`.
Use `SDL_VIDEODRIVER=dummy` with `--smoke --replay ... --capture x.bmp` for headless runs.

Inputs live outside the repository: `..\Mobile\Final_Fantasy_Legends.jar` and
`..\Mobile\Scratchpads\*.sp`. Generated output goes under ignored `local/`.

## Verification commands

| What | Command (from the repository root) | Needs |
| --- | --- | --- |
| Synthetic contracts | `ctest --test-dir build-field -C Release` | nothing |
| Native decoding vs FFOracle | `python -B tools/trainman/verify_native_assets.py --oracle ../Python --mobile ../Mobile --probe <build>/trainman_asset_probe --output local/native-assets` | Python, clean FFOracle at the pin |
| Native scene vs offline preparer | `python -B tools/trainman/verify_native_scene.py --oracle ../Python --mobile ../Mobile --field-app <build>/fftrainman_field --output local/native-scene` | + Pillow, SDL2 build |
| Story runner vs FFOracle | `python -B tools/trainman/verify_story.py --oracle ../Python --mobile ../Mobile --probe <build>/trainman_story_probe` | Python, clean FFOracle at the pin |
| RNG, field events, import, audio | see RNG_VERIFICATION, FIELD_EVENTS, IMPORTER, AUDIO, MFI_* in `docs/trainman/` | + JDK for JVM comparisons |

FFOracle pin: `ead8b2c51698c78e43f06dcc869d0515239a8cd4` (`PIN` in
`tools/trainman/mobile_oracle_smoke.py`). Python tools refuse any other revision or a
dirty checkout; use a separate clean clone if the active one has edits.

## Latest results (0.0.5)

- Title/New Game/saves/options (`docs/trainman/TITLE_AND_SAVES.md`): 17/17 CTest on Linux
  (new `trainman_story_contracts`); `verify_story.py` agrees with FFOracle on the Chapter 1
  opening (49 commands -> MapChange to map 101); headless SDL smoke on a real Chapter 1
  dump covered title, options, New Game to the 3D notice, save/load round trip, damaged
  slot and option persistence (needs retail inputs, so not in CTest). **Not built with MSVC
  or played interactively yet.**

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

- Collision, spawn tile and the walk cadence are prototype policy. The Forest Path
  (300) and map 100 refuse to load because their default entry tile is blocked under
  that policy; the original entry comes from the calling script, which is not modelled.
- New Game stops at a notice when the opening reaches map 101 (flag 2048 = 3D). The 3D
  renderer is the blocker for going further. Presentation commands (palette, effects, NPC
  sprites, audio) in the opening are counted but not drawn or played.
- Chapters 3-5 New Game stop on opcodes the story runner does not implement (0x18 first).
- Saves hold position and event banks only; no party, inventory or NPC state yet.
- Unsupported opcodes most common in Chapter 1 scripts: 0x66, 0x68, 0x20, 0x69
  (FFOracle `ffd/mobile/events.py` has their layouts; `field_vm.py` models data/flow).
- No map exits (triggers are parsed, target-18 encounter areas included, but unused).
- Menu snapshot is Chapter3-only and needs Python + JVM; Chapter 1 runs without a menu.
- GIF/BMP monster pictures (Chapter1/Online) are not decoded natively.
- Member renames (op 0x79) are not modelled, so `<cha>` uses default names.
- Online dump: its `snd.dat` is a truncated ZIP; it otherwise mirrors Chapter1's data.

## Suggested next steps

1. Rebuild on Windows and run `Run FFTrainman.cmd` (and the walk fix in 0.0.4); fix anything MSVC-specific.
2. Port FFOracle's jar-verified field VM data/flow ops and the opcodes above, with
   its `tests/fixtures/mobile_fieldvm_vectors.json` as native regression vectors.
3. Map exits: triggers and the map-change op, so Lux Village connects to its interiors.
4. Original collision and movement from FFOracle's field model instead of the policy.
5. A native new-game party from `chara_set` (replacing the Chapter3 menu snapshot).

Park audio until the field loop is playable.

## Repository map

- `foundation/` — all FFTrainman code (`include/trainman`, `src`, `tests`).
- `tools/trainman/` — preparation, verification and test scripts.
- `docs/trainman/` — specifications and evidence; `contracts/` holds reviewed records.
- `third_party/` — vendored, pinned dependencies with SOURCE files.
- Everything else (`src/`, `tests/`, `launcher/`, `reports/`, `docs/*.md` outside
  `trainman/`) is inherited FFSeraph reference material, built only with
  `TRAINMAN_BUILD_INHERITED=ON`.
