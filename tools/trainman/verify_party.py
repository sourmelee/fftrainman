"""Compare FFTrainman's New Game party state with the original Mobile jar, locally.

The original bytecode runs New Game (research decompile class_20.method_862 =
method_860 reset + method_932 chara_set load, resolved to this jar's member by
FFOracle's declaration-order index) under FFOracle's JVM oracle. Every field of the
20 MEMBER_STATUS objects (class_7, decompile names via decl_field_map) and the party
statics are compared with trainman_party_probe. Outputs stay in --output (they hold
game text); only counts and hashes belong in a committed record.
"""
import argparse
import hashlib
import json
import subprocess
import sys
import threading
from pathlib import Path

from mobile_oracle_smoke import PIN

CHAPTERS = ["Chapter1", "Chapter3", "Chapter4", "Chapter5", "ChapterGladiatorHall"]
STATE = {"slots": "field_998", "side": "field_997", "item_side": "field_1006", "count": "field_992",
         "unlocked": "field_1002", "memory": "field_1049", "gil": "field_999",
         "f984": "field_984", "f985": "field_985", "f986": "field_986"}
BOOT_FRAMES = 40          # FFOracle mobile_oracle.TABLES_READY: boot_data and chara_set loaded


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--probe", required=True, help="trainman_party_probe")
    parser.add_argument("--output", required=True)
    parser.add_argument("--chapters", nargs="*", default=CHAPTERS)
    args = parser.parse_args()
    oracle, mobile, probe, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.probe, args.output))
    if output == oracle or oracle in output.parents or output == mobile or mobile in output.parents:
        parser.error("output must be outside read-only source directories")

    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    jar = mobile / "Final_Fantasy_Legends.jar"
    inputs = [jar] + [mobile / "Scratchpads" / f"{c}.sp" for c in args.chapters]

    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs}
    before = hashes()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.mobile import jvm as J
    from ffd.mobile.symbols import build_jar_index, decl_field_map, to_decomp
    output.mkdir(parents=True, exist_ok=True)
    J.BUILD_DIR = output / "jvm-build"
    J.ensure_built()
    index = build_jar_index(mobile / "Decompiled_Java_Classes", jar)

    def resolve(name):
        value = index["methods"].get(name) or index["fields"].get(name)
        if not value:
            raise SystemExit("unresolved " + name)
        return value
    new_game = resolve("class_20.method_862")
    fmap = decl_field_map(jar, "class_7")
    report = {"contract": "doja/party/new-game-v1", "oracle_revision": PIN, "inputs": before,
              "native_probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(),
              "original_routine": {"research": "class_20.method_862", "jar": list(new_game)},
              "boot_frames": BOOT_FRAMES, "chapters": {}}
    failures = 0
    for chapter in args.chapters:
        sp = mobile / "Scratchpads" / f"{chapter}.sp"
        instance = J.MobileJVM(jar=jar)
        timer = threading.Timer(120, instance.proc.kill)
        timer.start()
        try:
            instance.boot(sp, seed=1)
            instance.step(BOOT_FRAMES)
            instance.call(*new_game)
            members = [to_decomp(m, fmap) for m in instance.get(["j", "a:[Lm;"], depth=3)]
            state = {}
            for key, field in STATE.items():
                cls, name, desc = resolve("class_20." + field)
                state[key] = instance.get([cls, f"{name}:{desc}"])
        finally:
            timer.cancel()
            if instance.proc.poll() is None:
                instance.proc.kill()
            instance.close()
        native = json.loads(subprocess.run([str(probe), str(sp)], capture_output=True, text=True,
                                           timeout=60, check=True).stdout)
        fields = mismatched = 0
        examples = []
        if len(members) != len(native["members"]):
            mismatched += 1
            examples.append("member count")
        for index_, (jar_member, native_member) in enumerate(zip(members, native["members"])):
            for key, value in jar_member.items():
                fields += 1
                if native_member.get(key) != value:
                    mismatched += 1
                    if len(examples) < 10:
                        examples.append(f"member {index_} {key}")
        state_mismatch = sorted(k for k in state if state[k] != native["state"].get(k))
        failures += mismatched + len(state_mismatch)
        report["chapters"][chapter] = {"member_fields": fields, "mismatches": mismatched, "examples": examples,
                                       "state_fields": len(state), "state_mismatches": state_mismatch}
        (output / f"{chapter}-reference.json").write_text(json.dumps({"members": members, "state": state}), encoding="utf-8")
        (output / f"{chapter}-native.json").write_text(json.dumps(native), encoding="utf-8")
        print(chapter, fields, "member fields,", mismatched, "mismatches; state", state_mismatch or "agrees", file=sys.stderr)
    report["inputs_unchanged"] = before == hashes()
    report["harness"] = ("FFOracle JVM oracle: desktop JVM with stub DoJa classes, virtual clock, seeded "
                         "instrumented Java Random, offline header patch; version-6 boot_data upconverted "
                         "to the v8 jar's magic layout (Chapter1). The routine is called directly after "
                         f"{BOOT_FRAMES} boot frames, not reached through the title menu.")
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "inputs"}, indent=2))
    if failures or not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
