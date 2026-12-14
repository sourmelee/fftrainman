"""Check FFTrainman's walk cadence constants against FFOracle's decoded Mobile data.

Reads each supplied scratchpad with FFOracle (record 1 animations 5-8, field constants)
and compares them with the model in foundation/src/field.cpp (7 ticks per tile, position
16*n/7, four frames of duration 2, loop 0..3, clock speed 16) and with the expected
pose sequence in foundation/tests/field_tests.cpp. Prints counts and booleans only.
"""
import argparse
from pathlib import Path
import re
import subprocess
import sys

from mobile_oracle_smoke import PIN

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True, help="directory with Scratchpads/")
    parser.add_argument("--chapters", nargs="*", default=["Chapter1", "Chapter3", "Chapter4", "Chapter5",
                                                          "ChapterGladiatorHall", "ChapterOnline"])
    parser.add_argument("--allow-unpinned", action="store_true")
    args = parser.parse_args()
    oracle = Path(args.oracle).resolve()
    revision = subprocess.run(["git", "-C", str(oracle), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    if not args.allow_unpinned and revision != PIN:
        raise SystemExit(f"FFOracle is at {revision}, expected {PIN}")
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    from ffd.mobile import anim as AN, field_chara as FC
    from ffd.mobile.tables import section

    tests = (ROOT / "foundation/tests/field_tests.cpp").read_text(encoding="utf-8")
    expected = [int(v) for v in re.search(r"expected\[14\]=\{([^}]*)\}", tests).group(1).replace(" ", "").split(",")]
    offsets = [int(v) for v in re.search(r"offset\[7\]=\{([^}]*)\}", tests).group(1).split(",")]
    failures = 0
    for chapter in args.chapters:
        boot = parse_sp(Path(args.mobile) / "Scratchpads" / f"{chapter}.sp")["boot_data.dat"]
        const = section(boot, 18)
        record = FC.parse_record(FC.anim_section(boot), 1)
        ticks_per_tile = const[52 + const[52] + 2]            # class_10: field_437[52 + speed class + 2], class 0x34 byte
        speed = const[73 + const[72]]                         # method_824(field_437[71 + word 11 + 2])
        checks = {"ticks_per_tile": ticks_per_tile == 7, "clock_speed": speed == 16,
                  "offsets": [16 * n // ticks_per_tile for n in range(1, 8)] == offsets}
        for d in range(4):
            seq = record.anims[5 + d]
            checks[f"anim{5 + d}_shape"] = (len(seq.frames) == 4 and (seq.loop_from, seq.loop_to) == (0, 3)
                                            and all(f.duration == 2 for f in seq.frames))
            checks[f"anim{5 + d}_poses"] = [1 + AN.frame_at(seq, n, speed) for n in range(1, 15)] == expected
        bad = [k for k, ok in checks.items() if not ok]
        failures += len(bad)
        print(f"{chapter}: {'agree' if not bad else 'MISMATCH ' + ','.join(bad)}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
