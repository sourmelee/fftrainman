# Foundation build

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\foundation\Release\fftrainman.exe
python -m unittest discover -s tools/trainman -p test_*.py
```

The original Weather Station Survey demo exercises local save and resume. On a
prepared Windows checkout, open `Run Checkpoint Demo.cmd`. Enter one command at a
time. W/A/S/D move, T transmits, K saves, L restores, and Q quits. Opening the demo again
resumes the last checkpoint. The launcher stores it at
`local/checkpoints/weather-survey.ftc`. With another build directory, pass
`--checkpoint-demo PATH.ftc` to its `fftrainman` executable.

The SDL2 build also offers `Run Weather Station.cmd`. Use the arrow keys or
W/A/S/D to walk the rover around the board, K to save, L to restore, and Esc to
quit. The three sensor indicators turn green as you visit their tiles. Return to
the marked base and press Enter to transmit all three readings. Transmission
automatically saves the completed mission. Press N after completion to start a
fresh survey in memory. L restores the previous mission until a new save replaces it. The
graphical and terminal demos share the same checkpoint. Saving mid-step records
the last completed tile. Movement takes 280 ms per tile, with a procedural stride
tied to the movement phase. The demo uses original artwork and consumes no RNG.
The [walking audit](WALKING_AUDIT.md) records the separate Java comparison.

Contract `trainman/checkpoint/v1` is an original engine format. It records a
version, scenario identity, bounded payload and CRC32. The demo payload stores
the current tile and three sensor flags, and adds a completion byte only for a
finished mission. Earlier two-byte saves load as surveys in progress. Both
frontends use the same validation and save path. Checkpoint I/O consumes no RNG and uses
no game timing. The writer stages and closes the file beside its destination
before publishing it. The tests cover process restarts, replacement and file
validation. Recovery after power loss and Mobile save compatibility are outside
the tested scope.

Optional SDL2 targets: configure with `-DTRAINMAN_WITH_SDL2=ON` and
`-DSDL2_DIR=<SDL2 CMake config directory>`. `fftrainman_sdl` displays a synthetic
solid frame. `fftrainman_field` runs an explicitly prepared local scene; see
[FIELD_PROTOTYPE.md](FIELD_PROTOTYPE.md) for SDK preparation, controls and limits.
With Python available, this configuration also runs the asset-free SDL integration
tests. Their manual environment variable is `TRAINMAN_FIELD_APP`.
The default build includes `trainman_field_event_probe` and synthetic event-runner
contracts without needing SDL2. [FIELD_EVENTS.md](FIELD_EVENTS.md) documents the
optional local original-JVM comparison and its narrow evidence scope.
`trainman_menu_tests` exercises the portable menu controller and bounded menu-data
reader. [MENU.md](MENU.md) documents preparation of the private read-only menu snapshot
and its native SDL view. The prepared launcher requires both scene and menu bundles.

The default build also produces `trainman_rng_probe`, used by the optional live
original-bytecode check in [RNG_VERIFICATION.md](RNG_VERIFICATION.md). Standard CTest
and Python tests require no game files. Live oracle comparisons require the local
user-supplied Mobile files and are intentionally invoked separately.

The build produces a native local container inspector and `trainman_import_probe`.
See [IMPORTER.md](IMPORTER.md). If CMake finds Python 3, CTest also runs the generated
asset-free archive/importer tests. To include those tests in a manual unittest run:

```powershell
$env:TRAINMAN_IMPORT_PROBE = (Resolve-Path build/foundation/Release/trainman_import_probe.exe).Path
$env:TRAINMAN_APP = (Resolve-Path build/foundation/Release/fftrainman.exe).Path
python -B -m unittest discover -s tools/trainman -p test_*.py
```

The default build never inspects adjacent Mobile/Android directories.
`TRAINMAN_BUILD_INHERITED=ON` exposes historical Android reference targets for
selective research. Their names, reports, tests and version strings retain the
FFSeraph identity. Historical launchers and build scripts also remain reference
tools and do not build the new foundation by default.

The audio foundation builds `trainman_audio_probe` for local bank/MFi inspection.
See [AUDIO.md](AUDIO.md). CTest runs its synthetic regression group when Python is
available; manual unittest runs can include it by setting `TRAINMAN_AUDIO_PROBE` to
the built probe's absolute path. No audio is played by the probe or regression tests.

`trainman_mfi_event_probe` inspects event framing from binary stdin. Its synthetic
tests run in CTest, or in manual unittest runs with `TRAINMAN_MFI_EVENT_PROBE` set.
The optional independent Java-parser comparison is documented in
[MFI_EVENTS.md](MFI_EVENTS.md) and is separate from the asset-free test suite.

`trainman_mfi_dispatch_probe` previews bounded cross-track execution. Its tests use
`TRAINMAN_MFI_DISPATCH_PROBE`; the native gate primitive has its own CTest target.
See [MFI_DISPATCH.md](MFI_DISPATCH.md) for the optional independent scheduler check.

## Native asset decoding and scenes

The default build includes `trainman_mobile_assets` (native readers, see
[NATIVE_ASSETS.md](NATIVE_ASSETS.md)), `trainman_asset_probe` (checksums for the
FFOracle differential) and `trainman_native_asset_contracts` (synthetic CTest group;
it reads only the bundled PixelMplus12 font). With SDL2, `fftrainman_field --sp`
builds scenes at startup; the build copies `PixelMplus12-Regular.ttf` and its
licence beside the executable. stb_truetype is vendored and pinned in
`third_party/stb/stb_truetype.SOURCE.json`.

Optional local differentials, with a clean FFOracle checkout at the pin:

```powershell
python -B tools/trainman/verify_native_assets.py --oracle ../FFOracle --mobile ../Mobile --probe build-field/foundation/Release/trainman_asset_probe.exe --output local/native-assets
python -B tools/trainman/verify_native_scene.py --oracle ../FFOracle --mobile ../Mobile --field-app build-field/foundation/Release/fftrainman_field.exe --output local/native-scene
```
