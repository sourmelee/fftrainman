# Building FFTrainman

This guide builds the playable `fftrainman_game` on Windows and Linux, runs the tests and makes
release packages. FFTrainman contains **no game files**: to play, you need your own
`Chapter1.sp` and (recommended) `Final_Fantasy_Legends.jar` from the i-mode Final Fantasy Legends.
The build and the tests need neither.

Prefer a ready-made build? Download it from the
[Releases page](https://github.com/sourmelee/fftrainman/releases) (Windows zip, Linux tar.gz,
Linux AppImage), then go to [Running](#running).

For developer tools, probes, demos and evidence checks, see
[docs/trainman/BUILD.md](docs/trainman/BUILD.md) and [HANDOFF.md](HANDOFF.md).

## Requirements

| | Windows | Linux |
| --- | --- | --- |
| Compiler | Visual Studio 2022 (Desktop development with C++) or Build Tools 2022, x64 | GCC 11+ or Clang 14+ (C++17) |
| CMake | 3.20+ (ships with Visual Studio; or `winget install Kitware.CMake`) | 3.20+ |
| SDL2 | fetched by `tools/trainman/prepare_sdl2.py` (official 2.32.10, hash-pinned) | `libsdl2-dev` (2.0.20+) |
| Python | 3.8+ (to fetch SDL2, run the Python tests and package) | 3.8+ (optional: Python tests, packaging) |
| Git | any recent | any recent |

Without SDL2 the build still produces the engine libraries, probes and tests, but not the game.

## Windows (MSVC)

In a **Developer PowerShell for VS 2022** (or any PowerShell with CMake on `PATH`):

```powershell
git clone https://github.com/sourmelee/fftrainman.git
cd fftrainman
python -B tools/trainman/prepare_sdl2.py          # downloads SDL2 into local\deps (once)
cmake -S . -B build-field -G "Visual Studio 17 2022" -A x64 -DTRAINMAN_WITH_SDL2=ON `
  "-DSDL2_DIR=$((Get-Location).Path)/local/deps/SDL2-2.32.10/cmake"
cmake --build build-field --config Release --parallel
ctest --test-dir build-field -C Release --output-on-failure
```

The game is `build-field\foundation\Release\fftrainman_game.exe`; the build copies `SDL2.dll` and the
PixelMplus font next to it. The repository's `Run FFTrainman.cmd` expects exactly this
`build-field` folder and game files in `..\Mobile` (`..\Mobile\Scratchpads\Chapter1.sp`,
`..\Mobile\Final_Fantasy_Legends.jar`).

GitHub Desktop users: clone with GitHub Desktop, then run the commands above from
*Repository → Open in Command Prompt* (switch to PowerShell or adjust the line continuation).

## Linux (GCC or Clang)

Debian / Ubuntu:

```sh
sudo apt install build-essential cmake libsdl2-dev python3 git
git clone https://github.com/sourmelee/fftrainman.git
cd fftrainman
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DTRAINMAN_WITH_SDL2=ON
cmake --build build --parallel
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ctest --test-dir build --output-on-failure
```

Fedora: `sudo dnf install gcc-c++ cmake SDL2-devel python3 git`. Arch: `sudo pacman -S base-devel cmake sdl2 python git`.
The game is `build/foundation/fftrainman_game` with the font beside it.

The `SDL_*DRIVER=dummy` variables only let the SDL tests run without a display (as CI does).

## Running

From a build:

```sh
build/foundation/fftrainman_game --sp /path/to/Chapter1.sp --jar /path/to/Final_Fantasy_Legends.jar --saves saves
```

(Windows: `build-field\foundation\Release\fftrainman_game.exe` with the same options.) Run it without
arguments for the full option list. `--game FOLDER` in place of `--sp` offers every chapter in that folder (Title > Story select). `--jar` is optional but supplies system text.

From a release package: create a `game` folder next to the launcher, copy your `.sp` chapters and
`Final_Fantasy_Legends.jar` into it, then run `play-fftrainman.cmd` (Windows),
`./play-fftrainman.sh` (Linux tar.gz; needs `libsdl2-2.0-0`) or the AppImage
(`chmod +x FFTrainman-*.AppImage`; the `game` folder goes next to the AppImage, or set
`FFTRAINMAN_GAME_DIR`). Saves go to a `saves` folder in the same place.

Controls: arrow keys / WASD move; Enter / Z / Space confirm and talk; X / Backspace cancel and open the
game's menu; C is the phone's left soft key (volume, save points, sorting); Q / E previous and next member
in the menus; P the pause of a battle; Esc / Tab open the pause menu (save, options, title).

## Packaging a release

`tools/trainman/package_release.py` turns a finished SDL2 build into the release archives:

```sh
# Windows (after the Windows build above)
python -B tools/trainman/package_release.py --build build-field --platform windows --out dist \
  --sdl-license local/deps/SDL2-2.32.10/LICENSE.txt
# Linux tar.gz (add --appimagetool PATH --sdl-lib PATH/libSDL2-2.0.so.0 for the AppImage)
python3 -B tools/trainman/package_release.py --build build --platform linux --out dist
```

`--rebuilder build/rebuilder/rebuilder` adds the program that rebuilds the lost chapters. Make it first, with a Python that has Tk:

```sh
python -m pip install -r packaging/rebuilder/requirements.txt
python -B tools/trainman/build_rebuilder.py --oracle path/to/FFOracle --out build/rebuilder
```

`packaging/rebuilder/fforacle.json` pins the FFOracle commit; raise it when the rebuilt chapters improve there.

Each package holds the game executable, `SDL2.dll` (Windows) or the bundled SDL2 library
(AppImage only), the PixelMplus font, the launcher, `LICENSE`, `NOTICE.md`, third-party licences,
the changelog and `README-RELEASE.txt`, plus an empty `game` folder. Never add game files.

### Automated releases (GitHub Actions)

`.github/workflows/release.yml` builds with MSVC (`windows-2022`) and GCC (`ubuntu-22.04`), runs
CTest on every push to `main` and every pull request, and on a `v*` tag also packages the Windows
zip, the Linux tar.gz and the AppImage (appimagetool 1.9.0, hash-pinned) and publishes the GitHub
release with that version's CHANGELOG section and `SHA256SUMS.txt`. To release:

1. Bump the version (`VERSION`, root `CMakeLists.txt`, `foundation/include/trainman/foundation.hpp`,
   README title) and promote `[Unreleased]` in `CHANGELOG.md` to the new version.
2. Commit and push `main`; wait for the build to pass.
3. `git tag v0.0.N && git push origin v0.0.N`. The workflow checks that the tag matches `VERSION`.

## Troubleshooting

- **`Could not find a package configuration file provided by "SDL2"`**: on Windows pass the
  `-DSDL2_DIR=…/local/deps/SDL2-2.32.10/cmake` option exactly as above; on Linux install
  `libsdl2-dev`.
- **Japanese text shows as `?` or mojibake in MSVC builds**: the build sets `/utf-8`; use the
  provided CMake files, do not add source files to a hand-made project.
- **`SDL2.dll was not found`** when starting the exe from elsewhere: keep `SDL2.dll` next to
  `fftrainman_game.exe`.
- **Saves are shown as damaged**: saves from versions before 0.0.10 use an older format and are refused.
- **The game says your files are missing**: check the `game` folder (packages) or the `--sp` path.
