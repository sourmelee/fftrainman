"""Package an FFTrainman release from a finished SDL2 build.

    python -B tools/trainman/package_release.py --build build --platform windows --out dist
    python -B tools/trainman/package_release.py --build build --platform linux --out dist \
        [--appimagetool path/to/appimagetool] [--sdl-lib /usr/lib/x86_64-linux-gnu/libSDL2-2.0.so.0]

Produces fftrainman-<version>-windows-x64.zip, fftrainman-<version>-linux-x86_64.tar.gz and,
with --appimagetool, FFTrainman-<version>-x86_64.AppImage. Packages hold the engine, its font,
licences and a launcher. They never contain game files: players supply their own Chapter1.sp
and Final_Fantasy_Legends.jar in a "game" folder.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import tarfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
README = """FFTrainman {version} ({platform})
=======================================

FFTrainman is an independent engine for the i-mode (DoJa) Final Fantasy Legends.
It contains NO game files. You need your own copy of:

  Chapter1.sp                  (at least one chapter's scratchpad, .sp)
  Final_Fantasy_Legends.jar    (recommended: system messages and menu text)

Setup
-----
1. Make a folder named "game" {where}.
2. Copy your .sp chapters and Final_Fantasy_Legends.jar into it.
3. {run}

Chapters: Title > Story select shows every .sp in the "game" folder and remembers the
one you play. Load Game opens the chapter that a save belongs to.

The lost chapters: only six .sp files are known (Chapters 1, 3, 4, 5, the Gladiators'
Hall and an older Prologue). Title > Story select > "Rebuild the lost chapters..."
opens a small window that makes the other nine from YOUR Android version of the game
(Final Fantasy Dimensions, main.obb; put it into "game" or choose it) and your .sp
files. It takes about five minutes. They are new work after the Android version, not
recovered originals; README.txt and report.json beside them say what stands in for
what. Do not share them: they hold game data.

English: the same window has a button "English texts only". It makes english.ftlang
from your main.obb in some seconds. Then choose English under Options.

Saves go to a "saves" folder {where}. Saves from versions before 0.0.10 are refused.

Controls: arrow keys / WASD move, Enter / Z / Space confirm, X / Backspace cancel and
open the game's menu, C the phone's left soft key (volume, save points, sorting),
Q / E previous and next member in the menus, P the pause of a battle, Esc / Tab pause menu (save, options, title). Extra command-line options are passed
through to fftrainman_game (run it with no arguments for the list).
During name entry, Backspace deletes. End or Shift+Enter selects OK. Press Up
then Enter to confirm Yes. With the starting name selected, use Enter, Up, Enter.

State of the game (see the repository's README and HANDOFF.md): New Game runs
Chapter 1 natively - the field and its scripts, battles, the original's menus, shops
and name entry, music and sound effects. An automatic explorer plays Chapters 1, 3,
4 and 5 to their ends; a player has not yet. Anything that stops is shown with its reason.

Source, build guide and issue tracker: https://github.com/sourmelee/fftrainman
Licence: GPL-3.0-or-later (LICENSE). Third-party notices: NOTICE.md and licenses/.
"""
PLATFORM_TEXT = {
    "windows": ("next to play-fftrainman.cmd", "Double-click play-fftrainman.cmd."),
    "linux": ("next to play-fftrainman.sh", "Run ./play-fftrainman.sh (needs SDL2: sudo apt install libsdl2-2.0-0)."),
    "appimage": ("next to the AppImage file", "chmod +x the AppImage and run it (or set FFTRAINMAN_GAME_DIR)."),
}


def version():
    return (ROOT / "VERSION").read_text(encoding="utf-8").strip()


def find_binary(build, name):
    candidates = [build / "foundation" / "Release" / name, build / "foundation" / name]
    for c in candidates:
        if c.is_file():
            return c
    raise SystemExit(f"{name} not found under {build}/foundation; build with -DTRAINMAN_WITH_SDL2=ON first")


def common_files(stage, platform):
    font = ROOT / "third_party" / "pixelmplus"
    shutil.copy2(font / "PixelMplus12-Regular.ttf", stage / "PixelMplus12-Regular.ttf")
    lic = stage / "licenses"
    lic.mkdir(exist_ok=True)
    shutil.copy2(font / "LICENSE_E", lic / "PixelMplus-LICENSE_E.txt")
    shutil.copy2(ROOT / "LICENSE", stage / "LICENSE")
    shutil.copy2(ROOT / "NOTICE.md", stage / "NOTICE.md")
    shutil.copy2(ROOT / "CHANGELOG.md", stage / "CHANGELOG.md")
    where, run = PLATFORM_TEXT[platform]
    text = README.format(version=version(), platform=platform, where=where, run=run)
    newline = "\r\n" if platform == "windows" else "\n"
    (stage / "README-RELEASE.txt").write_text(text.replace("\n", newline), encoding="utf-8", newline="")
    (stage / "game").mkdir(exist_ok=True)
    (stage / "game" / "PUT-YOUR-GAME-FILES-HERE.txt").write_text(
        "Copy your own .sp chapters and Final_Fantasy_Legends.jar into this folder.\n", encoding="utf-8")


def sdl_license(stage, sdl_license_file):
    if sdl_license_file and Path(sdl_license_file).is_file():
        shutil.copy2(sdl_license_file, stage / "licenses" / "SDL2-LICENSE.txt")
    else:
        (stage / "licenses" / "SDL2-LICENSE.txt").write_text(
            "SDL2 (https://libsdl.org) is distributed under the zlib licence.\n", encoding="utf-8")


def add_rebuilder(folder, rebuilder):
    """The program that makes the lost chapters (tools/trainman/build_rebuilder.py) goes beside the engine."""
    if rebuilder:
        shutil.copytree(rebuilder, folder / "rebuilder", symlinks=True)


def windows(build, out, sdl_license_file, rebuilder=None):
    name = f"fftrainman-{version()}-windows-x64"
    stage = out / name
    shutil.rmtree(stage, ignore_errors=True)
    stage.mkdir(parents=True)
    exe = find_binary(build, "fftrainman_game.exe")
    shutil.copy2(exe, stage / exe.name)
    dll = exe.parent / "SDL2.dll"
    if not dll.is_file():
        raise SystemExit("SDL2.dll missing beside fftrainman_game.exe")
    shutil.copy2(dll, stage / "SDL2.dll")
    shutil.copy2(ROOT / "packaging" / "windows" / "play-fftrainman.cmd", stage / "play-fftrainman.cmd")
    common_files(stage, "windows")
    add_rebuilder(stage, rebuilder)
    sdl_license(stage, sdl_license_file)
    archive = out / f"{name}.zip"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for p in sorted(stage.rglob("*")):
            z.write(p, Path(name) / p.relative_to(stage))
    return [archive]


def linux(build, out, appimagetool, sdl_lib, sdl_license_file, rebuilder=None):
    name = f"fftrainman-{version()}-linux-x86_64"
    stage = out / name
    shutil.rmtree(stage, ignore_errors=True)
    stage.mkdir(parents=True)
    binary = find_binary(build, "fftrainman_game")
    shutil.copy2(binary, stage / "fftrainman_game")
    shutil.copy2(ROOT / "packaging" / "linux" / "play-fftrainman.sh", stage / "play-fftrainman.sh")
    for f in ("fftrainman_game", "play-fftrainman.sh"):
        os.chmod(stage / f, 0o755)
    common_files(stage, "linux")
    add_rebuilder(stage, rebuilder)
    sdl_license(stage, sdl_license_file)
    archive = out / f"{name}.tar.gz"

    def normalise(info):
        info.uid = info.gid = 0
        info.uname = info.gname = ""
        return info
    with tarfile.open(archive, "w:gz") as t:
        t.add(stage, arcname=name, filter=normalise)
    results = [archive]
    if appimagetool:
        if not sdl_lib or not Path(sdl_lib).is_file():
            raise SystemExit("--sdl-lib (libSDL2-2.0.so.0) is required for the AppImage")
        appdir = out / "FFTrainman.AppDir"
        shutil.rmtree(appdir, ignore_errors=True)
        (appdir / "usr" / "bin").mkdir(parents=True)
        (appdir / "usr" / "lib").mkdir(parents=True)
        shutil.copy2(binary, appdir / "usr" / "bin" / "fftrainman_game")
        add_rebuilder(appdir / "usr" / "bin", rebuilder)
        shutil.copy2(ROOT / "third_party" / "pixelmplus" / "PixelMplus12-Regular.ttf",
                     appdir / "usr" / "bin" / "PixelMplus12-Regular.ttf")
        shutil.copy2(Path(sdl_lib).resolve(), appdir / "usr" / "lib" / "libSDL2-2.0.so.0")
        doc = appdir / "usr" / "share" / "doc" / "fftrainman"
        doc.mkdir(parents=True)
        for f in ("LICENSE", "NOTICE.md"):
            shutil.copy2(ROOT / f, doc / f)
        shutil.copytree(stage / "licenses", doc / "licenses")
        where, run = PLATFORM_TEXT["appimage"]
        (doc / "README-RELEASE.txt").write_text(
            README.format(version=version(), platform="appimage", where=where, run=run), encoding="utf-8")
        for f in ("AppRun", "fftrainman.desktop", "fftrainman.png"):
            shutil.copy2(ROOT / "packaging" / "linux" / f, appdir / f)
        os.chmod(appdir / "AppRun", 0o755)
        os.chmod(appdir / "usr" / "bin" / "fftrainman_game", 0o755)
        image = out / f"FFTrainman-{version()}-x86_64.AppImage"
        env = dict(os.environ, ARCH="x86_64")
        subprocess.run([str(appimagetool), "--appimage-extract-and-run", "--no-appstream", str(appdir), str(image)],
                       check=True, env=env)
        results.append(image)
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", required=True)
    parser.add_argument("--platform", choices=["windows", "linux"], required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--appimagetool")
    parser.add_argument("--sdl-lib")
    parser.add_argument("--sdl-license")
    parser.add_argument("--rebuilder", help="folder made by tools/trainman/build_rebuilder.py")
    args = parser.parse_args()
    build, out = Path(args.build).resolve(), Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    if args.platform == "windows":
        files = windows(build, out, args.sdl_license, args.rebuilder)
    else:
        files = linux(build, out, args.appimagetool, args.sdl_lib, args.sdl_license, args.rebuilder)
    with open(out / "SHA256SUMS.txt", "a", encoding="utf-8") as sums:
        for f in files:
            digest = hashlib.sha256(f.read_bytes()).hexdigest()
            sums.write(f"{digest}  {f.name}\n")
            print(f.name, digest)


if __name__ == "__main__":
    main()
