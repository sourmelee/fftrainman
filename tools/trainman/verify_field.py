#!/usr/bin/env python3
"""Plays the original jar's field in the JVM oracle and FFTrainman's native field side by side.

New Game runs in the jar with a key script; every frame its field ran (class_10.field_318
moved), the pressed keys and the field's state are recorded. The native probe then runs the
same updates with the same keys and java.util.Random seed, and the states are compared.
Battles are ended as won on both sides. Needs local game files; nothing here is committed
output. Usage:
  verify_field.py --oracle FFO --game MOBILE_DIR --native PROBE --font TTF --out DIR
                  [--frames N] [--keys PATTERN] [--goto FRAME:MAP,LAYER,X,Y,DIR] [--shots N]
"""
import argparse, json, os, subprocess, sys, threading
from pathlib import Path

sys.dont_write_bytecode = True
SEED = 20260
ONE = [312, 350, 303, 332, 280, 283, 335, 345, 421, 422, 387, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--oracle", required=True); ap.add_argument("--game", required=True)
    ap.add_argument("--native", required=True); ap.add_argument("--font", required=True)
    ap.add_argument("--chapter", default="Chapter1"); ap.add_argument("--out", required=True)
    ap.add_argument("--frames", type=int, default=1200); ap.add_argument("--shots", type=int, default=0)
    ap.add_argument("--keys", default="hold", help="'hold' = select held and released; 'walk' = wander and talk; or FRAME-FRAME:key,... (a schedule)")
    ap.add_argument("--tour", help="FIRST:EVERY:MAP,MAP,... = enter the next map every EVERY frames (default entry)")
    ap.add_argument("--goto", action="append", default=[]); ap.add_argument("--set", action="append", default=[], help="FRAME:flag|var:bank:index:value")
    ap.add_argument("--menus", action="store_true", help="leave menus and save screens to the key script")
    ap.add_argument("--slot", type=int, help="continue from this save slot of the chapter's dump instead of New Game (class_20.method_1094, class_10.method_177)")
    ap.add_argument("--inherit", help="CHAPTER:SLOT = start the chapter from another dump's save (class_20.method_1099, class_10.method_176)")
    ap.add_argument("--raise", dest="level", action="store_true", help="with --inherit: take the recommended level (load screen state 122)")
    ap.add_argument("--stalls", action="store_true", help="say in which frames the original's field stood still")
    ap.add_argument("--reuse", action="store_true", help="compare again with the recorded run")
    a = ap.parse_args()
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    rec = out / "jar.jsonl"
    if not a.reuse:
        record(a, rec, out)
    sys.exit(compare(a, rec, out))


KEYBITS = {"up": 17, "down": 19, "left": 16, "right": 18, "select": 20, "soft1": 21, "soft2": 22}


def schedule(spec, k):
    """(held mask, [new keys]) for frame k."""
    if spec == "hold":
        return (1 << 20 if k % 8 < 3 else 0), (["select"] if k % 8 == 0 else None)
    if spec == "walk":                                   # wander and talk: 20 frames of a direction, then select
        d = ("up", "left", "down", "right", "left", "up", "right", "down")[k // 40 % 8]
        if k % 40 < 22:
            return 1 << KEYBITS[d], ([d] if k % 40 == 0 else None)
        q = k % 40 - 22
        return (1 << 20 if q % 6 < 3 else 0), (["select"] if q % 6 == 0 else None)
    held, new = 0, []
    for part in spec.split(","):
        span, key = part.split(":")
        lo, _, hi = span.partition("-")
        lo, hi = int(lo), int(hi or lo)
        if key.startswith("tap"):                       # LO-HI:tapselect = the hold pattern inside a span
            key = key[3:]
            if lo <= k <= hi and (k - lo) % 8 < 3:
                held |= 1 << KEYBITS[key]
                if (k - lo) % 8 == 0: new.append(key)
        elif lo <= k <= hi:
            held |= 1 << KEYBITS[key]
            if k == lo: new.append(key)
    return held, new or None


def slot_image(a, chapter, slot):
    body = (Path(a.game) / "Scratchpads" / (chapter + ".sp")).read_bytes()[64:]
    return body[128 + slot * 4450:128 + (slot + 1) * 4450]


def record(a, rec, out):
    sys.path.insert(0, a.oracle)
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index
    game = Path(a.game)
    index = build_jar_index(game / "Decompiled_Java_Classes", game / "Final_Fantasy_Legends.jar")
    J.BUILD_DIR = out.parent / "jvm-build"; J.ensure_built()

    def F(n):
        c, nm, d = index["fields"][n]
        return [c, f"{nm}:{d}"]
    member = {n: "%s:%s" % tuple(index["fields"][f"class_7.field_{n}"][1:]) for n in (171, 176, 177, 200, 201, 202, 203, 208, 212)}
    jvm = J.MobileJVM(jar=game / "Final_Fantasy_Legends.jar")
    t = threading.Timer(3000, jvm.proc.kill); t.daemon = True; t.start()
    jvm.boot(game / "Scratchpads" / (a.chapter + ".sp"), seed=1)
    g = lambda n, d=3: jvm.get(F(n), depth=d)
    M = lambda n: index["methods"][n]
    if a.slot is not None or a.inherit:                                        # past the title's menus, as they leave the state
        jvm.step(180); jvm.press("select", 10)
        jvm.call(*M("class_20.method_862"))
        if a.slot is not None:
            if not jvm.call(*M("class_20.method_1094"), a.slot)["ret"]: raise SystemExit("the jar refused the slot")
            jvm.call(*M("class_10.method_177")); jvm.call(*M("class_20.method_1013"), 3, 0, 3)
        else:
            chapter, slot = a.inherit.split(":")
            jvm.set(F("class_20.field_971") + [0], list(slot_image(a, chapter, int(slot)))); jvm.set(F("class_20.field_968"), 1)
            if not jvm.call(*M("class_20.method_1099"))["ret"]: raise SystemExit("the jar refused the save")
            if a.level:
                jvm.set(F("class_20.field_1085"), 122); jvm.set(F("class_20.field_1058"), 100); jvm.call(*M("class_20.method_1082"))
            jvm.call(*M("class_10.method_176"), g("class_20.field_943"))
    else:
        jvm.step(180); jvm.press("select", 10); jvm.press("up", 10); jvm.press("select", 1)
    while g("class_20.field_897") != 3 or g("class_10.field_314") & ~0xFFFF != 65536:
        jvm.step(1)
    jvm.rng(seed=SEED, reset_count=True)
    gotos = {int(s.split(":")[0]): [int(v) for v in s.split(":")[1].split(",")] for s in a.goto}
    if a.tour:
        first, every, maps = a.tour.split(":")
        for i, m in enumerate(maps.split(",")): gotos[int(first) + i * int(every)] = [int(m), -1, 0, 0, 0]
    pokes = {}
    for s in a.set:
        f, what, b, i, v = s.split(":")
        pokes.setdefault(int(f), []).append((what, int(b), int(i), int(v)))
    m857 = index["methods"]["class_20.method_857"]; m189 = index["methods"]["class_10.method_189"]
    m393 = index["methods"]["class_10.method_393"]; m395 = index["methods"]["class_10.method_395"]
    m44 = index["methods"]["class_1.method_44"]
    names = [f"class_10.field_{n}" for n in ONE] + ["class_10.field_318", "class_20.field_897", "class_5.field_91",
             "class_20.field_885", "class_20.field_886", "class_20.field_888", "class_10.field_327", "class_10.field_331", "class_10.field_288",
             "class_10.field_294", "class_10.field_386", "class_10.field_281", "class_10.field_290", "class_10.field_291", "class_10.field_277",
             "class_10.field_278", "class_10.field_279", "class_20.field_998", "class_20.field_997", "class_20.field_999", "class_20.field_1006",
             "class_20.field_1007", "class_20.field_1008", "class_20.field_1080", "class_10.field_328", "class_20.field_891", "class_20.field_903"]
    clock = ["%s:%s" % tuple(index["fields"][f"class_18.field_{n}"][1:]) for n in (856, 857, 859, 861)]
    ops = [{"op": "get", "path": F(n), "depth": 4} for n in names]
    last318 = g("class_10.field_318")
    n = 0
    pending = reseed = ""; fought = False
    m1069 = index["methods"]["class_20.method_1069"]
    with open(rec, "w") as fh:
        for k in range(a.frames):
            extra = pending; pending = ""
            if k in gotos:
                v = gotos[k]
                jvm.call(m189[0], m189[1], m189[2], 0, *v, False, False)
                extra += " goto " + " ".join(map(str, v))
            for what, b, i, v in pokes.get(k, []):
                if what == "flag": jvm.call(m393[0], m393[1], m393[2], b, i, bool(v))
                else: jvm.call(m395[0], m395[1], m395[2], b, i, v)
                extra += f" {what} {b} {i} {v}"
            bgm = jvm.call(m44[0], m44[1], m44[2]).get("ret")
            held, new = schedule(a.keys, k)
            jvm.step(1, input=[[0, held, new]])
            if bgm and not jvm.call(m44[0], m44[1], m44[2]).get("ret"): bgm = False    # the end of a track is reported at the start of the frame
            r = dict(zip(names, jvm.batch(ops)))
            r = {q: (v.get("ret", v.get("value", v)) if isinstance(v, dict) and ("ret" in v or "value" in v) else v) for q, v in r.items()}
            if r["class_20.field_897"] == 4:                                   # a battle: ended as won
                jvm.set(F("class_16.field_608"), 0)
                jvm.call(m857[0], m857[1], m857[2], 3)
                fought = True
            if not a.menus:                                                    # menus and save screens: closed at once
                if r["class_5.field_91"]: jvm.set(F("class_5.field_92"), True)
                if r["class_20.field_1080"]: jvm.call(m1069[0], m1069[1], m1069[2])
            now = r["class_10.field_318"]
            if now == last318:
                if a.stalls: print("no field frame", k, {n: r.get(n) for n in ("class_20.field_897", "class_5.field_91", "class_20.field_1080", "class_10.field_312")}, jvm.state().get("errors"))
                pending = extra
                continue
            last318 = now
            extra += reseed; reseed = ""
            r["class_10.field_328"] = [[(q or {}).get("fields", q or {}).get(x, (q or {}).get("fields", q or {}).get(x.split(":")[0])) for x in clock]
                                       for q in r["class_10.field_328"] or []]
            r["k"] = k; r["extra"] = extra + f" bgm {int(bool(bgm))}"
            side = r["class_20.field_998"][r["class_20.field_997"]]
            mem = []
            for s in side:
                if s < 0: mem.append(None); continue
                q = jvm.get(F("class_20.field_993") + [s], depth=3)
                q = q.get("fields", q) if isinstance(q, dict) else q
                val = lambda x: q.get(member[x], q.get(member[x].split(":")[0]))
                mem.append([val(201), val(202), val(203), val(200), val(177), val(176), val(208), val(212)[0], val(212)[1]])
                r["extra"] += f" name {s} {val(171)}" if val(171) else ""
            r["members"] = mem; r["draws"] = jvm.rng()["draws"]
            if fought:                                                         # a battle's own draws are not replayed
                r["draws"] = None
                if r["class_20.field_897"] == 3:
                    jvm.rng(seed=SEED + k, reset_count=True); reseed = f" seed {SEED + k}"; fought = False
            if a.shots and n % a.shots == 0:
                jvm.screenshot(str(out / f"j{k:05d}.png")); r["shot"] = 1
            n += 1
            fh.write(json.dumps(r) + "\n")
    jvm.close()


def jar_state(r):
    c = lambda n: r[f"class_10.field_{n}"]
    s = {str(n): (c(n) if isinstance(c(n), list) else [c(n)]) for n in ONE}
    s["345"] = [c(345)[i] for i in (0, 1, 2, 3, 20, 21, 22, 23)]
    s["288"] = c(288)[:4]
    for k, w in enumerate(c(327)):
        if w[18] & 2048:
            if c(328)[k][0] is not None: s[f"328.{k}"] = c(328)[k]
            s[f"327.{k}"] = w; s[f"331.{k}"] = c(331)[max(w[1], 0)][:2] if w[1] != -1 else None
    for k in range(5): s[f"294.{k}"] = c(294)[k]
    pcs = []
    for i, d in enumerate(c(387) or []):
        for j in range(d): pcs += c(386)[i][j][3:7]
    s["386"] = pcs
    for k, w in enumerate(c(281)):
        if w[0]: s[f"281.{k}"] = w
    s["290"] = [int(c(290)), int(c(291)), 0]
    s["277"] = [c(277), c(278), c(279)]
    j = lambda n: r[f"class_20.field_{n}"]
    s["998"] = j(998)[j(997)]; s["999"] = j(999)
    for k, m in enumerate(r["members"]):
        if m: s[f"993.{k}"] = m
    if "class_20.field_891" in r: s["892"] = [j(891)[0], j(891)[1], j(903), r["k"]]    # the soft key labels the phone shows
    side = j(1006); bag = []
    for i in j(1008)[side]:
        if i > 0: bag += [i, j(1007)[side][i]]
    s["1008"] = bag; s["rng"] = [r["draws"]] if r["draws"] is not None else None
    return s


def u32(v): return [x & 0xFFFFFFFF if isinstance(x, int) else int(bool(x)) for x in v]


def soft_keys(s, q, last={}):
    """The labels the phone shows after the frame (field_891): what the frame asked for, a -1 leaving the label of
    the frame before. The volume key's label is the shell's, 5 + the step."""
    if "892" not in s or "892" not in q: s.pop("892", None); return
    left, right, step, k = s["892"]
    before = last["shown"] if last.get("k") == k - 1 else [left, right]
    want = [5 + step if q["892"][2] else q["892"][0], q["892"][1]]
    s["892"] = [left, right]; q["892"] = [b if w == -1 else w for w, b in zip(want, before)]
    last.update(k=k, shown=[left, right])


def compare(a, rec, out):
    rows = [json.loads(l) for l in open(rec)]
    with open(out / "input.txt", "w") as fh:
        for r in rows:
            fh.write(f'{r["k"]} {r["class_20.field_885"] & 0xFFFFFFFF} {r["class_20.field_886"] & 0xFFFFFFFF} {r["class_20.field_888"] & 0xFFFFFFFF} {r.get("shot", 0)}{r["extra"]}\n')
    game = Path(a.game)
    env = dict(os.environ, TRAINMAN_FIELD_INPUT=str(out / "input.txt"), TRAINMAN_FIELD_OBSERVE=str(out / "native.jsonl"), TRAINMAN_FIELD_SEED=str(SEED))
    if any(r.get("shot") for r in rows): env["TRAINMAN_FIELD_DRAW"] = "1"
    if a.slot is not None or a.inherit:
        chapter, slot = (a.chapter, a.slot) if a.slot is not None else a.inherit.split(":")
        (out / "start.slot").write_bytes(slot_image(a, chapter, int(slot)))
        env["TRAINMAN_FIELD_START"] = f'{"slot" if a.slot is not None else "inherit"} {out / "start.slot"}{" raise" if a.level else ""}'
    p = subprocess.run([a.native, str(game / "Scratchpads" / (a.chapter + ".sp")), str(game / "Final_Fantasy_Legends.jar"), a.font, "0", "0", "0", str(out / "native")],
                       env=env, capture_output=True, text=True)
    print(p.stdout.strip(), p.stderr.strip())
    native = [json.loads(l) for l in open(out / "native.jsonl")]
    bad = {}
    maps = []
    for r, q in zip(rows, native):
        if r["class_10.field_387"] is None:                                    # the jar has already freed the map
            continue
        s = jar_state(r)
        if not maps or maps[-1] != s["350"][0]: maps.append(s["350"][0])
        soft_keys(s, q)
        for key in s:
            if s[key] is None: continue
            x, y = u32(s[key]), u32(q.get(key, []))
            if x != y:
                group = bad.setdefault(key.split(".")[0], [])
                group.append(r["k"])
                if r["k"] == group[0]:
                    d = [(i, u, v) for i, (u, v) in enumerate(zip(s[key], q.get(key, []))) if u32([u]) != u32([v])][:8] if len(x) == len(y) else (s[key][:14], q.get(key, [])[:14])
                    print(f'frame {r["k"]} map {s["350"][0]} field {key}: (index, jar, native) {d}')
    print("maps", maps)
    json.dump({"contract": "trainman/mobile-field-runtime-v2", "keys": a.keys, "tour": a.tour, "goto": a.goto, "start": f"slot {a.slot}" if a.slot is not None else f"inherit {a.inherit}{' raise' if a.level else ''}" if a.inherit else "new game", "frames": a.frames, "seed": SEED,
               "updates": len(rows), "compared": min(len(rows), len(native)), "maps": maps, "differing": {k: [len(v), v[0]] for k, v in bad.items()}},
              open(out / "report.json", "w"), indent=1)
    print(f"updates {len(rows)} compared {min(len(rows), len(native))}; differing fields:", {k: (len(v), v[0]) for k, v in bad.items()} or "none")
    return 0 if not bad and len(native) == len(rows) else 1


if __name__ == "__main__":
    main()
