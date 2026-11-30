"""Read-only inventory; write metadata only to an explicitly chosen local output."""
import argparse
import hashlib
import json
import zipfile
from pathlib import Path


def inventory(root):
    root = Path(root).resolve()
    records = []
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in {".jar", ".jam", ".sp"}:
            continue
        data = path.read_bytes()
        entry = {"path": path.relative_to(root).as_posix(), "bytes": len(data),
                 "sha256": hashlib.sha256(data).hexdigest()}
        if path.suffix.lower() == ".jar":
            with zipfile.ZipFile(path) as archive:
                entry["zip_crc_error"] = archive.testzip()
                classes = [n for n in archive.namelist() if n.endswith(".class")]
                entry["class_count"] = len(classes)
                entry["class_versions"] = sorted({int.from_bytes(archive.read(n)[6:8], "big") for n in classes})
        elif path.suffix.lower() == ".jam":
            fields = dict(line.split("=", 1) for line in data.decode("cp932").splitlines() if "=" in line)
            fields = {k.strip(): v.strip() for k, v in fields.items()}
            # Do not export titles, endpoint URLs or embedded game content.
            entry["descriptor"] = {key: fields.get(key) for key in
                ("AppVer", "AppSize", "AppParam", "DrawArea", "AppClass", "SPsize", "LastModified")}
        else:
            entry["body_bytes"] = max(0, len(data) - 64)
            entry["app_data_version"] = data[70] if len(data) > 70 else None
            entry["sync_flag"] = data[75] if len(data) > 75 else None
        records.append(entry)
    return {"schema": 1, "files": records, "authority": "user-supplied recovery; latest release not established"}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root")
    parser.add_argument("output")
    args = parser.parse_args()
    output = Path(args.output)
    root = Path(args.root).resolve()
    if output.resolve() == root or root in output.resolve().parents:
        parser.error("output must be outside the read-only Mobile directory")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(inventory(root), indent=2) + "\n", encoding="utf-8")
