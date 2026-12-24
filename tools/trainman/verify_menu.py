#!/usr/bin/env python3
"""Plays the original jar's menus (class_5) in the JVM oracle and FFTrainman's native menu side by side.

New Game runs in the jar, a quiet map is entered and the party is prepared with the same
operations on both sides (members, items, gil, jobs). A key script then opens the menu and
walks its screens. Every frame the field or the menu ran is recorded with its keys; the native
probe replays them and the menu's registers, lists, dialog, party, bag and gil are compared.
Needs local game files; nothing here is committed output. Usage:
  verify_menu.py --oracle FFO --game MOBILE_DIR --native PROBE --font TTF --out DIR
                 --script "wait*40 soft2 down select ..." [--setup "member 1 1; item 3 5"] [--shots N]
Script tokens: a key (up down left right select soft1 soft2 0..9), key*N (N taps), key~N (held
N frames), wait*N. A tap holds the key for two frames, so it does not repeat.
"""
import argparse, json, os, subprocess, sys, threading
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_field as VF

KEYS = dict(VF.KEYBITS, **{str(i): i for i in range(10)})
C5 = [91, 92, 93, 94, 95, 97, 98, 100, 105, 106, 107, 108, 109, 111, 112, 113, 114, 115, 116, 118, 120, 121, 122, 123, 128, 131, 137, 144, 145, 146, 147]
C20 = [891, 914, 915, 916, 917, 918, 919, 1003, 1004, 1021, 1048, 1052, 1053, 1055, 1058, 1059, 999, 998, 997, 1006, 1007, 1008, 903, 974, 975, 976, 977, 978, 973]
MEMBER = (201, 202, 203, 176, 208, 196, 206, 181, 212, 232)
ASCENT = 10                                                                  # drawString's baseline to the native top row


def frames(script, gap):
    """[(held mask, [new keys])] per frame."""
    out = []
    for tok in script.split():
        if "~" in tok:
            key, n = tok.split("~"); n = int(n)
            out += [(1 << KEYS[key], [key] if i == 0 else None) for i in range(n)] + [(0, None)] * gap
            continue
        key, _, n = tok.partition("*")
        for _ in range(int(n or 1)):
            if key == "wait": out.append((0, None))
            else: out += [(1 << KEYS[key], [key]), (1 << KEYS[key], None)] + [(0, None)] * gap
    return out


class Fuzz:
    """SEED:N -> N weighted random tokens, chosen as the run goes: outside the menu the next
    token is always the reopening key, so the walk stays in the screens."""
    def __init__(self, spec, reopen, gap):
        import random
        seed, n = (int(x) for x in spec.split(":"))
        self.rnd, self.left, self.reopen, self.gap, self.queue, self.tokens, self.poke = random.Random(seed), n, reopen, gap, [], [], None
        self.keys = ["select"] * 30 + ["down"] * 14 + ["up"] * 8 + ["left"] * 7 + ["right"] * 9 + ["soft2"] * 11 + ["soft1"] * 5 + ["1", "3", "7", "9"] * 2 + ["wait*2"] * 6

    def next(self, in_menu):
        if not self.queue:
            if self.left <= 0: return None
            self.left -= 1
            if not in_menu and self.reopen.startswith("@"):                 # an operation (the chooser, the name entry) opens it
                self.poke = self.reopen[1:]; self.queue = [(0, None)] * 4
                return self.queue.pop(0)
            if not in_menu: tok = self.reopen + " wait*3"
            else:
                tok = self.rnd.choice(self.keys)
                if tok in ("down", "up", "left", "right", "3", "9") and self.rnd.random() < 0.12: tok += "~%d" % self.rnd.randint(4, 14)
            self.tokens.append(tok)
            self.queue = frames(tok, self.gap)
        return self.queue.pop(0)


def record(a, rec, out):
    sys.path.insert(0, a.oracle)
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index
    game = Path(a.game)
    index = build_jar_index(game / "Decompiled_Java_Classes", game / "Final_Fantasy_Legends.jar")
    J.BUILD_DIR = out.parent / "jvm-build"; J.ensure_built()
    F = lambda n: [index["fields"][n][0], "%s:%s" % tuple(index["fields"][n][1:])]
    M = lambda n: index["methods"][n]
    mf = {n: "%s:%s" % tuple(index["fields"][f"class_7.field_{n}"][1:]) for n in MEMBER + (171, 196, 177, 197, 200)}
    jvm = J.MobileJVM(jar=game / "Final_Fantasy_Legends.jar")
    t = threading.Timer(3000, jvm.proc.kill); t.daemon = True; t.start()
    jvm.boot(game / "Scratchpads" / (a.chapter + ".sp"), seed=1)
    jvm.step(180); jvm.press("select", 10); jvm.press("up", 10); jvm.press("select", 1)
    g = lambda n, d=3: jvm.get(F(n), depth=d)
    while g("class_20.field_897") != 3 or g("class_10.field_314") != 65536:
        jvm.step(1)
    jvm.rng(seed=VF.SEED, reset_count=True)
    call = lambda n, *args: jvm.call(*M(n), *args)

    def member(i):
        jvm.hold(F("class_20.field_993") + [i], "m")
        return {"h": "m"}

    def poke(words):
        w = words.split(); op, v = w[0], [int(x) if x.lstrip("-").isdigit() else x for x in w[1:]]
        if op == "member": call("class_10.method_286", *v)
        elif op == "item": call("class_20.method_888", *v)
        elif op == "gil": jvm.set(F("class_20.field_999") + [g("class_20.field_1006")], v[0])
        elif op == "unlock": call("class_20.method_994", v[0])
        elif op == "job": call("class_20.method_903", member(v[0]), v[1], True)
        elif op == "joblv": jvm.set(F("class_20.field_993") + [v[0], mf[197], v[1]], v[2])
        elif op == "status": call("class_20.method_907", member(v[0]), False)
        elif op == "set":
            jvm.set(F("class_20.field_993") + [v[0], mf[{"hp": 201, "mp": 202, "cond": 203, "hero": 196, "exp": 177}[v[1]]]], v[2])
        elif op == "waiting": call("class_10.method_284", v[0], bool(v[1]))
        elif op == "naming":
            now = jvm.get(F("class_20.field_993") + [v[0], mf[171]], depth=1)
            call("class_5.method_127", now.get("value", now) if isinstance(now, dict) else now, v[0], v[1]); call("class_10.method_191", 196611)
        elif op == "chooser": call("class_5.method_125", v[0]); call("class_10.method_191", 196609)
        elif op == "return":                                                 # the place Teleport leads to (op 0x5e)
            for i, value in enumerate(v[:4]): jvm.set(F("class_20.field_1011") + [i], value)
        elif op == "shopmagic":
            side = g("class_20.field_1006"); cur = g("class_20.field_1000")[side][v[0] // 8]
            jvm.set(F("class_20.field_1000") + [side, v[0] // 8], ((cur | 1 << v[0] % 8) + 128) % 256 - 128)
        else: raise SystemExit("setup op " + op)
        return " " + words.strip()

    names = [f"class_10.field_{n}" for n in VF.ONE] + ["class_10.field_318", "class_20.field_897", "class_20.field_885", "class_20.field_886",
             "class_20.field_888", "class_10.field_327", "class_10.field_331", "class_10.field_288", "class_10.field_294", "class_10.field_386",
             "class_10.field_281", "class_10.field_290", "class_10.field_291", "class_10.field_277", "class_10.field_278", "class_10.field_279",
             "class_20.field_1080", "class_10.field_328"]
    names += [f"class_5.field_{n}" for n in C5] + [f"class_20.field_{n}" for n in C20] + ["class_1.field_20", "class_1.field_21"]
    names = [n for n in names if n in index["fields"]]
    clock = ["%s:%s" % tuple(index["fields"][f"class_18.field_{n}"][1:]) for n in (856, 857, 859, 861)]
    ops = [{"op": "get", "path": F(n), "depth": 4} for n in names]
    keys = frames(a.script, a.gap)
    fz = Fuzz(a.fuzz, a.reopen, a.gap) if a.fuzz else None
    setup = [s for s in a.setup.split(";") if s.strip()]
    at = {}                                                                  # --at "FRAME:op args; ..." = the same operations later (frames after the settle)
    for s in a.at.split(";"):
        if s.strip(): at.setdefault(int(s.split(":")[0]), []).append(s.split(":", 1)[1])
    m189 = M("class_10.method_189"); m44 = M("class_1.method_44"); m1069 = M("class_20.method_1069")
    last318 = g("class_10.field_318")
    pending = reseed = ""; n = 0; fought = False
    with open(rec, "w") as fh:
        k = -1; tail = 20
        while tail > 0:
            k += 1
            extra = pending; pending = ""
            if k == 0:
                jvm.call(*m189, 0, a.map, -1, 0, 0, 0, False, False)
                extra += f" goto {a.map} -1 0 0 0"
            if k == a.settle - 10:
                for s in setup: extra += poke(s)
            for s in at.get(k - a.settle, []): extra += poke(s)
            bgm = jvm.call(*m44).get("ret")
            menu_before = bool(g("class_5.field_91"))
            extra += f' ms {g("class_20.field_973")}'                          # the paint shows the time the frame began with
            jvm.glog(True)
            held, new = 0, None
            if 0 <= k - a.settle < len(keys): held, new = keys[k - a.settle]
            elif k >= a.settle:
                f = fz.next(menu_before) if fz else None
                if f: held, new = f
                else: tail -= 1
                if fz and fz.poke: extra += poke(fz.poke); fz.poke = None
            jvm.step(1, input=[[0, held, new]])
            shown = jvm.glog(False)
            r = dict(zip(names, jvm.batch(ops)))
            r = {q: (v.get("ret", v.get("value", v)) if isinstance(v, dict) and ("ret" in v or "value" in v) else v) for q, v in r.items()}
            if r["class_20.field_1080"]: jvm.call(*m1069)                      # the save screen: closed at once
            if r["class_20.field_897"] not in (3, 4): break                    # the game was left (a suspend, the title): nothing to compare from here
            if r["class_20.field_897"] == 4:                                   # a battle: ended at once, as verify_field does
                jvm.set(F("class_16.field_608"), 0)
                call("class_20.method_857", 3)
                fought = True
            now = r["class_10.field_318"]
            if now == last318 and not menu_before:
                pending = extra
                continue
            last318 = now
            extra += reseed; reseed = ""
            r["class_10.field_328"] = [[(q or {}).get("fields", q or {}).get(x, (q or {}).get("fields", q or {}).get(x.split(":")[0])) for x in clock]
                                       for q in r["class_10.field_328"] or []]
            r["k"] = k; r["extra"] = extra + f' bgm {int(bool(bgm))} fr {g("class_20.field_883")}'; r["menu"] = menu_before
            colour = {}; texts = []                                           # the frame's strings: [text, left, baseline, colour]
            for e in shown:
                if e[1] == "setColor": colour[e[0]] = e[2]
                elif e[1] in ("drawString", "drawChars") and e[2]: texts.append([e[2], e[3], e[4], colour.get(e[0], 0), int(e[0] != "screen")])
            r["text"] = texts; r["redrawn"] = any(e[0] != "screen" and e[1:] == ["fillRect", 0, 0, 240, 320] for e in shown)   # the still parts were painted again
            side = r["class_20.field_998"][r["class_20.field_997"]]
            mem = []; full = []
            for s in side:
                if s < 0: mem.append(None); full.append(None); continue
                q = jvm.get(F("class_20.field_993") + [s], depth=3)
                q = q.get("fields", q) if isinstance(q, dict) else q
                val = lambda x: q.get(mf[x], q.get(mf[x].split(":")[0]))
                mem.append([val(201), val(202), val(203), val(200), val(177), val(176), val(208), val(212)[0], val(212)[1]])
                full.append([val(201), val(202), val(203), val(176), val(208), val(196), val(206)] + list(val(181)) + list(val(212)) + list(val(232)))
                r["extra"] += f" name {s} {val(171)}" if val(171) else ""
            r["members"] = mem; r["full"] = full; r["draws"] = jvm.rng()["draws"]
            if fought:                                                         # a battle's own draws are not replayed
                r["draws"] = None
                if r["class_20.field_897"] == 3:
                    jvm.rng(seed=VF.SEED + k, reset_count=True); reseed = f" seed {VF.SEED + k}"; fought = False
            if a.shots and n % a.shots == 0 and k >= a.settle:
                jvm.screenshot(str(out / f"j{k:05d}.png")); r["shot"] = 1
            n += 1
            fh.write(json.dumps(r) + "\n")
    jvm.close()


def menu_state(r):
    c = lambda n: r.get(f"class_5.field_{n}"); j = lambda n: r.get(f"class_20.field_{n}")
    one = lambda v: [int(v)] if not isinstance(v, list) else v
    s = {str(n): one(c(n)) for n in C5 if c(n) is not None and n not in (122,)}
    s["122"] = c(122)[:max(0, min(c(123), 20))]
    for n in (914, 915, 916, 917, 918, 1003, 1021, 1048): s[str(n)] = one(j(n))
    s["919"] = j(919)[:max(0, min(j(915), 640))]
    s["1004"] = j(1004)[:max(0, min(j(1003), 128))]
    s["1052"] = [int(j(1052)), int(j(1053)), j(1055), j(1058), j(1059)]
    for k, m in enumerate(r["full"]):
        if m: s[f"m{k}"] = m
    s["999"] = j(999); s["998"] = j(998)[j(997)]
    side = j(1006); bag = []
    for i in j(1008)[side]:
        if i > 0: bag += [i, j(1007)[side][i]]
    s["1008"] = bag
    s["options"] = [j(903), j(974), j(975), j(976), j(977), j(978)]
    return s


def compare(a, rec, out):
    rows = [json.loads(l) for l in open(rec)]
    with open(out / "input.txt", "w") as fh:
        for r in rows:
            fh.write(f'{r["k"]} {r["class_20.field_885"] & 0xFFFFFFFF} {r["class_20.field_886"] & 0xFFFFFFFF} {r["class_20.field_888"] & 0xFFFFFFFF} {r.get("shot", 0)}{r["extra"]}\n')
    game = Path(a.game)
    env = dict(os.environ, TRAINMAN_FIELD_INPUT=str(out / "input.txt"), TRAINMAN_FIELD_OBSERVE=str(out / "native.jsonl"), TRAINMAN_FIELD_SEED=str(VF.SEED),
               TRAINMAN_FIELD_MENUS="1")
    p = subprocess.run([a.native, str(game / "Scratchpads" / (a.chapter + ".sp")), str(game / "Final_Fantasy_Legends.jar"), a.font, "0", "0", "0", str(out / "native")],
                       env=env, capture_output=True, text=True)
    print(p.stdout.strip(), p.stderr.strip()[-2000:])
    native = [json.loads(l) for l in open(out / "native.jsonl")]
    bad = {}; screens = []; menu_frames = 0
    lists = ("914", "915", "916", "917", "918", "919")
    stale = None                                                             # the lists as another screen left them: not class_5's yet
    texts_of = {}; seen_text = set(); still = []
    left = None                                                              # the frame the native menu asked for the title: the game ends there
    for r, q in zip(rows, native):
        if q.get("c5.want") == [3]: left = r["k"]; break
        s = {} if r["class_10.field_387"] is None else VF.jar_state(dict(r, members=r["members"]))
        s.pop("rng", None) if r["menu"] else None
        VF.soft_keys(s, q)
        if r["class_5.field_91"] or r["menu"]:
            menu_frames += 1
            if r["class_5.field_91"]:
                ms = menu_state(r)
                now = [ms[k] for k in lists]
                if stale is None: stale = now
                if stale == now:
                    for k in lists: ms.pop(k)
                else: stale = False
                s.update({"c5." + k: v for k, v in ms.items()})
                if not screens or screens[-1] != r["class_5.field_93"]: screens.append(r["class_5.field_93"])
        if r["menu"] and "class_1.field_20" in r:                               # the sounds: what each channel started this frame
            for ch, kind in ((1, 1), (2, 7)):
                started = r["class_1.field_21"][ch] if r["class_1.field_20"][ch] == 0 else None
                asked = [i for k2, i in q.get("se", []) if k2 == kind]
                if (started is not None and (not asked or asked[-1] != started)) or (started is None and asked and asked[-1] != r["class_1.field_21"][ch]):
                    group = bad.setdefault("sound", []); group.append(r["k"])
                    if len(group) <= 4: print(f'frame {r["k"]} screen {r["class_5.field_93"]}/{r["class_5.field_100"]} sound channel {ch}: jar started {started}, native asked {asked}')
        if r["class_5.field_91"] or r["menu"]:                                  # the strings drawn: same text, place and colour
            want = sorted([t, x, y - ASCENT, c & 0xFFFFFFFF] for t, x, y, c, _ in r.get("text", []))
            got = sorted([t, x, y, c & 0xFFFFFFFF] for t, x, y, c in q.get("text", []))
            if r.get("redrawn"): still = [t for t in r["text"] if t[4]]
            texts_of[r["k"]] = still + r.get("text", []) + [[t, x, y + ASCENT, c, 0] for t, x, y, c in q.get("text", [])]
            if want != got and q.get("text") is not None:
                group = bad.setdefault("text", []); group.append(r["k"])
                if len(group) <= 3 or (r["class_5.field_93"], r["class_5.field_100"]) not in seen_text:
                    seen_text.add((r["class_5.field_93"], r["class_5.field_100"]))
                    print(f'frame {r["k"]} screen {r["class_5.field_93"]}/{r["class_5.field_100"]} text: jar only {[t for t in want if t not in got][:6]} native only {[t for t in got if t not in want][:6]}')
        for key in s:
            if s[key] is None: continue
            x, y = VF.u32(s[key]), VF.u32(q.get(key, []))
            if x != y:
                group = bad.setdefault(key.split(".")[0] if not key.startswith("c5.") else key, [])
                group.append(r["k"])
                if r["k"] == group[0]:
                    d = [(i, u, v) for i, (u, v) in enumerate(zip(s[key], q.get(key, []))) if VF.u32([u]) != VF.u32([v])][:8] if len(x) == len(y) else (s[key][:20], q.get(key, [])[:20])
                    print(f'frame {r["k"]} screen {r["class_5.field_93"]}/{r["class_5.field_100"]} field {key}: (index, jar, native) {d}')
    # The pictures: every pixel outside the strings (the glyphs are FFTrainman's font).
    shots = []; worst = 0
    try:
        from PIL import Image, ImageChops, ImageDraw
        for r in rows:
            if not r.get("shot") or not (r["menu"] and r["class_5.field_91"]) or (left is not None and r["k"] >= left): continue
            j = out / f'j{r["k"]:05d}.png'; n = out / "native" / f'n{r["k"]:05d}.bmp'
            if not (j.exists() and n.exists()): continue
            x = Image.open(j).convert("RGB").crop((0, 0, 240, 320)); y = Image.open(n).convert("RGB")
            d = ImageChops.difference(x, y).convert("L").point(lambda v: 255 if v else 0)
            mask = ImageDraw.Draw(d)
            for t, tx, ty, _, _ in texts_of.get(r["k"], []):
                w = sum(9 if (ord(ch) < 0x80 or 0xFF61 <= ord(ch) <= 0xFF9F) else 13 for ch in t)   # the stand-in's glyphs run wide
                mask.rectangle((tx - 1, ty - 12, tx + w + 1, ty + 3), fill=0)
            count = d.histogram()[255]
            shots.append((r["k"], r["class_5.field_93"], r["class_5.field_100"], count)); worst = max(worst, count)
            if count: d.save(out / f'd{r["k"]:05d}.png')
            elif not a.keep: j.unlink(); n.unlink()                             # equal pictures are not kept (300 kB a frame)
    except ImportError:
        print("no PIL: pictures not compared")
    if shots: print(f"pictures {len(shots)} compared outside text; differing (frame, screen, state, pixels):", [s for s in shots if s[3]] or "none")
    if any(s[3] for s in shots): bad["pixels"] = [s[0] for s in shots if s[3]]
    json.dump({"contract": "trainman/mobile-menu-v1", "script": a.script, "fuzz": a.fuzz, "reopen": a.reopen if a.fuzz else None, "at": a.at, "setup": a.setup, "map": a.map, "seed": VF.SEED, "updates": len(rows),
               "compared": min(len(rows), len(native)), "menu_frames": menu_frames, "screens": screens, "left_for_title": left, "differing": {k: [len(v), v[0]] for k, v in bad.items()}},
              open(out / "report.json", "w"), indent=1)
    print(f"updates {len(rows)} compared {min(len(rows), len(native))} menu frames {menu_frames} screens {screens}; differing:", {k: (len(v), v[0]) for k, v in bad.items()} or "none")
    return 0 if not bad and (len(native) == len(rows) or left is not None) else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--oracle", required=True); ap.add_argument("--game", required=True)
    ap.add_argument("--native", required=True); ap.add_argument("--font", required=True)
    ap.add_argument("--chapter", default="Chapter1"); ap.add_argument("--out", required=True)
    ap.add_argument("--map", type=int, default=100); ap.add_argument("--settle", type=int, default=40, help="frames before the script starts")
    ap.add_argument("--script", default=""); ap.add_argument("--fuzz", help="SEED:N = N random keys after the script");
    ap.add_argument("--reopen", default="soft2", help="the fuzz key that opens the screen again from the field (select for a shop keeper)"); ap.add_argument("--setup", default=""); ap.add_argument("--at", default=""); ap.add_argument("--gap", type=int, default=2)
    ap.add_argument("--shots", type=int, default=0); ap.add_argument("--keep", action="store_true", help="keep the pictures that were equal"); ap.add_argument("--reuse", action="store_true")
    a = ap.parse_args()
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    rec = out / "jar.jsonl"
    if not a.reuse: record(a, rec, out)
    sys.exit(compare(a, rec, out))


if __name__ == "__main__":
    main()
