#!/usr/bin/env python3
"""Differential check of foundation/src/story.cpp against FFOracle's JVM-verified data layer.

FFOracle (ffd/mobile/field_vm.py run_op) executes the data/flow opcodes (0x03 0x04 0x3d 0x3f
0x6b) on its MField; this script supplies only the dispatcher around it (event lookup, call
stack, MapChange, appear conditions, region triggers) and records the executed (event, pc, op)
trace and the final variable banks. The native probe's TRAINMAN_STORY_TRACE trace and final
state must match exactly. Reference target 17 (map-flag queries) is not modelled by FFOracle
and is supplied here from class_10.method_402 (flag bit 2048 / 256 of the map record).
Evidence: M-ASSET, data + control flow only; timing, fades, text boxes are not compared.
Run: python3 -B verify_story.py --oracle PATH --mobile PATH --probe BUILD/foundation/trainman_story_probe
"""
import argparse
from pathlib import Path
import subprocess
import sys
import os
import json

from mobile_oracle_smoke import PIN


def s16(b, p): return int.from_bytes(b[p:p + 2], "big", signed=True)
def s32(b, p): return int.from_bytes(b[p:p + 4], "big", signed=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--oracle", required=True)
    ap.add_argument("--mobile", required=True)
    ap.add_argument("--probe", required=True)
    ap.add_argument("--chapters", nargs="*", default=["Chapter1"])
    ap.add_argument("--map", type=int, default=0)
    ap.add_argument("--allow-unpinned", action="store_true")
    args = ap.parse_args()
    oracle = Path(args.oracle).resolve()
    rev = subprocess.run(["git", "-C", str(oracle), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    if not args.allow_unpinned and rev != PIN:
        raise SystemExit(f"FFOracle is at {rev}, expected {PIN}")
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    from ffd.mobile import maps, field_vm as FV
    from ffd.mobile.tables import section

    failures = 0
    for chapter in args.chapters:
        sp_path = Path(args.mobile) / "Scratchpads" / f"{chapter}.sp"
        sp = parse_sp(sp_path)
        boot = sp["boot_data.dat"]
        common_id = int.from_bytes(section(boot, 18)[140:142], "big", signed=True)

        def load(mid):
            return maps.parse_map(maps.map_bytes(sp, mid))
        game = load(args.map)
        flags = game["flags"]
        events = {}
        for source in (game, load(common_id)):
            for n in source["npcs"]:
                events.setdefault(int.from_bytes(n["record"][:2], "big", signed=True), n)

        f = FV.MField()
        orig = FV.get_reference

        def ref(field, target, p2, k, i):
            if target == 17:
                if (k, i) == (1, 0): return int(bool(flags & 2048))
                if (k, i) == (1, 1): return int(bool(flags & 256))
                raise NotImplementedError("target 17")
            return orig(field, target, p2, k, i)
        FV.get_reference = ref

        def appears(rec):
            sizes = (4, 4, 8, 2, 2, 5)
            p = 9
            for g in range(6):
                on = rec[p]; p += 1
                if on:
                    if g in (0, 1):
                        if bool(f.flag(rec[p], s16(rec, p + 1))) != bool(rec[p + 3]):
                            return False
                    elif g == 2:
                        if not FV.check(f.get_var(rec[p], s16(rec, p + 1)), rec[p + 7], s32(rec, p + 3)):
                            return False
                    else:
                        raise NotImplementedError("appear group")
                p += sizes[g]
            return True

        trace, transition = [], None
        started = set()
        px, py, layer = game["entry"][1], game["entry"][2], game["entry"][0]
        stack = []
        for _ in range(100000):
            if not stack:
                nxt = None
                for n in game["npcs"]:
                    r = n["record"]; eid = int.from_bytes(r[:2], "big", signed=True)
                    if eid in started: continue
                    kind = r[8]
                    go = False
                    if kind in (4, 5): go = appears(r)
                    elif kind == 7:
                        go = (r[46] == layer and r[2] <= px < r[2] + r[4] and r[3] <= py < r[3] + r[5] and appears(r))
                    if go:
                        started.add(eid); nxt = (eid, 1 if kind == 5 else 0); break
                if nxt is None: break
                stack.append(list(nxt))
            ev, pc = stack[-1]
            cmds = events[ev]["commands"]
            if pc >= len(cmds):
                stack.pop(); continue
            stack[-1][1] += 1
            c = bytes(cmds[pc]); code = c[0]
            trace.append(f"{ev}:{pc}:{code:02x}")
            if code in (0x03, 0x04, 0x3d, 0x3f, 0x6b):
                frame = [-1] * 17                     # sentinel: run_op writes frame[4:7] only on a jump
                FV.run_op(f, c, frame)
                if code == 0x3d and frame[6] != -1:
                    stack[-1][1] = frame[6]
                elif code == 0x3f:
                    stack[-1][1] = frame[5]
            elif code == 0x57:
                stack.pop()
            elif code == 0x66:
                mask = c[2]
                eid = s16(c, 3); entry = s16(c, 5)
                if mask & 1: eid = f.get_var(2, eid)
                if mask & 2: entry = f.get_var(2, entry)
                stack.append([eid, entry])
            elif code == 0x41:
                m = c[1]; v = [s16(c, 2 + 2 * j) for j in range(5)]
                v = [f.get_var(2, x) if m >> j & 1 else x for j, x in enumerate(v)]
                transition = v; break
        FV.get_reference = orig

        env = dict(os.environ, TRAINMAN_STORY_TRACE="1")
        out = subprocess.run([args.probe, str(sp_path), str(args.map), "4000", "7"], capture_output=True, text=True, env=env)
        native = [ln.strip() for ln in out.stderr.splitlines() if ln.startswith("ev")]
        native = [f"{a[2:]}:{b[2:]}:{o[2:]}" for a, b, o, _ in (ln.split() for ln in native)]
        summary = json.loads(out.stdout.strip().splitlines()[-1])
        ok = {
            "trace": native == trace,
            "transition": summary.get("transition") == transition,
            "vars2": summary.get("vars2") == [f.get_var(2, i) for i in range(9)],
            "vars0": summary.get("vars0") == [f.get_var(0, i) for i in range(20, 25)],
        }
        status = "agree" if all(ok.values()) else "DISAGREE " + str({k: v for k, v in ok.items() if not v})
        print(f"{chapter} map {args.map}: {len(trace)} commands, transition {transition}: {status}")
        if not all(ok.values()):
            failures += 1
            for i, (a, b) in enumerate(zip(native, trace)):
                if a != b: print("  first divergence", i, a, b); break
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
