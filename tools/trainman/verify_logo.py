#!/usr/bin/env python3
"""Compares the logos before the title (class_20, main-loop state 0) with the original jar.

The jar boots in the JVM oracle and runs until it asks for the title: once without a key and once
for each --keys frame with the select key pressed in that frame. Compared per frame: field_911,
field_912, whether the change to the title has been asked for, and every pixel of the picture. The
pictures hold the jar's logos and stay in --out. Usage:
  verify_logo.py --oracle FFO --game MOBILE_DIR --native trainman_logo_probe --out DIR [--keys 5 14 40]
"""
import argparse, json, subprocess, sys, threading
from pathlib import Path

sys.dont_write_bytecode = True


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("--oracle", "--game", "--native", "--out"): ap.add_argument(n, required=True)
    ap.add_argument("--chapter", default="Chapter1"); ap.add_argument("--keys", type=int, nargs="*", default=[5, 17, 18, 40, 70, 100])
    a = ap.parse_args()
    import numpy as np
    from PIL import Image
    sys.path.insert(0, a.oracle)
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index
    game, out = Path(a.game), Path(a.out); out.mkdir(parents=True, exist_ok=True)
    jar = game / "Final_Fantasy_Legends.jar"
    index = build_jar_index(game / "Decompiled_Java_Classes", jar)
    J.BUILD_DIR = out.parent / "jvm-build"; J.ensure_built()
    F = lambda n: [index["fields"][n][0], "%s:%s" % tuple(index["fields"][n][1:])]
    report = {"contract": "trainman/logo-v1", "runs": []}; bad = 0
    for key in [-1] + a.keys:
        d = out / f"key{key}"; d.mkdir(exist_ok=True)
        jvm = J.MobileJVM(jar=jar)
        t = threading.Timer(600, jvm.proc.kill); t.daemon = True; t.start()
        jvm.boot(game / "Scratchpads" / f"{a.chapter}.sp", seed=1)
        get = lambda n: jvm.get(F(f"class_20.field_{n}"), depth=2)
        rows, first = [], None
        for k in range(400):
            # frame 0 = the first one that runs the state's logic
            select = first is not None and k - first == key
            jvm.step(1, input=[[0, 1 << 20 if select else 0, ["select"] if select else None]])
            r = {"897": get(897), "911": get(911), "912": get(912), "leave": bool(get(905))}
            if first is None and r["897"] == 0 and r["911"] >= 1: first = k
            if first is None: continue
            jvm.screenshot(str(d / f"j{k - first:05d}.png")); rows.append(r)
            if r["leave"]: break
        jvm.proc.kill(); t.cancel()
        native = [json.loads(l) for l in subprocess.run([a.native, str(jar), str(d), str(key)], capture_output=True, text=True, check=True).stdout.splitlines()]
        regs, pixels = [], []
        for i, (j, n) in enumerate(zip(rows, native)):
            for f in ("911", "912", "leave"):
                if j[f] != n[f]: regs.append([i, f, j[f], n[f]])
            x = np.asarray(Image.open(d / f"j{i:05d}.png").convert("RGB"), dtype=np.int32); y = np.asarray(Image.open(d / f"n{i:05d}.ppm").convert("RGB"), dtype=np.int32)
            diff = int((x != y).any(axis=2).sum())
            if diff: pixels.append([i, diff, int(abs(x - y).max())])
        if len(rows) != len(native): regs.append(["frames", len(rows), len(native)])
        bad += bool(regs) + bool(pixels)
        report["runs"].append({"select_in_frame": key, "jar_frames": len(rows), "native_frames": len(native), "register_differences": regs, "pictures_differing": pixels})
        print("select in frame", key, "jar frames", len(rows), "native", len(native), "registers:", regs[:6] or "equal", "pictures differing:", pixels[:6] or "none", flush=True)
    (out / "report.json").write_text(json.dumps(report, indent=1))
    print("runs", len(report["runs"]), "differing", bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
