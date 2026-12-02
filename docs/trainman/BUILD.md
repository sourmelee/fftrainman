# Foundation build

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\foundation\Release\fftrainman.exe
python -m unittest discover -s tools/trainman -p test_*.py
```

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
