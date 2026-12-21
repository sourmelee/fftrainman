"""Compare FFTrainman's battle (layer 1) with the original Mobile jar, locally.

The original jar runs under FFOracle's JVM oracle: Chapter1.sp boots, the title loads the
dump's save, and the party walks on the world map until a random battle starts (game mode 4).
At that frame, before class_16.method_553 case 0 runs, the RNG is reseeded and everything the
setup reads is dumped (party members by research-decompile field, slots, side, speeds, caps,
the start operands). trainman_battle_probe rebuilds the battle from the dump and runs the same
frames. Compared: every actor field the probe reports after setup, class_16's state, the RNG draw
count, and each frame's pixels — the battle area (240 x 184) exactly, the HUD outside the boxes
of the strings the jar draws (FFTrainman's font differs). Frames after the jar enters phase 2
(the ATB clock, layer 2) are compared in the battle area only.

Outputs stay in --output (they hold game text and pictures); only counts and hashes belong in a
committed record.
"""
import argparse
import hashlib
import json
import subprocess
import sys
import threading
from pathlib import Path

from mobile_oracle_smoke import PIN

SEED = 20261221
ACTOR_FIELDS = (683, 686, 687, 688, 689, 690, 691, 692, 693, 694, 695, 696, 697, 698, 699, 700, 701, 702, 703, 704,
                705, 706, 707, 708, 711, 712, 713, 714, 715, 716, 717, 718, 721, 722, 723, 724, 737, 738, 739, 740,
                741, 742, 743, 744, 745, 768, 769, 800, 813, 814)
STATE_FIELDS = (545, 546, 549, 605, 606, 607, 610, 611, 612, 613, 627, 628, 630, 631)
TITLE_KEYS = ["select", None, "select", None, None, "select", None, "select", None, None, "select", None, None,
              "select", None, None, "select", None, None, None]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--probe", required=True, help="trainman_battle_probe")
    parser.add_argument("--output", required=True)
    parser.add_argument("--frames", type=int, default=40)
    args = parser.parse_args()
    oracle, mobile, probe, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.probe, args.output))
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
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index, decl_field_map, to_decomp
    import numpy as np
    from PIL import Image
    output.mkdir(parents=True, exist_ok=True)
    J.BUILD_DIR = output / "jvm-build"
    J.ensure_built()
    index = build_jar_index(mobile / "Decompiled_Java_Classes", jar)

    def F(name):
        c, n, d = index["fields"][name]
        return [c, f"{n}:{d}"]
    fm7, fm17 = decl_field_map(jar, "class_7"), decl_field_map(jar, "class_17")
    jvm = J.MobileJVM(jar=jar)
    timer = threading.Timer(900, jvm.proc.kill)
    timer.start()
    frames, actors, state = [], None, None
    try:
        jvm.boot(sp, seed=1)
        jvm.step(180)
        for k in TITLE_KEYS:
            jvm.step(10, input=[[0, None, [k]]] if k else None)
        dirs = [J.KEY_UP, J.KEY_LEFT, J.KEY_DOWN, J.KEY_RIGHT]
        walked = 0
        while jvm.get(F("class_20.field_897")) != 4:
            jvm.step(1, input=[[0, 1 << dirs[(walked // 24) % 4], None]])
            walked += 1
            if walked > 5000:
                raise SystemExit("no battle started")
        jvm.rng(seed=SEED, log=True, reset_count=True)
        dump = {"seed": SEED, "walked": walked,
                "members": [to_decomp(m, fm7) for m in jvm.get(F("class_20.field_993"), depth=3)],
                "j": {k: jvm.get(F(f"class_20.field_{k}"), depth=3) for k in (975, 976, 997, 998, 984, 985)},
                "c": {k: jvm.get(F(f"class_16.field_{k}"), depth=3) for k in (600, 601, 602, 603, 604, 607)}}
        phase2 = None
        for f in range(args.frames):
            jvm.glog(on=True)
            jvm.step(1)
            frames.append(jvm.glog(on=False))
            jvm.screenshot(output / f"jar_{f:02d}.png")
            if f == 0:
                actors = [to_decomp(a, fm17) for a in jvm.get(F("class_16.field_540"), depth=2)]
                state = {k: jvm.get(F(f"class_16.field_{k}")) for k in STATE_FIELDS}
                draws = jvm.rng()["draws"]
            if phase2 is None and jvm.get(F("class_16.field_549")) == 2:
                phase2 = f
    finally:
        timer.cancel()
        if jvm.proc.poll() is None:
            jvm.proc.kill()
        jvm.close()
    (output / "inject.json").write_text(json.dumps(dump, ensure_ascii=False), encoding="utf-8")
    lines = [f"seed {SEED}", f"speed {dump['j'][975]} {dump['j'][976]}", f"side {dump['j'][997]}",
             f"caps {dump['j'][984]} {dump['j'][985]}"]
    for s, row in enumerate(dump["j"][998]):
        lines.append(f"slots {s} " + " ".join(map(str, row)))
    for i, m in enumerate(dump["members"]):
        for key, v in m.items():
            n = int(key.split("_")[1])
            if n == 171:
                lines.append(f"name {i} {v.encode('utf-8').hex()}")
            elif isinstance(v, list):
                lines.append(f"mf {i} {n} " + " ".join(str(int(x)) for x in v))
            elif isinstance(v, (bool, int)):
                lines.append(f"mf {i} {n} {int(v)}")
    c = dump["c"]
    lines.append(f"start {c[600]} {c[601]} {c[602]} {c[603]} {c[604]} {c[607]}")
    (output / "state.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    subprocess.run([str(probe), str(sp), str(output / "state.txt"), str(args.frames), str(output / "native"), str(jar)],
                   check=True, timeout=300)

    native = {}
    for line in (output / "native_actors.txt").read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if parts[0] == "c":
            native["c"] = {kv.split("=")[0]: int(kv.split("=")[1]) for kv in parts[1:]}
        else:
            native[int(parts[0])] = {int(kv.split("=")[0]): int(kv.split("=")[1]) for kv in parts[1:]}
    fields = mismatches = 0
    examples = []
    for k, a in enumerate(actors):
        present = bool(a.get("field_683"))
        if present != (k in native):
            mismatches += 1
            examples.append(f"actor {k} presence")
            continue
        if not present:
            continue
        for n in ACTOR_FIELDS:
            fields += 1
            jar_value = a.get(f"field_{n}")
            jar_value = int(jar_value) if isinstance(jar_value, (bool, int)) else jar_value
            if native[k].get(n) != jar_value:
                mismatches += 1
                if len(examples) < 10:
                    examples.append(f"actor {k} field_{n}")
    state_mismatch = [k for k in STATE_FIELDS if native["c"].get(str(k)) != state[k]]
    rng_ok = native["c"].get("rng") == draws

    boxes = []
    for call in frames[0] + frames[1]:
        if call[1] == "drawString":
            text, x, y = call[2], call[3], call[4]
            boxes.append((x - 2, y - 13, x + 12 * len(text) + 4, y + 4))
    area_bad = hud_bad = 0
    hud_frames = 0
    for f in range(1, args.frames):
        a = np.asarray(Image.open(output / f"native_{f:02d}.ppm").convert("RGB")).astype(int)
        b = np.asarray(Image.open(output / f"jar_{f:02d}.png").convert("RGB")).astype(int)
        d = np.abs(a - b).sum(2) > 0
        area_bad += int(d[:184].sum())
        if phase2 is None or f < phase2:
            hud_frames += 1
            for x0, y0, x1, y1 in boxes:
                d[max(y0, 0):y1, max(x0, 0):x1] = False
            hud_bad += int(d[184:].sum())
    report = {"contract": "trainman/mobile-battle-layer1-v1", "oracle_revision": PIN, "inputs": before,
              "native_probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(),
              "battle": {"formation": c[600], "background": c[601], "palette": c[602], "bgm": c[603],
                         "world_map_frames_walked": walked, "seed": SEED},
              "setup": {"actor_fields": fields, "mismatches": mismatches, "examples": examples,
                        "state_fields": len(STATE_FIELDS), "state_mismatches": state_mismatch,
                        "rng_draws_jar": draws, "rng_draws_native": native["c"].get("rng"), "rng_agrees": rng_ok},
              "frames": {"compared": args.frames - 1, "battle_area_pixels_differing": area_bad,
                         "jar_phase2_from_frame": phase2, "hud_frames_compared": hud_frames,
                         "hud_pixels_differing_outside_text": hud_bad},
              "inputs_unchanged": before == hashes(),
              "harness": ("FFOracle JVM oracle: desktop JVM with stub DoJa graphics (integer alpha blending), "
                          "virtual clock, seeded instrumented java.util.Random reseeded at the battle frame; the "
                          "battle is a random world-map battle of the dump's own save, not battle 150.")}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "inputs"}, indent=2))
    if mismatches or state_mismatch or not rng_ok or area_bad or hud_bad or not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
