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
VM_ACTOR_FIELDS = (721, 722, 723, 724, 748, 756, 768, 771, 772, 773, 778, 779, 782, 797)
TRACE_ACTOR_FIELDS = (694, 696, 725, 726, 744, 745, 749, 750, 793, 794, 795, 800, 802)
TRACE_FIELDS = (541, 578, 580, 592, 593, 609, 610, 611, 634, 636, 549, 554, 555, 557, 559, 562, 573, 574, 575, 577,
                545, 546, 547, 548, 550, 551, 552, 614, 615, 616, 624, 531, 533, 679, 595, 596)
STATE_FIELDS = (545, 546, 549, 605, 606, 607, 610, 611, 612, 613, 627, 628, 630, 631)
TITLE_KEYS = ["select", None, "select", None, None, "select", None, "select", None, None, "select", None, None,
              "select", None, None, "select", None, None, None]


def main():
    global SEED
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--probe", required=True, help="trainman_battle_probe")
    parser.add_argument("--output", required=True)
    parser.add_argument("--chapter", default=None, help="CHAPTER:SLOT = another chapter: continue from its dump's save slot and start --formation there (class_20.method_1094, class_10.method_177, 281)")
    parser.add_argument("--inherit", default=None, help="with --chapter CHAPTER: start it from another dump's save SOURCE:SLOT instead (class_20.method_1099)")
    parser.add_argument("--frames", type=int, default=60)
    parser.add_argument("--formation", type=int, default=None, help="replace the world-map battle's formation (method_810)")
    parser.add_argument("--bag", default="", help="put items into the jar's bag at the battle frame: id:count,...")
    parser.add_argument("--keys", default="", help="key presses during the battle: frame:key[+key],... (DoJa key names)")
    parser.add_argument("--trace", action="store_true", help="also write the jar's per-frame battle state (jar_trace.json)")
    parser.add_argument("--member", default="", help="set party member fields in the jar before the dump: member:field[.index]=value,...")
    parser.add_argument("--poke", default="", help="set battle actor fields before a frame, in both: frame:actor:field=value,...")
    parser.add_argument("--seed", type=int, default=20261221, help="java.util.Random seed at the battle frame")
    args = parser.parse_args()
    keys = {}
    for item in filter(None, args.keys.split(",")):
        f, names = item.split(":")
        keys[int(f)] = names.split("+")
    SEED = args.seed
    pokes = {}
    for item in filter(None, args.poke.split(",")):
        f, k, fv = item.split(":")
        n, v = fv.split("=")
        pokes.setdefault(int(f), []).append((int(k), int(n), int(v)))
    oracle, mobile, probe, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.probe, args.output))
    if output == oracle or oracle in output.parents or output == mobile or mobile in output.parents:
        parser.error("output must be outside read-only source directories")

    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    jar = mobile / "Final_Fantasy_Legends.jar"
    chapter = (args.chapter or "Chapter1").split(":")
    sp = mobile / "Scratchpads" / f"{chapter[0]}.sp"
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
    frames, actors, state, clocks, vm_states = [], None, None, [], []
    try:
        jvm.boot(sp, seed=1)
        jvm.step(180)
        dirs = [J.KEY_UP, J.KEY_LEFT, J.KEY_DOWN, J.KEY_RIGHT]
        walked = 0
        if args.chapter:                                     # another chapter: from a save slot, no walk
            M = lambda n: index["methods"][n]
            jvm.press("select", 10)
            jvm.call(*M("class_20.method_862"))
            if args.inherit:
                source, slot = args.inherit.split(":")
                body = (mobile / "Scratchpads" / f"{source}.sp").read_bytes()[64 + 128 + int(slot) * 4450:][:4450]
                jvm.set(F("class_20.field_971") + [0], list(body)); jvm.set(F("class_20.field_968"), 1)
                if not jvm.call(*M("class_20.method_1099"))["ret"]: raise SystemExit("the jar refused the save")
                jvm.call(*M("class_10.method_176"), 100)
            else:
                if not jvm.call(*M("class_20.method_1094"), int(chapter[1]))["ret"]: raise SystemExit("the jar refused the slot")
                jvm.call(*M("class_10.method_177")); jvm.call(*M("class_20.method_1013"), 3, 0, 3)
            jvm.step(30)
            op = [0x50]
            for v in (args.formation, 0, 0, 0, 0, 0, 0): op += [0, v >> 8 & 255, v & 255]
            jvm.call(*M("class_10.method_281"), op); jvm.call(*M("class_10.method_192"), 262146, 0)
        else:
            for k in TITLE_KEYS:
                jvm.step(10, input=[[0, None, [k]]] if k else None)
        while jvm.get(F("class_20.field_897")) != 4:
            jvm.step(1, input=None if args.chapter else [[0, 1 << dirs[(walked // 24) % 4], None]])
            walked += 1
            if walked > 5000:
                raise SystemExit("no battle started")
        if args.formation is not None and not args.chapter:   # another formation: method_810, then method_551's hook-4 check
            m810 = index["methods"]["class_16.method_810"]
            jvm.call(m810[0], m810[1], m810[2], args.formation)
            jvm.set(F("class_16.field_600"), args.formation)
            f681 = jvm.get(F("class_16.field_681"))
            if f681 and f681 > 0:
                m781 = index["methods"]["class_16.method_781"]
                if not jvm.call(m781[0], m781[1], m781[2], 4, f681).get("ret"):
                    jvm.set(F("class_16.field_681"), 0)
        for item in filter(None, args.member.split(",")):    # member fields (class_7), read back by the dump
            m, fv = item.split(":")
            fld, v = fv.split("=")
            n, _, idx = fld.partition(".")
            c, name, d = index["fields"][f"class_7.field_{n}"]
            jvm.set(F("class_20.field_993") + [int(m), f"{name}:{d}"] + ([int(idx)] if idx else []), int(v))
        if args.bag:                                          # items into the bag of field_1006's side (method_888's effect)
            side = jvm.get(F("class_20.field_1006"))
            order = list(jvm.get(F("class_20.field_1008"), depth=3)[side])
            for entry in args.bag.split(","):
                item, count = (int(x) for x in entry.split(":"))
                jvm.set(F("class_20.field_1007") + [side, item], count)
                if item not in order:
                    slot = order.index(0)
                    order[slot] = item
                    jvm.set(F("class_20.field_1008") + [side, slot], item)
        jvm.rng(seed=SEED, log=True, reset_count=True)
        # The oracle's keypad mask is sticky: the walk's last direction stays held into the battle
        # (a press of the same key then repeats after three frames, as on the phone).
        held_mask = 1 << dirs[((walked - 1) // 24) % 4] if walked and not args.chapter else 0
        dump = {"seed": SEED, "walked": walked, "held": held_mask,
                "members": [to_decomp(m, fm7) for m in jvm.get(F("class_20.field_993"), depth=3)],
                "j": {k: jvm.get(F(f"class_20.field_{k}"), depth=3) for k in (975, 976, 997, 998, 984, 985, 974, 977, 999, 986, 1006, 900, 1007, 1008)},
                "c": {k: jvm.get(F(f"class_16.field_{k}"), depth=3) for k in (600, 601, 602, 603, 604, 607)},
                # class_1 (sound) at the battle frame, and its three AudioPresenter stubs.
                "snd": {k: jvm.get(F(f"class_1.field_{k}"), depth=2) for k in range(9, 22)},
                # AudioPresenter.getMediaResource() != null (method_43 stops only then).
                "presenters": [jvm.ihash([F("class_1.field_25") + [k, "sound:Lcom/nttdocomo/ui/MediaSound;"]])[0] is not None
                               for k in range(3)]}
        jvm.trace()                                          # clear: sound events are read per frame below
        jar_sounds = []
        phase2 = None
        for f in range(args.frames):
            for k, n, v in pokes.get(f, []):
                c, name, d = index["fields"][f"class_17.field_{n}"]
                jvm.set(F("class_16.field_540") + [k, f"{name}:{d}"], v)
            jvm.glog(on=True)
            jvm.step(1, input=[[0, None, keys[f]]] if f in keys else None)
            frames.append(jvm.glog(on=False))
            jar_sounds.append([[e["ev"], e["port"]] + ([e["bank"], e["idx"]] if e["ev"] == "play" else [])
                               for e in jvm.trace() if e.get("ev") in ("play", "stop")])
            jvm.screenshot(output / f"jar_{f:02d}.png")
            if f == 0:
                actors = [to_decomp(a, fm17) for a in jvm.get(F("class_16.field_540"), depth=2)]
                state = {k: jvm.get(F(f"class_16.field_{k}")) for k in STATE_FIELDS}
                draws = jvm.rng()["draws"]
            if phase2 is None and jvm.get(F("class_16.field_549")) == 2:
                phase2 = f
            acts = [to_decomp(a, fm17) for a in jvm.get(F("class_16.field_540"), depth=2)]
            clocks.append({k: (a.get("field_768"), a.get("field_723")) for k, a in enumerate(acts) if a.get("field_683")})
            vm = {"rng": jvm.rng()["draws"]}
            for k in (641, 643, 644, 647, 648, 670, 671, 672):
                vm[k] = jvm.get(F(f"class_16.field_{k}"))
            vm[649] = list(jvm.get(F("class_16.field_649")))
            frames673 = jvm.get(F("class_16.field_673"), depth=2)
            vm[673] = [list(frames673[k]) for k in range(vm[670] + 1)] if vm[670] is not None and vm[670] >= 0 else []
            vm[674] = [k for k, on in enumerate(jvm.get(F("class_16.field_674"))) if on]
            vm[675] = {k: v for k, v in enumerate(jvm.get(F("class_16.field_675"))) if v}
            full = [to_decomp(a, fm17) for a in jvm.get(F("class_16.field_540"), depth=4)]
            vm["actors"] = {}
            for k, a in enumerate(full):
                if not a.get("field_683"):
                    continue
                row = {n: a.get(f"field_{n}") for n in VM_ACTOR_FIELDS}
                f796, f797 = a.get("field_796"), a.get("field_797") or 0
                row[796] = list(f796[max(0, f797)]) if f796 else None
                row["t"] = {n: a.get(f"field_{n}") for n in TRACE_ACTOR_FIELDS}
                row["t"]["stack"] = [list(f796[i]) for i in range(max(0, f797) + 1)] if f796 else None
                vm["actors"][k] = row
            vm["t"] = {k: jvm.get(F(f"class_16.field_{k}")) for k in TRACE_FIELDS}
            for k in (558, 576):
                o = jvm.get(F(f"class_16.field_{k}"), depth=1)
                vm["t"][f"{k}i"] = to_decomp(o, fm17).get("field_684", -1) if isinstance(o, dict) else -1
            c568 = jvm.get(F("class_16.field_568"))
            vm["t"]["568"] = list(c568[:3]) if c568 else None
            vm["t"]["898"] = jvm.get(F("class_20.field_898"))   # the main-loop mode requested (4 = battle; method_641 hands over)
            vm["labels"] = list(jvm.get(F("class_20.field_891")))[:2] + [jvm.get(F("class_20.field_903"))]   # the soft key labels shown, the volume step
            if (vm["t"].get(549) or 0) >= 3 or 4 <= (vm["t"].get(557) or 0) <= 6:   # the end phases and the item / hand lists
                vm["t"]["g999"] = list(jvm.get(F("class_20.field_999")))
                mem = [to_decomp(m, fm7) for m in jvm.get(F("class_20.field_993"), depth=3)]
                side = jvm.get(F("class_20.field_997"))
                for s, mid in enumerate(jvm.get(F("class_20.field_998"), depth=2)[side]):
                    if mid is None or mid < 0:
                        continue
                    m = mem[mid]
                    job = m["field_176"]
                    vm["t"][f"m{s}"] = [m["field_177"], m["field_200"], m["field_201"], m["field_202"], m["field_203"],
                                        m["field_197"][job] if job < 20 else 0, m["field_199"][job] if job < 20 else 0] + list(m["field_181"])
                bag = [x for i, n in enumerate(jvm.get(F("class_20.field_1009"))) if n for x in (i, n)]
                vm["t"]["bag"] = bag if bag else -1                 # id, count pairs (-1: empty)
            vm_states.append(vm)
    finally:
        timer.cancel()
    if args.trace:
        (output / "jar_trace.json").write_text(json.dumps(vm_states, ensure_ascii=False, default=str), encoding="utf-8")
        if jvm.proc.poll() is None:
            jvm.proc.kill()
        jvm.close()
    (output / "inject.json").write_text(json.dumps(dump, ensure_ascii=False), encoding="utf-8")
    lines = [f"seed {SEED}", f"speed {dump['j'][975]} {dump['j'][976]}", f"side {dump['j'][997]}",
             f"caps {dump['j'][984]} {dump['j'][985]}", f"opts {dump['j'][974]} {dump['j'][977]}",
             f"gil {dump['j'][999][0]} {dump['j'][999][1]} {dump['j'][986]} {dump['j'][1006]}", f"mode {dump['j'][900]}",
             f"held {dump['held']}"]
    for s, bag in enumerate(dump["j"][1007]):
        lines.append(f"bag {s} " + " ".join(f"{i}={n}" for i, n in enumerate(bag) if n))
    for s, order in enumerate(dump["j"][1008]):                # field_1008: the bag's display order
        lines.append(f"order {s} " + " ".join(f"{i}={n}" for i, n in enumerate(order) if n))
    for f, names in sorted(keys.items()):
        mask = 0
        for name in names:
            mask |= 1 << J.key_code(name)
        lines.append(f"key {f} {mask}")
    for f, items in sorted(pokes.items()):
        for k, n, v in items:
            lines.append(f"poke {f} {k} {n} {v}")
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
    # class_1 at the battle frame: "snd <field> <values>", then "pres <port> <has sound> <remaining>".
    for k, v in dump["snd"].items():
        vals = v if isinstance(v, list) else [v]
        lines.append(f"snd {k} " + " ".join(str(int(x)) for x in vals))
    for port, has in enumerate(dump["presenters"][:3]):
        lines.append(f"pres {port} {int(has)} -1")
    c = dump["c"]
    lines.append(f"start {c[600]} {c[601]} {c[602]} {c[603]} {c[604]} {c[607]}")
    (output / "state.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    subprocess.run([str(probe), str(sp), str(output / "state.txt"), str(args.frames), str(output / "native"), str(jar)],
                   check=True, timeout=300)

    native_clocks, native_stop = [], None
    for line in (output / "native_trace.txt").read_text(encoding="utf-8").splitlines():
        parts = line.split()
        f = int(parts[0])
        row = {}
        for part in parts[1:]:
            if part.startswith("stop=") and part != "stop=0" and native_stop is None:
                native_stop = f
            if part.startswith("a") and "=" in part and "/" in part:
                k, rest = part[1:].split("=")
                value, flags = rest.split("/")[0], rest.split(":")[1]
                row[int(k)] = (int(value), int(flags))
        native_clocks.append(row)
    clock_compared = clock_mismatch = 0
    first_clock_mismatch = None
    for f in range(min(len(clocks), len(native_clocks), (native_stop or args.frames) + 1)):
        for k, v in clocks[f].items():
            clock_compared += 1
            if native_clocks[f].get(k) != tuple(v):
                clock_mismatch += 1
                if first_clock_mismatch is None:
                    first_clock_mismatch = {"frame": f, "actor": k, "jar": v, "native": native_clocks[f].get(k)}
    def parse_blocks(text):
        blocks, cur = [], None
        for line in text.splitlines():
            p = line.split()
            if not p:
                continue
            h = p[0]
            if h == "frame":
                cur = {"frame": int(p[1]), "actors": {}, "673": [], "674": [], "675": {}}
                blocks.append(cur)
            elif h == "rng":
                cur["rng"] = int(p[1])
            elif h in ("c", "t"):
                for x in p[1:]:
                    k, v = x.split("=")
                    cur[k] = [int(y) for y in v.split(",")] if "," in v else int(v)
            elif h == "649":
                cur["649"] = [int(x) for x in p[1:]]
            elif h.startswith("673."):
                cur["673"].append([int(x) for x in p[1:]])
            elif h == "674":
                cur["674"] = [int(x) for x in p[1:]]
            elif h == "675":
                cur["675"] = {int(x.split("=")[0]): int(x.split("=")[1]) for x in p[1:]}
            elif h.startswith("a"):
                row = {}
                for x in p[1:]:
                    k, v = x.split("=")
                    row[k] = v if k == "stack" else int(v)
                cur["actors"][int(h[1:])] = row
        return blocks

    def compare(j, n):
        """The jar's state after a frame against the native one: (fields compared, differences)."""
        diffs, count = [], 0
        for k in ("rng", 641, 643, 644, 647, 648, 670, 671, 672):
            count += 1
            nk = k if k == "rng" else str(k)
            if j.get(k) != n.get(nk):
                diffs.append((str(k), j.get(k), n.get(nk)))
        for k, v in j["t"].items():
            count += 1
            nv = n.get(str(k))
            if isinstance(v, list):
                if v != nv:
                    diffs.append((str(k), v, nv))
            elif int(v) != nv:
                diffs.append((str(k), v, nv))
        if n.get("labels"):                                  # the volume key's label (the pause) is the shell's: 5 + the step
            left, right, volume = n["labels"]
            count += 1
            if j["labels"][:2] != [5 + j["labels"][2] if volume else left, right]:                # (a battle frame always names both)
                diffs.append(("labels", j["labels"], n["labels"]))
        for k in (649, 673, 674):
            count += 1
            if j[k] != n[str(k)]:
                diffs.append((str(k), j[k], n[str(k)]))
        count += 1
        if j[675] != n["675"]:
            diffs.append(("675", j[675], n["675"]))
        for a, row in j["actors"].items():
            na = n["actors"].get(a, {})
            for k, v in list(row.items()) + list(row["t"].items()):
                if k in ("t", 796):
                    continue
                count += 1
                if k == "stack":
                    js = "/".join(",".join(str(x) for x in r) for r in v) if v else ""
                    ns = na.get("stack", "")
                    if ns == "" and js == "0,0,0,0,0,0,0,0":
                        ns = js
                    if js != ns:
                        diffs.append((f"a{a}.stack", js, ns))
                    continue
                if int(v) != na.get(str(k)):
                    diffs.append((f"a{a}.{k}", v, na.get(str(k))))
        return count, diffs

    # A hand-over to main-loop mode 1 (the game over after a defeat) is acted on by class_20 in the
    # same tick: it re-runs method_551 and reloads the party and field, which is outside class_16.
    # That frame is compared on the hand-over itself (the requested mode and field_545 / 546).
    def compare_at(j, n):
        if n.get("898") == 1:
            keys = ("545", "546", "898")
            diffs = [(k, j["t"].get(int(k)) if k != "898" else j["t"].get("898"), n.get(k)) for k in keys]
            return len(keys), [d for d in diffs if d[1] != d[2]]
        return compare(j, n)

    # At the stop: an action stop is compared on the frame before (the jar starts method_739 on
    # the stop frame), a command stop and an end (method_641) on their own frame.
    vm_report = None
    vm_path = output / "native_vm.txt"
    stop_state = parse_blocks(vm_path.read_text(encoding="utf-8")) if vm_path.exists() else []
    if stop_state and stop_state[0]["frame"] < len(vm_states):
        count, diffs = compare_at(vm_states[stop_state[0]["frame"]], stop_state[0])
        vm_report = {"frame": stop_state[0]["frame"], "stop_frame": native_stop, "fields_compared": count,
                     "mismatches": diffs[:12], "mismatch_count": len(diffs),
                     "handover_mode": stop_state[0].get("898")}
    # Every frame before that.
    blocks = parse_blocks((output / "native_vmtrace.txt").read_text(encoding="utf-8"))
    last = stop_state[0]["frame"] if stop_state else min(len(blocks), len(vm_states)) - 1
    frame_fields = frame_bad = 0
    first_frame_bad = None
    samples = []
    for f in range(0, min(last + 1, len(blocks), len(vm_states))):
        count, diffs = compare_at(vm_states[f], blocks[f])
        frame_fields += count
        if diffs:
            frame_bad += 1
            if first_frame_bad is None:
                first_frame_bad = {"frame": f, "diffs": diffs[:8]}
            if len(samples) < 12:
                samples.append({"frame": f, "diffs": diffs[:6]})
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
    # The top message (method_592) is drawn into buffer 1's window at (0, 136) and copied to (0, 0).
    top_strings = []
    for f, calls in enumerate(frames):
        for call in calls:
            if call[1] == "drawString" and 136 <= call[4] <= 160 and (native_stop is None or f < native_stop):
                text, x, y = call[2], call[3], call[4] - 136
                boxes.append((x - 2, y - 13, x + 12 * len(text) + 4, y + 4))
                top_strings.append({"frame": f, "text": text, "x": x, "y": call[4]})
    # The treasure window (method_556) draws into buffer 1's rows 0..104; method_554 case 2 copies
    # rows 0..24 in place and 24..104 down by 24.
    for f, calls in enumerate(frames):
        if f >= len(vm_states) or (vm_states[f]["t"].get(549) or 0) < 3 or (native_stop is not None and f >= native_stop):
            continue
        for call in calls:
            if call[1] == "drawString" and str(call[0]).startswith("img:") and call[4] < 120:
                text, x, y = str(call[2]), call[3], call[4]
                y = y if y < 24 + 10 else y + 24
                boxes.append((x - 2, y - 13, x + 12 * len(text) + 4, y + 4))
    # The party and enemy windows (method_699 / 701) are redrawn into buffer 0's rows 184..320 when
    # field_608 bits 13 / 15 ask for it; buffer 0 is copied in place. (Buffer 1 strings at those
    # rows get an unshifted box too: extra masking only.)
    for f, calls in enumerate(frames):
        if native_stop is not None and f >= native_stop:
            continue
        for call in calls:
            if call[1] == "drawString" and str(call[0]).startswith("img:") and call[4] - 10 >= 184:
                text, x, y = str(call[2]), call[3], call[4]
                boxes.append((x - 2, y - 13, x + 12 * len(text) + 4, y + 4))
    # The list windows and the party target window (method_577..580) draw into buffer 1's rows
    # 160..296, which method_555 copies 24 lower while field_608 bit 16 is set.
    for f, calls in enumerate(frames):
        if native_stop is not None and f >= native_stop:
            continue
        for call in calls:
            if call[1] == "drawString" and str(call[0]).startswith("img:") and 160 <= call[4] - 10 < 296:
                text, x, y = str(call[2]), call[3], call[4] + 24
                boxes.append((x - 2, y - 13, x + 12 * len(text) + 4, y + 4))
    native_top = (output / "native_top.txt").read_text(encoding="utf-8").splitlines() if (output / "native_top.txt").exists() else []
    area_bad = hud_bad = 0
    pixel_samples = []
    hud_frames = 0
    for f in range(1, args.frames):
        a = np.asarray(Image.open(output / f"native_{f:02d}.ppm").convert("RGB")).astype(int)
        b = np.asarray(Image.open(output / f"jar_{f:02d}.png").convert("RGB")).astype(int)
        d = np.abs(a - b).sum(2) > 0
        if f < (native_stop if native_stop is not None else args.frames + 1):   # the stop frame shows the command cursor (layer 3)
            hud_frames += 1
            frame_boxes = [(c[3] - 2, c[4] - 13, c[3] + 12 * len(c[2]) + 4, c[4] + 4)   # this frame's own strings (menus)
                           for c in frames[f] if c[1] == "drawString" and not str(c[0]).startswith("img:")]
            for x0, y0, x1, y1 in boxes + frame_boxes:   # the oracle draws text with a desktop AWT font
                d[max(y0, 0):y1, max(x0, 0):x1] = False
            area_bad += int(d[:184].sum())
            hud_bad += int(d[184:].sum())
            if d.any() and len(pixel_samples) < 8:
                ys, xs = np.nonzero(d)
                pixel_samples.append({"frame": f, "pixels": int(d.sum()), "box": [int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())],
                                      "native": a[ys[0], xs[0]].tolist(), "jar": b[ys[0], xs[0]].tolist()})
    # Sound: class_1's play / stop calls on its three presenters, per frame (the jar's from the
    # oracle trace, the native from class_1's port driven by the battle's requests), to the stop.
    native_sounds = []
    sound_file = output / "native_sound.txt"
    if sound_file.exists():
        for line in sound_file.read_text(encoding="utf-8").splitlines():
            parts = line.split()
            native_sounds.append([[p.split(",")[0]] + [int(x) for x in p.split(",")[1:]] for p in parts[1:]])
    sound_frames = min(last + 1, len(native_sounds), len(jar_sounds))
    sound_diffs = [{"frame": f, "jar": jar_sounds[f], "native": native_sounds[f]}
                   for f in range(sound_frames) if jar_sounds[f] != native_sounds[f]]
    sound_report = {"frames": sound_frames, "events_jar": sum(len(x) for x in jar_sounds[:sound_frames]),
                    "events": [[f] + e for f in range(sound_frames) for e in jar_sounds[f]][:24],
                    "frames_differing": len(sound_diffs), "first_differences": sound_diffs[:6]}
    report = {"contract": "trainman/mobile-battle-v1", "oracle_revision": PIN, "inputs": before,
              "native_probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(),
              "battle": {"formation": c[600], "background": c[601], "palette": c[602], "bgm": c[603],
                         "world_map_frames_walked": walked, "seed": SEED},
              "setup": {"actor_fields": fields, "mismatches": mismatches, "examples": examples,
                        "state_fields": len(STATE_FIELDS), "state_mismatches": state_mismatch,
                        "rng_draws_jar": draws, "rng_draws_native": native["c"].get("rng"), "rng_agrees": rng_ok},
              "frames": {"compared": args.frames - 1, "battle_area_pixels_differing": area_bad,
                         "jar_phase2_from_frame": phase2, "native_stop_frame": native_stop, "hud_frames_compared": hud_frames,
                         "hud_pixels_differing_outside_text": hud_bad,
                         "battle_area_note": "compared up to the native stop, outside text boxes",
                         "first_differences": pixel_samples},
              "top_message": {"jar_draws": top_strings[:1] + ([{"count": len(top_strings)}] if top_strings else []),
                              "native_text": sorted(set(native_top)),
                              "same_text": sorted({t["text"] for t in top_strings}) == sorted(set(native_top))},
              "atb": {"actor_frames_compared": clock_compared, "mismatches": clock_mismatch, "first_mismatch": first_clock_mismatch},
              "vm_at_stop": vm_report,
              "vm_every_frame": {"frames": min(last + 1, len(blocks), len(vm_states)), "fields_compared": frame_fields,
                                 "frames_differing": frame_bad, "first": first_frame_bad, "samples": samples},
              "sound": sound_report,
              "inputs_unchanged": before == hashes(),
              "harness": ("FFOracle JVM oracle: desktop JVM with stub DoJa graphics (integer alpha blending), "
                          "virtual clock, seeded instrumented java.util.Random reseeded at the battle frame; the "
                          "battle is a random world-map battle of the dump's own save, not battle 150.")}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "inputs"}, indent=2))
    if (mismatches or state_mismatch or not rng_ok or area_bad or hud_bad or clock_mismatch or not report["top_message"]["same_text"]
            or (vm_report is not None and vm_report["mismatch_count"]) or frame_bad or sound_diffs or not report["inputs_unchanged"]):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
