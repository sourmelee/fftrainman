"""Fetch hash-pinned test-only MFi parser sources into FFTrainman/local; never runs them."""
import hashlib
import argparse
import json
from pathlib import Path
from urllib.request import urlopen

MANIFEST = Path(__file__).parent / "reference" / "mld-parser-source.json"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scheduler", action="store_true", help="also prepare the pinned loop scheduler")
    args = parser.parse_args()
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    if args.scheduler:
        extra = json.loads(MANIFEST.with_name("mld-scheduler-source.json").read_text(encoding="utf-8"))
        if extra["commit"] != manifest["commit"]:
            raise ValueError("reference revisions differ")
        manifest["files"].update(extra["files"])
    output = Path(__file__).resolve().parents[2] / "local" / "mfi-reference"
    for path, digest in manifest["files"].items():
        scheduler_files = ("src/mld/semantic/NativeEventScheduler.java", "src/mld/semantic/LoopModel.java")
        if path not in ("LICENSE", *scheduler_files) and not (path.startswith(("src/mld/format/", "src/mld/decode/")) and path.endswith(".java")):
            raise ValueError("unexpected reference source path")
        if ".." in Path(path).parts:
            raise ValueError("unexpected reference path traversal")
        target = output / path
        if target.exists():
            data = target.read_bytes()
        else:
            url = f"https://raw.githubusercontent.com/Magstic/MLD_Player/{manifest['commit']}/{path}"
            with urlopen(url, timeout=30) as source:
                data = source.read(1024 * 1024 + 1)
        if len(data) > 1024 * 1024 or hashlib.sha256(data).hexdigest() != digest:
            raise ValueError("reference source identity mismatch: " + path)
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists():
            target.write_bytes(data)
    print(f"Verified {len(manifest['files'])} pinned reference files in local/mfi-reference")


if __name__ == "__main__":
    main()
