"""Discover original files and run FFOracle's approved imports."""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import sys

from asset_import import catalog_choices, import_profile, restore_music_loops
from profile_store import REPO, installation, read_profile, sha256


def normalized(name):
    return re.sub(r"[^a-z0-9]", "", name.casefold())


def discover(sources, slots, previous=None):
    """Search one folder at a time so a new source overrides a remembered one."""
    names = {normalized(slot): slot for slot in slots if slot != "Android leftovers"}
    found = {}
    ignored = set()
    for root in dict.fromkeys(folder.resolve() for folder in sources):
        if not root.is_dir():
            continue
        candidates = {}
        for path in sorted(root.iterdir()):
            if not path.is_file():
                continue
            if path.suffix.casefold() == ".obb":
                key = "obb"
            elif path.suffix.casefold() == ".sp":
                stem = re.sub(r"-[0-9a-f]{12}$", "", path.stem, flags=re.I)
                key = names.get(normalized(stem))
                if not key:
                    ignored.add(path.name)
                    continue
            else:
                continue
            if key not in found:
                candidates.setdefault(key, []).append(path)
        for key, choices in candidates.items():
            if len(choices) > 1 and len({sha256(path) for path in choices}) != 1:
                files = ", ".join(path.name for path in choices)
                raise ValueError(f"Found different files for {key} in {root}: {files}. "
                                 "Choose a folder containing the intended version.")
            found[key] = choices[0]
    if previous:
        inputs = previous["inputs"]
        for key, source in {"obb": inputs["obb"], **inputs["chapters"]}.items():
            path = Path(source["path"])
            if key not in found and (key == "obb" or key in slots) and path.is_file():
                found[key] = path
    obb = found.pop("obb", None)
    return {"obb": str(obb) if obb else None,
            "chapters": {key: str(path) for key, path in sorted(found.items())},
            "ignored_scratchpads": sorted(ignored)}


def check_data(oracle, root, save):
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.formats.ffseraph_save import decode, replay_data_fingerprint

    expected = decode(save.read_bytes())["meta"]["game_data"] if save else None
    actual = replay_data_fingerprint(root)
    return {"fingerprint": f"{actual:016x}",
            "expected": f"{expected:016x}" if expected is not None else None,
            "matches": actual == expected if expected is not None else None}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    internal = Path(sys._MEIPASS) if getattr(sys, "frozen", False) else (
        Path(os.environ["FFSERAPH_ORACLE_DIR"]) if os.environ.get("FFSERAPH_ORACLE_DIR") else
        next((REPO.parent / name for name in ("FFOracle", "Python")
              if (REPO.parent / name / "ffd").is_dir()), REPO.parent / "FFOracle"))
    parser.add_argument("--oracle", type=Path, default=internal)
    parser.add_argument("--install", type=Path, default=installation())
    parser.add_argument("--workspace", type=Path)
    parser.add_argument("--folder", type=Path)
    parser.add_argument("--recipe", action="append", default=None)
    parser.add_argument("--game-data", type=Path)
    parser.add_argument("--save-file", type=Path)
    pin = json.loads(Path(__file__).with_name("recipe-source.json").read_text(encoding="utf-8"))
    parser.add_argument("--version", action="version",
                        version=f"FFOracleConverter {pin['fforacle_version']} ({pin['commit']})")
    parser.add_argument("action", choices=("scan", "import", "check-data", "restore-music-loops"))
    args = parser.parse_args(argv)
    try:
        if args.action == "check-data":
            if args.game_data is None:
                raise ValueError("Select an extracted game-data folder.")
            print(json.dumps(check_data(args.oracle, args.game_data, args.save_file)))
            return 0
        install = args.install.resolve()
        workspace = (args.workspace or install / "launcher-data").resolve()
        if args.action == "restore-music-loops":
            print(json.dumps({"music_tracks": restore_music_loops(workspace, args.oracle)}))
            return 0
        previous = read_profile(workspace)
        slots, optional = catalog_choices(args.oracle)
        folders = [args.folder] if args.folder else []
        selection = discover([*folders, install, install / "raw_data"], slots, previous)
        if args.action == "scan":
            print(json.dumps({**selection, "optional": optional,
                              "enabled": previous["inputs"]["optional"] if previous else []}))
            return 0
        if not selection["obb"]:
            raise ValueError("No Android OBB found. Place it beside the launcher or choose its folder.")
        recipes = args.recipe if args.recipe is not None else previous["inputs"]["optional"] if previous else []
        profile = import_profile(workspace, args.oracle, selection["obb"], selection["chapters"], None,
                                 [recipe for recipe in recipes if recipe], log=lambda _: None)
        print(json.dumps({"png_count": len(profile["assets"]), "skipped": len(profile["skipped"]),
                          "excluded": len(profile["excluded"])}))
    except (ValueError, OSError) as error:
        print(str(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
