#!/usr/bin/env python3
"""Compares the screen change between states (class_20.method_1013) with the original jar.

The jar runs in the JVM oracle from boot: the logo gives way to the title (white fade out and
in), New Game leaves the title (bars close), and from the menu's options the game returns to
the title (bars close and open). Every frame of a change is recorded with class_20's registers
and a picture. The native probe gives the same change frame by frame: registers and the cover's
fills. The fills are laid over the jar's own kept picture (the frame of the call for the way
out, the last frame for the way in, where the cover is empty) with the DoJa stub's blending and
compared with the jar's pictures pixel by pixel.
Needs local game files; nothing here is committed output. Usage:
  verify_screen_change.py --oracle FFO --game MOBILE_DIR --native PROBE --out DIR
"""
import argparse, json, subprocess, sys, threading
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_menu as VM

REG = (897, 898, 905, 906, 907, 909, 910, 1027)
TO_TITLE = "soft2 wait*3 down*5 select wait*3 up select wait*4 up wait*2 select wait*30"   # menu, options, last row, yes


def record(a, out):
    sys.path.insert(0, a.oracle)
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index
    game = Path(a.game)
    index = build_jar_index(game / "Decompiled_Java_Classes", game / "Final_Fantasy_Legends.jar")
    J.BUILD_DIR = out.parent / "jvm-build"; J.ensure_built()
    F = lambda n: [index["fields"][n][0], "%s:%s" % tuple(index["fields"][n][1:])]
    jvm = J.MobileJVM(jar=game / "Final_Fantasy_Legends.jar")
    t = threading.Timer(1200, jvm.proc.kill); t.daemon = True; t.start()
    jvm.boot(game / "Scratchpads" / (a.chapter + ".sp"), seed=1)
    ops = [{"op": "get", "path": F(f"class_20.field_{n}"), "depth": 2} for n in REG] + [{"op": "get", "path": F("class_20.field_908"), "depth": 3}]
    rows = []

    def frame(held=0, new=None, shot=True):
        jvm.step(1, input=[[0, held, new]])
        v = [x.get("value", x) if isinstance(x, dict) else x for x in jvm.batch(ops)]
        r = {str(n): (int(x) if not isinstance(x, list) else x) for n, x in zip(REG + (908,), v)}
        r["k"] = len(rows)
        if shot: jvm.screenshot(str(out / f"j{r['k']:05d}.png"))
        rows.append(r)
        return r

    for _ in range(180): frame()                                             # the logo, then the title
    for held, new in VM.frames("select wait*8 up wait*8 select", 1): frame(held, new)   # any key; New Game
    g = lambda n: jvm.get(F(n), depth=3)
    while g("class_20.field_897") != 3 or g("class_10.field_314") != 65536: frame()
    jvm.call(*index["methods"]["class_10.method_189"], 0, 100, -1, 0, 0, 0, False, False)   # a quiet map
    for _ in range(40): frame(shot=False)
    for held, new in VM.frames(TO_TITLE, 1): frame(held, new)
    for _ in range(4): frame()
    jvm.close() if hasattr(jvm, "close") else jvm.proc.kill()
    return rows


def spans(rows):
    """[(first frame, last frame)] of each change: from the frame of the call to the last frozen one."""
    out, start = [], None
    for r in rows:
        if r["905"] and start is None: start = r["k"]
        if not r["905"] and start is not None: out.append((start, r["k"] - 1)); start = None
    return out


def lay(picture, fills):
    import numpy as np
    img = picture.copy()
    for x, y, w, h, argb in fills:
        al = argb >> 24 & 255
        if al == 0: continue
        c = np.array([argb >> 16 & 255, argb >> 8 & 255, argb & 255], dtype=np.int32)
        part = img[max(y, 0):y + h, max(x, 0):x + w]
        part[...] = c if al >= 255 else (c * al + part * (255 - al)) // 255
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--oracle", required=True); ap.add_argument("--game", required=True); ap.add_argument("--native", required=True)
    ap.add_argument("--out", required=True); ap.add_argument("--chapter", default="Chapter1"); ap.add_argument("--reuse", action="store_true")
    a = ap.parse_args()
    import numpy as np
    from PIL import Image
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    rec = out / "jar.json"
    if not (a.reuse and rec.exists()): rec.write_text(json.dumps(record(a, out)))
    rows = json.loads(rec.read_text())
    shot = lambda k: np.asarray(Image.open(out / f"j{k:05d}.png").convert("RGB"), dtype=np.int32)
    report = {"contract": "trainman/screen-change-v1", "changes": []}
    bad = 0
    for first, last in spans(rows):
        call = rows[first]
        nxt, (kout, kin) = call["910"], call["908"]
        native = [json.loads(l) for l in subprocess.run([a.native, str(nxt), str(kout), str(kin)], capture_output=True, text=True, check=True).stdout.splitlines()]
        frozen = [n for n in native if n.get("f905")]
        entry = {"frames": [first, last], "method_1013": [nxt, kout, kin], "jar_frames": last - first + 1, "native_frames": len(frozen),
                 "register_differences": [], "pictures_compared": 0, "pixels_differing": 0, "state_changed_in_frame": None, "native_asked_in_frame": None}
        asked = [n["frame"] for n in frozen if n["switched"]]
        entry["native_asked_in_frame"] = asked[0] if asked else None
        for i in range(first, last + 1):
            if rows[i]["897"] == nxt and rows[i - 1]["897"] != nxt: entry["state_changed_in_frame"] = i - first
        if len(frozen) != last - first + 1 or entry["state_changed_in_frame"] != entry["native_asked_in_frame"]: entry["register_differences"].append("length or state frame")
        for n in frozen[:last - first + 1]:
            j = rows[first + n["frame"]]
            for key in ("906", "907", "909", "910", "1027"):
                if j[key] != n["f" + key]: entry["register_differences"].append([n["frame"], key, j[key], n["f" + key]])
        # pictures: the way out lies over the frame of the call, the way in over its last frame
        out_last = max((n["frame"] for n in frozen if n["f906"] == 0), default=0)
        for n in frozen[:last - first + 1]:
            kept = shot(first) if n["f906"] == 0 else shot(last)
            if n["f906"] == 0 and n["frame"] == 0 and any(f[4] >> 24 for f in n["fills"]): entry["register_differences"].append("a cover in the frame of the call")
            want = lay(kept, n["fills"])
            diff = int((want != shot(first + n["frame"])).any(axis=2).sum())
            entry["pictures_compared"] += 1; entry["pixels_differing"] += diff
            if diff: entry.setdefault("pictures_differing", []).append([n["frame"], diff])
        entry["way_out_frames"] = out_last + 1
        bad += bool(entry["register_differences"]) + bool(entry["pixels_differing"])
        report["changes"].append(entry)
        print("change", entry["method_1013"], "frames", entry["frames"], "jar", entry["jar_frames"], "native", entry["native_frames"],
              "state changed in frame", entry["state_changed_in_frame"], "/", entry["native_asked_in_frame"],
              "registers:", entry["register_differences"] or "equal", "pictures", entry["pictures_compared"], "pixels differing", entry["pixels_differing"])
    (out / "report.json").write_text(json.dumps(report, indent=1))
    print("changes", len(report["changes"]), "differing", bad)
    return 1 if bad or not report["changes"] else 0


if __name__ == "__main__":
    sys.exit(main())
