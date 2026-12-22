"""Compare the field's class_2 palettes with the original Mobile jar, locally.

The original jar runs under FFOracle's JVM oracle: Chapter1.sp boots, the title starts a New
Game, and map 0 (the intro) loads. From the frame its tile sheet (slot 59) is first loaded,
class_2.field_28 (the current palettes) of the requested slots is read every frame.
trainman_mobile_field_probe runs New Game from map 0 (TRAINMAN_PALETTE_SLOTS) and prints the
same palettes per update. Both sequences are aligned at the load and compared entry by entry,
and one screenshot's background colour is compared with the native frame.

Only counts and hashes go to stdout / the report; outputs stay in --output.
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys
import threading
from pathlib import Path

from mobile_oracle_smoke import PIN


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--probe", required=True, help="trainman_mobile_field_probe")
    parser.add_argument("--font", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--frames", type=int, default=40)
    parser.add_argument("--slots", default="59")
    args = parser.parse_args()
    oracle, mobile, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.output))
    if output == oracle or oracle in output.parents or output == mobile or mobile in output.parents:
        parser.error("output must be outside read-only source directories")

    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    jar = mobile / "Final_Fantasy_Legends.jar"
    sp = mobile / "Scratchpads" / "Chapter1.sp"
    inputs = [jar, sp]

    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs}
    before = hashes()
    slots = [int(s) for s in args.slots.split()]
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index
    from PIL import Image
    output.mkdir(parents=True, exist_ok=True)
    J.BUILD_DIR = output / "jvm-build"
    J.ensure_built()
    index = build_jar_index(mobile / "Decompiled_Java_Classes", jar)

    def F(name):
        c, n, d = index["fields"][name]
        return [c, f"{n}:{d}"]
    jvm = J.MobileJVM(jar=jar)
    timer = threading.Timer(900, jvm.proc.kill)
    timer.start()
    jar_rows = []
    try:
        jvm.boot(sp, seed=1)
        jvm.step(180)
        jvm.press("select", 10)                     # PUSH ANY KEY
        jvm.press("up", 10)                         # the cursor starts on Load Game (the dump holds a save)
        jvm.press("select", 1)                      # New Game
        loaded = None
        for f in range(600):
            jvm.step(1)
            cur = jvm.get(F("class_2.field_28"), depth=2)
            if loaded is None and cur and cur[slots[0]]:
                loaded = f
            if loaded is not None:
                jar_rows.append({s: [v & 255 for v in cur[s]] if cur[s] else None for s in slots})
                if len(jar_rows) == 20:
                    jvm.screenshot(output / "jar_intro.png")
                if len(jar_rows) >= args.frames:
                    break
    finally:
        timer.cancel()
        if jvm.proc.poll() is None:
            jvm.proc.kill()
    env = dict(os.environ, TRAINMAN_PALETTE_SLOTS=" ".join(map(str, slots)))
    frames_dir = output / "native_frames"
    run = subprocess.run([args.probe, str(sp), str(jar), args.font, "0", str(args.frames), "0", str(frames_dir), "19"],
                         capture_output=True, text=True, env=env)
    native = {}
    for line in run.stdout.splitlines():
        if line.startswith("pal "):
            parts = line.split()
            native.setdefault(int(parts[1]), {})[int(parts[2])] = [int(v) for v in parts[3:]] or None
    compared = differing = 0
    first = None
    for k, row in enumerate(jar_rows):
        for s in slots:
            compared += 1
            if native.get(k, {}).get(s) != row[s]:
                differing += 1
                first = first or {"update": k, "slot": s}
    jar_px = Image.open(output / "jar_intro.png").convert("RGB").getpixel((4, 300))
    nat_files = sorted(frames_dir.glob("f00019_*.bmp"))
    nat_px = Image.open(nat_files[0]).convert("RGB").getpixel((4, 300)) if nat_files else None
    report = {"contract": "trainman/mobile-field-palette-v1", "oracle_revision": PIN,
              "inputs": {k: v for k, v in before.items()}, "inputs_unchanged": hashes() == before,
              "slots": slots, "updates_compared": len(jar_rows), "palettes_compared": compared,
              "palettes_differing": differing, "first_difference": first,
              "background_pixel": {"jar": list(jar_px), "native": list(nat_px) if nat_px else None},
              "alignment": "the first frame the jar holds slot 59 = the native update that loads map 0",
              "harness": "FFOracle JVM oracle: desktop JVM with stub DoJa graphics, virtual clock"}
    (output / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0 if differing == 0 and report["inputs_unchanged"] and jar_px == nat_px else 1


if __name__ == "__main__":
    sys.exit(main())
