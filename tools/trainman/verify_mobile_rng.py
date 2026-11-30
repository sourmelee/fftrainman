"""Compare native C++ DoJa Rand directly with original Mobile bytecode, locally."""
import argparse
import hashlib
import json
import random
import subprocess
import sys
import threading
from pathlib import Path

from mobile_oracle_smoke import PIN


def cases():
    bounds = [0, 0, 1, -1, 2, -2, 7, -7, 255, -255, 10000,
              2147483647, -2147483647, -2147483648, 0]
    seeds = [0, 1, -1, 42, 42 + (1 << 48), -(1 << 63), (1 << 63) - 1,
             1 << 47, -(1 << 47), 123456789]
    result = [(seed, list(bounds)) for seed in seeds]
    generator = random.Random(20261130)
    for _ in range(90):
        seed = generator.randrange(-(1 << 63), 1 << 63)
        sequence = [generator.randrange(-(1 << 31), 1 << 31) for _ in range(48)]
        # Interspersed zeros must leave the draw counter unchanged mid-sequence.
        for i in (0, 7, 23, 47):
            sequence[i] = 0
        result.append((seed, sequence))
    return result


def differences(reference, candidate):
    if len(reference) != len(candidate) or not reference:
        raise ValueError("capture coverage mismatch or empty capture")
    mismatches = []
    for i, (left, right) in enumerate(zip(reference, candidate)):
        for side in (left, right):
            if set(side) != {"values", "draws"} or not side["values"] or len(side["values"]) != len(side["draws"]):
                raise ValueError("invalid RNG observation")
            if any(type(n) is not int for field in side.values() for n in field):
                raise ValueError("expected integer observations")
        if left != right:
            mismatches.append(i)
    return mismatches


def run_native(probe, schedule):
    payload = "".join(f"{seed} {len(bounds)} " + " ".join(map(str, bounds)) + "\n"
                      for seed, bounds in schedule)
    process = subprocess.run([str(probe)], input=payload, text=True, capture_output=True, timeout=30, check=True)
    result = [json.loads(line) for line in process.stdout.splitlines()]
    if len(result) != len(schedule):
        raise ValueError("native probe omitted cases")
    return result


def verify_probe_input(probe):
    invalid = ["0 0\n", "0 4097\n", "0 1 2147483648\n", "0 1 -2147483649\n",
               "9223372036854775808 1 0\n", "0 2 1\n", "0 1 0 trailing\n"]
    for payload in invalid:
        result = subprocess.run([str(probe)], input=payload, text=True, capture_output=True, timeout=5)
        if result.returncode != 2 or result.stdout:
            raise ValueError("native probe did not reject malformed input")
    return len(invalid)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--probe", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    oracle, mobile, probe, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.probe, args.output))
    if output == oracle or oracle in output.parents or output == mobile or mobile in output.parents:
        parser.error("output must be outside read-only source directories")
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    jar = mobile / "Final_Fantasy_Legends.jar"
    scratchpad = mobile / "Scratchpads" / "Chapter3.sp"
    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                for p in (jar, scratchpad)}
    before = hashes()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import SYMBOLS
    output.mkdir(parents=True, exist_ok=True)
    J.BUILD_DIR = output / "jvm-build"
    J.ensure_built()
    schedule = cases()
    input_checks = verify_probe_input(probe)
    native = run_native(probe, schedule)
    reference = []
    instance = J.MobileJVM(jar=jar)
    timer = threading.Timer(45, instance.proc.kill)
    timer.start()
    try:
        # No game loop, network, version patch or resource conversion in this contract.
        instance.load(scratchpad, accept_version=False, upconvert_v6=False)
        routine = SYMBOLS["rand"]
        for seed, bounds in schedule:
            instance.rng(seed=seed, reset_count=True)
            operations = []
            for bound in bounds:
                operations.extend([instance.op_call(routine.cls, routine.name, routine.desc, bound), {"op": "rng"}])
            responses = instance.batch(operations)
            reference.append({"values": [responses[i]["ret"] for i in range(0, len(responses), 2)],
                              "draws": [responses[i]["draws"] for i in range(1, len(responses), 2)]})
        mismatches = differences(reference, native)
    finally:
        timer.cancel()
        if instance.proc.poll() is None:
            instance.proc.kill()
        instance.close()
    report = {"contract": "doja/rng/rand-v1", "oracle_revision": PIN, "inputs": before,
              "native_probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(),
              "schedule_sha256": hashlib.sha256(json.dumps(schedule).encode()).hexdigest(),
              "cases": len(schedule), "calls": sum(len(bounds) for _, bounds in schedule),
              "malformed_probe_inputs_rejected": input_checks,
              "mismatch_cases": mismatches, "draw_comparisons": "after every call",
              "inputs_unchanged": before == hashes(), "original_game_loop": False,
              "patches": [], "resource_upconversion": False,
              "limitations": "Seeded instrumented Java Random; no handset timing, gameplay or other RNG API verification"}
    for name, capture in (("reference", reference), ("native", native)):
        (output / (name + ".json")).write_text(json.dumps(capture), encoding="utf-8")
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    if mismatches or not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
