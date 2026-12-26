"""Pack FFOracle's tools/chapter_rebuilder.py as a program for the FFTrainman release.

    python -m pip install -r packaging/rebuilder/requirements.txt
    python -B tools/trainman/build_rebuilder.py --oracle path/to/FFOracle --out build/rebuilder

FFOracle (GPL-3) is taken at the commit in packaging/rebuilder/fforacle.json. The result is a folder
"rebuilder" with the program, its Python and its data (recipes: no game files). It is started by
Title > Story select > Rebuild the lost chapters.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
from importlib import metadata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DATA = ("approved_ports.json", "approved_ports", "palette_shape_candidates.json", "bridge_titles.json", "custom_palettes.json", "cpk_to_mc.json",
        "phone_texts.json", "cpk_to_mc_overrides.json", "mc_overrides.json", "sheet_anim.json", "tileset_geometry_rules.json", "tileset_recipes.json", "tileset_candidates", "drafts")
UNUSED = ("scipy", "matplotlib", "cv2", "pandas", "unicorn", "capstone", "IPython", "pytest", "setuptools", "fontTools", "torch")


def check_source(oracle, expected):
    """Verify inputs before replacing a previous build or writing its source label."""
    def git(*args):
        return subprocess.check_output(["git", "-C", str(oracle), *args], text=True).strip()

    if Path(git("rev-parse", "--show-toplevel")).resolve() != oracle.resolve():
        raise ValueError("--oracle must name the root of the FFOracle checkout")
    actual = git("rev-parse", "HEAD")
    if actual != expected:
        raise ValueError(f"expected FFOracle commit {expected}, found {actual}")
    if git("status", "--porcelain", "--untracked-files=normal"):
        raise ValueError("FFOracle has local changes. Use a clean checkout of the pinned commit.")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--oracle", required=True, help="a checkout of FFOracle")
    p.add_argument("--out", required=True, help="folder that gets the folder 'rebuilder'")
    args = p.parse_args()
    oracle, out = Path(args.oracle).resolve(), Path(args.out).resolve()
    pin = json.loads((ROOT / "packaging" / "rebuilder" / "fforacle.json").read_text(encoding="utf-8"))
    try:
        check_source(oracle, pin["commit"])
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        p.error(f"Cannot verify FFOracle source: {exc}")
    work = out / "work"
    shutil.rmtree(out / "rebuilder", ignore_errors=True)
    command = [sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--onedir", "--name", "chapter_rebuilder", "--distpath", str(work / "dist"),
               "--workpath", str(work / "build"), "--specpath", str(work), "--paths", str(oracle), "--hidden-import", "PIL.ImageTk", "--collect-all", "soundfile"]
    for name in DATA:
        if (oracle / "data" / name).exists():
            command += ["--add-data", f"{oracle / 'data' / name}{os.pathsep}{'data/' + name if (oracle / 'data' / name).is_dir() else 'data'}"]
    sentinel = oracle / "ffd" / "titles" / "ffsentinel"
    for name in ("tools", "data", "SOURCE.json"):
        if (sentinel / name).exists():
            command += ["--add-data", f"{sentinel / name}{os.pathsep}{'ffd/titles/ffsentinel/' + name if (sentinel / name).is_dir() else 'ffd/titles/ffsentinel'}"]
    for f in sorted((oracle / "ffd").rglob("*")):                            # tables that lie beside the modules
        inside = f.relative_to(oracle)
        if f.is_file() and f.suffix not in (".py", ".pyc") and "titles" not in inside.parts and "__pycache__" not in inside.parts:
            command += ["--add-data", f"{f}{os.pathsep}{inside.parent.as_posix()}"]
    for name in UNUSED:
        command += ["--exclude-module", name]
    if os.name == "nt":
        command.append("--windowed")
    subprocess.run(command + [str(oracle / "tools" / "chapter_rebuilder.py")], check=True)
    made = work / "dist" / "chapter_rebuilder"
    subprocess.run([str(made / ("chapter_rebuilder.exe" if os.name == "nt" else "chapter_rebuilder")), "--self-test"], check=True, timeout=300)
    shutil.move(str(made), str(out / "rebuilder"))
    (out / "rebuilder" / "SOURCE.txt").write_text(
        f"Made from FFOracle {pin['version']}, commit {pin['commit']}: {pin['repository']}\nLicence: GPL-3.0 (LICENSE-FFOracle.txt). It holds no game files.\n", encoding="utf-8")
    shutil.copy2(oracle / "LICENSE", out / "rebuilder" / "LICENSE-FFOracle.txt")
    licenses = out / "rebuilder" / "licenses"
    licenses.mkdir()
    for name in ("numpy", "pillow", "soundfile", "pyinstaller"):
        for f in metadata.files(name) or ():
            if any(word in f.name.upper() for word in ("LICENSE", "LICENCE", "COPYING", "NOTICE")) and Path(f.locate()).is_file():
                target = licenses / f"{name}-{f.name}"
                target.write_bytes((target.read_bytes() + b"\n\n" if target.exists() else b"") + Path(f.locate()).read_bytes())
    for folder in (Path(sys.base_prefix), Path(os.__file__).parent):
        if (folder / "LICENSE.txt").is_file():
            shutil.copy2(folder / "LICENSE.txt", licenses / "Python-LICENSE.txt")
    size = sum(f.stat().st_size for f in (out / "rebuilder").rglob("*") if f.is_file())
    print(f"{out / 'rebuilder'}: {size / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
