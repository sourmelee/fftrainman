#!/usr/bin/env python3
"""Compares the original save slots and the chapter carry-over with the original Mobile jar.

For each chapter the jar boots in FFOracle's JVM oracle and its own routines run:
  load      class_20.method_862 (New Game), then method_1091 on a slot image
  inherit   method_1099 with the image as the first chapter's save (field_968 = 1, field_971[0])
  raise     state 122 of the load screen (the recommended level), after inherit
  write     method_1090 on the state each of them leaves
Images: the save slots of the supplied dumps, and --fuzz N random ones per chapter made from
them with FFOracle's encoder. Compared with trainman_party_probe: every field of the 20
MEMBER_STATUS objects, the party statics, bags and their order, event banks, position, timer
and the written image byte for byte. Needs local game files; the outputs hold game text and
stay in --out. Usage:
  verify_saves.py --oracle FFO --game MOBILE_DIR --native trainman_party_probe --out DIR [--fuzz N]
"""
import argparse, json, random, subprocess, sys, threading
from pathlib import Path

sys.dont_write_bytecode = True
WRITE = ("j", "a", "([BZ)V")                  # class_20.method_1090; the jar build has one more argument (False: marker 13)
CHAPTERS = ["Chapter1", "Chapter3", "Chapter4", "Chapter5", "ChapterGladiatorHall"]


def random_slot(S, g, base, jobs, abilities, items):
    s = json.loads(json.dumps(base))
    s["event_flags"] = {int(k): v for k, v in s["event_flags"].items()}
    s["event_vars"] = {int(k): v for k, v in s["event_vars"].items()}
    w = lambda: g.randrange(-1 << 31, 1 << 31)
    s["chapter"] = g.randrange(15); s["chapter2"] = g.randrange(15)
    s["gil"] = [g.randrange(0, 1 << 24), g.randrange(0, 1 << 24)]
    s["play_time_s"] = g.randrange(0, 3599940)
    s["chapters_played"] = g.randrange(1 << 15); s["chapters_cleared"] = g.randrange(1 << 15)
    s["flags"] = g.randrange(1 << 15); s["map_id"] = g.randrange(1 << 12)
    s["f974_978"] = [g.randrange(4) for _ in range(5)]
    s["side"] = g.randrange(2); s["f997"] = g.randrange(2)
    s["f1049"] = [g.randrange(1, 100) for _ in range(5)]; s["f1005"] = [g.randrange(-128, 128) for _ in range(3)]
    s["jobs_unlocked"] = g.randrange(1 << 20)
    s["bits256"] = [bytes(g.randrange(256) for _ in range(32)).hex() for _ in range(2)]
    s["bits128"] = [bytes(g.randrange(256) for _ in range(16)).hex() for _ in range(2)]
    for b, n in S.FLAG_BANKS: s["event_flags"][b] = [w() for _ in range(n)]
    for b, n in S.VAR_BANKS: s["event_vars"][b] = [w() for _ in range(n)]
    s["bag"] = [[g.choice([0, 0, 0, 1, 5, 99]) for _ in range(640)] for _ in range(2)]
    s["party"] = [g.sample(range(-1, 9), 5) for _ in range(2)]
    s["field_277"] = g.choice([0, 1, 5]); s["field_278"] = g.randrange(1 << 20)
    s["f1011"] = [g.randrange(-1, 3000), g.randrange(256), g.randrange(256), g.randrange(2)]
    for i, m in enumerate(s["members"]):
        m["exp"] = g.choice([0, g.randrange(1 << 12), g.randrange(1 << 18), g.randrange(1 << 23)])
        if i < 8: m["job"] = g.choice(jobs)
        m["back_row"] = g.randrange(2)
        m["hp"] = g.randrange(1, 9999); m["mp"] = g.randrange(999)
        m["f178"] = g.choice([0, 0, g.randrange(500)]); m["f179"] = g.choice([0, 0, g.randrange(200)])
        m["status"] = g.choice([0, 0, 2, 4, 128, 6])
        m["ability_slots"] = [g.choice([0, g.choice(abilities)]) for _ in range(6)]
        m["f183"] = bytes(g.randrange(256) for _ in range(32)).hex(); m["f184"] = bytes(g.randrange(256) for _ in range(16)).hex()
        eq = [g.choice([0, g.choice(items)]) for _ in range(5)] if i < 8 and g.random() < .5 else m["equip"]
        m["equip"] = eq; m["equip_hi_raw"] = sum((e >> 8 & 3) << 2 * k for k, e in enumerate(eq))
        if "job_levels" in m:
            m["job_levels"] = [g.randrange(21) for _ in range(18)]; m["f198"] = [g.randrange(18) for _ in range(18)]
            m["job_points"] = [g.randrange(1 << 14) for _ in range(20)]; m["f196"] = g.randrange(256)
    return S.encode_slot(s)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for n in ("--oracle", "--game", "--native", "--out"): ap.add_argument(n, required=True)
    ap.add_argument("--fuzz", type=int, default=0); ap.add_argument("--seed", type=int, default=20261224)
    ap.add_argument("--chapters", nargs="*", default=CHAPTERS)
    a = ap.parse_args()
    sys.path.insert(0, a.oracle)
    from ffd.mobile import jvm as J, saves as S
    from ffd.mobile.symbols import build_jar_index, decl_field_map, to_decomp
    game, out = Path(a.game), Path(a.out); out.mkdir(parents=True, exist_ok=True)
    jar = game / "Final_Fantasy_Legends.jar"
    J.BUILD_DIR = out.parent / "jvm-build"; J.ensure_built()
    index = build_jar_index(game / "Decompiled_Java_Classes", jar)
    F = lambda n: [index["fields"][n][0], "%s:%s" % tuple(index["fields"][n][1:])]
    M = lambda n: index["methods"][n]
    fmap = decl_field_map(jar, "class_7")
    f218 = "%s:%s" % tuple(index["fields"]["class_7.field_218"][1:])
    g = random.Random(a.seed)
    images = {}
    for c in CHAPTERS:
        body = (game / "Scratchpads" / f"{c}.sp").read_bytes()[64:]
        for i, o in enumerate(S.SLOT_OFFSETS):
            if S.decode_slot(body[o:o + S.SLOT_SIZE]): images[f"{c}:{i}"] = body[o:o + S.SLOT_SIZE]
    report = {"contract": "trainman/mobile-saves-v1", "seed": a.seed, "chapters": {}}
    total = bad = 0
    for c in a.chapters:
        jvm = J.MobileJVM(jar=jar)
        t = threading.Timer(3000, jvm.proc.kill); t.daemon = True; t.start()
        jvm.boot(game / "Scratchpads" / f"{c}.sp", seed=1); jvm.step(40)
        get = lambda n, d=4: jvm.get(F(n), depth=d)
        types = [(x or {}).get("%s:%s" % tuple(index["fields"]["class_9.field_258"][1:]), 25) for x in jvm.get(F("class_20.field_1012"), depth=2)]
        items = [i for i, v in enumerate(types) if 0 < v < 25]
        chapter = get("class_20.field_931")
        abilities = [i for i in range(1, 256) if jvm.call(*M("class_20.method_946"), i, depth=1).get("ret")]
        jobs = [i for i in range(1, 19)]
        cases = dict(images)
        bases = [S.decode_slot(b) for b in images.values()]
        for k in range(a.fuzz):
            cases[f"fuzz:{k}"] = random_slot(S, g, g.choice(bases), jobs, abilities, items)

        def state(load):
            members = [to_decomp(m, fmap) for m in jvm.get(F("class_20.field_993"), depth=3)]
            q = lambda n: get("class_20.field_" + n); f = lambda n: get("class_10.field_" + n)
            s = {"slots": q("998"), "side": q("997"), "item_side": q("1006"), "count": q("992"), "unlocked": q("1002"), "memory": q("1049"),
                 "gil": q("999"), "f984": q("984"), "f985": q("985"), "f986": q("986"), "items": q("1007"), "order": q("1008"), "magic": q("1000"),
                 "abilities": q("1001"), "f1005": q("1005"), "options": [q(n) for n in ("974", "975", "976", "977", "978")],
                 "chapters": [q(n) for n in ("987", "988", "989", "990", "991")], "flags": [f(n) for n in ("363", "362", "364", "365")],
                 "variables": [f(n) for n in ("368", "369", "370")], "timer": [f("277"), f("278")], "dungeon": q("1011")}
            if load:
                p = f("327")[0]
                s.update(map=[f("350"), p[2], p[3], p[4], p[6]], map_name=f("292"), seconds=q("973") // 1000, sound=[f("357"), f("301"), f("298")])
            return members, s

        def written():
            jvm.set(F("class_20.field_989"), get("class_20.field_989") & -2)
            jvm.set(F("class_20.field_991"), get("class_20.field_991") | 1 << chapter)
            return bytes(v & 255 for v in jvm.call(*WRITE, [0] * S.SLOT_SIZE, False, args_out=True)["args"][0]).hex()

        rows = {}
        for name, image in cases.items():
            path = out / (name.replace(":", "_") + ".slot"); path.write_bytes(image)
            for what in ("load", "inherit", "raise"):
                if what != "load" and (image[15] >= get("class_20.field_930") or not get("class_20.field_942")[0]):
                    continue                                              # a chapter this one's table lacks (the jar stops), or a chapter that asks for no save
                if what != "raise":                                       # what New Game leaves standing from the case before
                    jvm.set(F("class_10.field_278"), 0)
                    for m in range(20): jvm.set(F("class_20.field_993") + [m, f218], [0, 0])
                if what == "load":
                    jvm.call(*M("class_20.method_862"))
                    ret = jvm.call(*M("class_20.method_1091"), list(image))["ret"]
                elif what == "inherit":
                    for k in range(3): jvm.set(F("class_20.field_971") + [k], None)
                    jvm.set(F("class_20.field_971") + [0], list(image)); jvm.set(F("class_20.field_968"), 1)
                    ret = jvm.call(*M("class_20.method_1099"))["ret"]
                else:
                    jvm.set(F("class_20.field_1085"), 122); jvm.set(F("class_20.field_1058"), 100)
                    jvm.call(*M("class_20.method_1082")); ret = True
                members, s = state(what == "load")
                args = [a.native, str(game / "Scratchpads" / f"{c}.sp"), "--load" if what == "load" else "--inherit", str(path)] + (["--raise"] if what == "raise" else [])
                n = json.loads(subprocess.run(args, capture_output=True, text=True, check=True).stdout)
                diffs = []
                if bool(ret) != (n.get("ret", True) is not False): diffs.append("accepted")
                elif ret:
                    for i, (x, y) in enumerate(zip(members, n["members"])):
                        for key, v in x.items():
                            if y.get(key) != v: diffs.append(f"member {i} {key}: jar {str(v)[:60]} native {str(y.get(key))[:60]}")
                    for key, v in s.items():
                        if n["state"].get(key) != v: diffs.append(f"state {key}: jar {str(v)[:90]} native {str(n['state'].get(key))[:90]}")
                    if what == "load":
                        w = written()
                        if w != n["image"]: diffs.append("image bytes " + str([k for k in range(S.SLOT_SIZE) if w[2 * k:2 * k + 2] != n["image"][2 * k:2 * k + 2]][:12]))
                rows[f"{what} {name}"] = diffs; total += 1; bad += bool(diffs)
        jvm.close()
        failing = {k: v for k, v in rows.items() if v}
        report["chapters"][c] = {"cases": len(rows), "differing": len(failing)}
        (out / f"{c}.json").write_text(json.dumps(failing, indent=1, ensure_ascii=False))
        print(c, "cases", len(rows), "differing", len(failing), flush=True)
        for k, v in list(failing.items())[:4]: print("  ", k, len(v), v[:4])
    report.update(cases=total, differing=bad)
    (out / "report.json").write_text(json.dumps(report, indent=1))
    print("cases", total, "differing", bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
