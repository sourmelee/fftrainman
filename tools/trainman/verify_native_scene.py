"""Compare native scene bundles with the offline preparer (doja/field/native-scene-v1).

For each chapter/map pair, builds the FTFIELD2 bundle twice: with prepare_field.py
(FFOracle + Pillow) and with ``fftrainman_field --write-scene`` (native C++). Decoded
content must be identical: grid, spawn, collision masks, both tile layers, the avatar
atlas, every object sprite and position, every event command, and the message bindings
with their page counts. Text panels are drawn by different rasterizers (Pillow/FreeType
vs stb_truetype with thresholded coverage); their differing pixels are counted, not required
to be zero. Bundles stay in ignored local storage; the report holds counts only.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import zlib

DEFAULT_CASES = ["Chapter1:500", "Chapter1:501", "Chapter1:503", "Chapter1:400", "Chapter1:200",
                 "Chapter1:600", "Chapter1:700", "Chapter3:102"]


def parse_bundle(data):
    if data[:7] != b"FTFIELD" or data[7:8] != b"2":
        raise ValueError("not FTFIELD2")
    body = data[12:]
    if zlib.crc32(body) != struct.unpack_from("<I", data, 8)[0]:
        raise ValueError("crc")
    pos = 0

    def word():
        nonlocal pos
        value = struct.unpack_from("<I", body, pos)[0]
        pos += 4
        return value

    def raw(count):
        nonlocal pos
        chunk = body[pos:pos + count]
        pos += count
        return chunk

    def surface():
        w, h = word(), word()
        return (w, h, raw(w * h * 4))

    w, h, sx, sy = word(), word(), word(), word()
    bundle = {"grid": (w, h), "spawn": (sx, sy), "masks": raw(w * h)}
    for name in ("lower", "upper", "avatar", "name", "help", "info", "nothing"):
        bundle[name] = surface()
    bundle["objects"] = [(word(), word(), surface()) for _ in range(word())]
    bundle["programs"] = []
    for _ in range(word()):
        bundle["programs"].append([raw(word()) for _ in range(word())])
    bundle["messages"] = {}
    for _ in range(word()):
        bank, ident, pages = word(), word(), word()
        bundle["messages"][(bank, ident)] = [surface() for _ in range(pages)]
    if pos != len(body):
        raise ValueError("trailing bytes")
    return bundle


def glyph_mask_difference(a, b):
    """White pixels at >= 50% coverage inside the frame; the native renderer thresholds coverage."""
    if a[:2] != b[:2]:
        return a[0] * a[1]
    w, h = a[:2]
    def mask(s):
        return {(x, y) for y in range(1, h - 1) for x in range(1, w - 1)
                if s[2][4 * (y * w + x) + 2] >= 128}
    return len(mask(a) ^ mask(b))


def pixel_difference(a, b):
    if a[:2] != b[:2]:
        return a[0] * a[1]
    return sum(1 for i in range(0, len(a[2]), 4) if a[2][i:i + 4] != b[2][i:i + 4])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--field-app", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--cases", nargs="*", default=DEFAULT_CASES, help="Chapter:map pairs")
    parser.add_argument("--python", default=sys.executable)
    args = parser.parse_args()
    mobile, output = Path(args.mobile).resolve(), Path(args.output).resolve()
    jar = mobile / "Final_Fantasy_Legends.jar"
    tools = Path(__file__).resolve().parent
    output.mkdir(parents=True, exist_ok=True)
    results, failures = {}, 0
    for case in args.cases:
        chapter, map_id = case.split(":")
        sp = mobile / "Scratchpads" / f"{chapter}.sp"
        work = output / f"{chapter}-{map_id}"
        reference_run = subprocess.run([args.python, "-B", str(tools / "prepare_field.py"), "--oracle", args.oracle,
                                        "--scratchpad", str(sp), "--jar", str(jar), "--map", map_id,
                                        "--output", str(work / "reference"), "--expand-member-names"],
                                       capture_output=True, text=True, timeout=600)
        native_path = work / "native.ftf"
        work.mkdir(parents=True, exist_ok=True)
        native_run = subprocess.run([args.field_app, "--sp", str(sp), "--jar", str(jar), "--map", map_id,
                                     "--write-scene", str(native_path)], capture_output=True, text=True, timeout=600)
        entry = {}
        if reference_run.returncode or native_run.returncode:
            ref_error = reference_run.stderr.strip().splitlines()[-1:] if reference_run.returncode else []
            nat_error = native_run.stderr.strip().splitlines()[-1:] if native_run.returncode else []
            entry = {"reference_error": ref_error, "native_error": nat_error,
                     "agreement": bool(reference_run.returncode and native_run.returncode)}
            failures += 0 if entry["agreement"] else 1
            results[case] = entry
            print(case, "both rejected" if entry["agreement"] else "one side rejected", file=sys.stderr)
            continue
        reference = parse_bundle((work / "reference" / "scene.ftf").read_bytes())
        native = parse_bundle(native_path.read_bytes())
        exact = {
            "grid": reference["grid"] == native["grid"],
            "spawn": reference["spawn"] == native["spawn"],
            "masks": reference["masks"] == native["masks"],
            "lower_layer": reference["lower"] == native["lower"],
            "upper_layer": reference["upper"] == native["upper"],
            "avatar_atlas": reference["avatar"] == native["avatar"],
            "object_positions": [o[:2] for o in reference["objects"]] == [o[:2] for o in native["objects"]],
            "object_sprites": [o[2] for o in reference["objects"]] == [o[2] for o in native["objects"]],
            "event_programs": reference["programs"] == native["programs"],
            "message_bindings": {k: len(v) for k, v in reference["messages"].items()} ==
                                {k: len(v) for k, v in native["messages"].items()},
        }
        # Game text (map name, dialogue) must match glyph-for-glyph; FFTrainman's own
        # help/notice panels contain ASCII punctuation the two rasterizers round differently.
        text_pixels, text_total, glyph_mismatch, authored_mismatch = 0, 0, 0, 0
        game = [(reference["name"], native["name"])]
        for key, pages in reference["messages"].items():
            game += list(zip(pages, native["messages"].get(key, [])))
        authored = [(reference[n], native[n]) for n in ("help", "info", "nothing")]
        for a, b in game + authored:
            text_pixels += pixel_difference(a, b)
            text_total += a[0] * a[1]
        glyph_mismatch = sum(glyph_mask_difference(a, b) for a, b in game)
        authored_mismatch = sum(glyph_mask_difference(a, b) for a, b in authored)
        exact["game_text_glyphs"] = glyph_mismatch == 0
        entry = {"exact": exact, "objects": len(native["objects"]), "messages": len(native["messages"]),
                 "text_pixels_differing": text_pixels, "text_pixels_total": text_total,
                 "game_text_glyph_mismatches": glyph_mismatch, "authored_text_glyph_mismatches": authored_mismatch,
                 "native": json.loads(native_run.stdout)}
        if not all(exact.values()):
            failures += 1
        results[case] = entry
        print(case, "exact" if all(exact.values()) else "DIFFERENT", f"text {text_pixels}/{text_total}", file=sys.stderr)
    app = Path(args.field_app).resolve()
    report = {"contract": "doja/field/native-scene-v1", "field_app_sha256": hashlib.sha256(app.read_bytes()).hexdigest(),
              "cases": results, "failures": failures}
    (output / "native-scene.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if failures:
        raise SystemExit(f"{failures} differing cases")


if __name__ == "__main__":
    main()
