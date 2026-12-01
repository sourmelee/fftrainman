"""Compare a bounded native field dispatcher subset with original Mobile routines."""
import argparse
import hashlib
import json
from pathlib import Path
import random
import struct
import subprocess
import sys
import threading
from mobile_oracle_smoke import PIN

VAR_SIZES = [128, 80, 32, 24, 8]
FLAG_SIZES = [4, 16, 3, 16, 1]


def schedule():
    rng = random.Random(20261201)
    cases = []
    def integer():
        return rng.randrange(-(1 << 31), 1 << 31)
    def state():
        return {"variables": [[integer() for _ in range(n)] for n in VAR_SIZES],
                "flags": [[integer() for _ in range(n)] for n in FLAG_SIZES],
                "bank5_variables": [integer(), integer()], "bank5_flags": integer(),
                "frame": [integer() for _ in range(17)]}
    def add(s, command):
        cases.append({**s, "command": command.hex()})
    for bank in range(6):
        for control in range(4):
            for index in [-1, 0, 31, 32 * (FLAG_SIZES[bank] if bank < 5 else 1) - 1]:
                s = state()
                values = [bank, index, control]
                mask = rng.randrange(8)
                operands = []
                for bit, value in enumerate(values):
                    s["variables"][2][bit] = value
                    operands.append(bit if mask & (1 << bit) else value)
                add(s, bytes([4, mask]) + struct.pack(">hhh", *operands))
    for _ in range(240):
        s = state()
        mask, bit = rng.randrange(128), 0
        command = bytearray([0x3d, mask])
        for _ in range(2):
            target = rng.choice([0, 1, 2, 3, 9, 10])
            bank = rng.randrange(6)
            value = (rng.randrange(10) if target == 0 else
                     rng.randrange(32 * (FLAG_SIZES[bank] if bank < 5 else 1)) if target == 1 else
                     rng.randrange(VAR_SIZES[bank] if bank < 5 else 2) if target == 3 else integer())
            command.extend([rng.randrange(9), target])
            for width, v in zip([2, 2, 4], [rng.randrange(10), bank, value]):
                s["variables"][2][bit] = v
                command.extend(struct.pack(">h" if width == 2 else ">i", bit if mask & (1 << bit) else v))
                bit += 1
        cmp = rng.randrange(11)
        s["variables"][2][6] = cmp
        command.extend(struct.pack(">hh", 6 if mask & 64 else cmp, rng.randrange(-8, 1024)))
        add(s, command)
    for _ in range(48):
        s = state()
        bank, count = rng.randrange(6), rng.randrange(1, 12)
        command = bytearray([0x6b, bank, count])
        for _ in range(count):
            command.extend(struct.pack(">hi", rng.randrange(VAR_SIZES[bank] if bank < 5 else 2), integer()))
        add(s, command)
    for _ in range(24):
        add(state(), bytes([0x32, rng.randrange(256)]))
        add(state(), bytes([0x3f]) + struct.pack(">h", rng.randrange(-32768, 32768)))
        add(state(), bytes([0x57]))
    for bank in [0, 1]:
        for wait in [0, 64]:
            for message in range(8):
                flags = (16 if bank == 0 else 0) | wait | rng.choice([0, 1, 2, 8, 32])
                add(state(), bytes([0, 0, message, rng.choice([0, 2, 4]), 0, flags, rng.randrange(9)]))
    return cases


def native_payload(cases):
    lines = []
    for case in cases:
        values = (case["frame"] + sum(case["variables"], []) + sum(case["flags"], [])
                  + case["bank5_variables"] + [case["bank5_flags"]])
        lines.append(case["command"] + " " + " ".join(map(str, values)))
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ["oracle", "mobile", "probe", "output"]:
        parser.add_argument("--" + argument, required=True)
    args = parser.parse_args()
    oracle, mobile, probe, output = [Path(getattr(args, name)).resolve() for name in ["oracle", "mobile", "probe", "output"]]
    if output == oracle or oracle in output.parents or output == mobile or mobile in output.parents:
        parser.error("output must be outside read-only sources")
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    jar, scratchpad = mobile / "Final_Fantasy_Legends.jar", mobile / "Scratchpads/Chapter3.sp"
    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                for p in [jar, scratchpad, mobile / "Decompiled_Java_Classes/class_10.java",
                          mobile / "Decompiled_Java_Classes/class_20.java"]}
    before = hashes()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_index
    from ffd.mobile.tables import parse_names
    from ffd.containers.sp import parse_sp
    index = build_index(mobile / "Decompiled_Java_Classes")
    dispatch = index["methods"]["class_10.method_482"]
    if dispatch != ("i", "b", "([B[I)V"):
        raise ValueError("unexpected original dispatcher identity")
    def field(name):
        cls, member, desc = index["fields"][name]
        return [cls, member + ":" + desc]
    output.mkdir(parents=True, exist_ok=True)
    J.BUILD_DIR = output / "jvm-build"
    J.ensure_built()
    cases = schedule()
    native_process = subprocess.run([str(probe)], input=native_payload(cases), text=True,
                                    capture_output=True, timeout=30, check=True)
    native = [json.loads(line) for line in native_process.stdout.splitlines()]
    if len(native) != len(cases):
        raise ValueError("native observation coverage mismatch")
    malformed = ["", "xyz\n", "5\n", "57\n", "57 2147483648\n", "a" * 16385 + "\n",
                 native_payload(cases[:1]).rstrip() + " trailing\n"]
    for payload in malformed:
        invalid = subprocess.run([str(probe)], input=payload, text=True, capture_output=True, timeout=5)
        if invalid.returncode != 2 or invalid.stdout:
            raise ValueError("native probe accepted malformed input")
    var_paths = [["i", name + ":[I"] for name in ["A", "C", "B", "D", "E"]]
    flag_paths = [["i", name + ":[I"] for name in ["v", "x", "w", "y", "z"]]
    bank5_paths = [["j", name + ":I"] for name in ["s", "t", "u"]]
    reference, mismatches = [], []
    instance = J.MobileJVM(jar=jar)
    timer = threading.Timer(60, instance.proc.kill)
    timer.start()
    try:
        instance.load(scratchpad, accept_version=False, upconvert_v6=False)
        const = [0] * 256; const[111] = 3
        instance.set(field("class_10.field_437"), const)
        instance.set(field("class_10.field_286"), [f"chapter {i}\nline" for i in range(8)])
        instance.set(field("class_10.field_287"), [f"speaker {i}" for i in range(8)])
        instance.set(["j", "a:[Ljava/lang/String;"], [f"system {i}\nline" for i in range(8)])
        for case_index, case in enumerate(cases):
            command = bytes.fromhex(case["command"])
            ops = [{"op": "set", "path": path, "value": values}
                   for paths, banks in [(var_paths, case["variables"]), (flag_paths, case["flags"])]
                   for path, values in zip(paths, banks)]
            ops += [{"op": "set", "path": path, "value": value}
                    for path, value in zip(bank5_paths, case["bank5_variables"] + [case["bank5_flags"]])]
            if command[0] == 0:
                ops += [{"op": "set", "path": field("class_10.field_283"), "value": [0] * 12},
                        {"op": "set", "path": field("class_10.field_284"), "value": []}]
            ops += [{"op": "rng", "seed": 1, "reset_count": True}]
            call_at = len(ops)
            call = instance.op_call(*dispatch, [b - 256 if b > 127 else b for b in command], case["frame"], depth=6)
            call["args_out"] = True
            ops.append(call)
            ops += [{"op": "get", "path": path} for path in var_paths + flag_paths + bank5_paths]
            ops.append({"op": "rng"})
            if command[0] == 0:
                ops.append({"op": "get", "path": field("class_10.field_284")})
            observed = instance.batch(ops)
            values = observed[call_at+1:]
            result = {"frame": observed[call_at]["args"][1], "variables": values[:5], "flags": values[5:10],
                      "bank5_variables": values[10:12], "bank5_flags": values[12]}
            problems = [key for key, value in result.items() if native[case_index][key] != value]
            if values[13]["draws"] != 0:
                problems.append("RNG draws")
            if command[0] == 0:
                prefix, original_id = observed[-1][0].split(" ", 1)
                if prefix not in ["chapter", "system"]:
                    raise ValueError("unexpected original message observation")
                expected_bank = 0 if prefix == "chapter" else 1
                if native[case_index]["effect"][1] != expected_bank:
                    problems.append("message bank")
                if native[case_index]["effect"][2] != int(original_id):
                    problems.append("message id")
            if problems:
                mismatches.append({"case": case_index, "fields": problems})
            reference.append(result)
        # Check the recovered save-point string using the original text-table loader and resolver.
        boot = parse_sp(scratchpad)["boot_data.dat"]
        loaded = instance.call(*index["methods"]["class_20.method_933"], [b-256 if b>127 else b for b in boot])["ret"]
        resolved = instance.call(*index["methods"]["class_10.method_303"], 0, 1)["ret"]
        text_match = bool(loaded) and resolved == parse_names(boot)[1][0]
        text_hash = hashlib.sha256(resolved.encode("utf-8")).hexdigest()
    finally:
        timer.cancel()
        if instance.proc.poll() is None:
            instance.proc.kill()
        instance.close()
    report = {"contract": "doja/field/dispatcher-subset-v1", "oracle_revision": PIN, "inputs": before,
              "evidence": "M-VERIFIED for compared routine state/frame fields and message bank/id selection only",
              "native_probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(),
              "schedule_sha256": hashlib.sha256(native_payload(cases).encode()).hexdigest(),
              "cases": len(cases), "opcodes": sorted({int(case["command"][:2], 16) for case in cases}),
              "malformed_probe_inputs_rejected": len(malformed),
              "mismatches": mismatches, "save_point_text_matches_original_resolver": text_match,
              "save_point_text_sha256": text_hash, "rng_draws_per_case": 0,
              "inputs_unchanged": before == hashes(), "original_game_loop": False,
              "scratchpad_patches": [], "resource_upconversion": False,
              "harness": "Pinned FFOracle DoJa stubs, reflection and counting Java RNG; no game loop",
              "limitations": "Routine-level injected synthetic state; no original event scheduler, input activation, renderer, audio or handset timing comparison"}
    for name, capture in [("schedule", cases), ("reference", reference), ("native", native)]:
        (output / (name + ".json")).write_text(json.dumps(capture), encoding="utf-8")
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    if mismatches or not text_match or not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
