"""Verify frozen SetAppFlags inputs in the Android binary and project the words."""

import argparse
import hashlib
import json
import sys
from pathlib import Path
from oracle_checkout import oracle_root

SOURCE = "aa99b35a7db6dbf58bd8cf0077a6282c2fb7a79b60df53a5b133ce3a2a0e5227"
ARM = "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e"
WORD = "0x3447c"


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--oracle", type=Path, default=oracle_root())
    cli.add_argument("--so", type=Path)
    cli.add_argument("--out", type=Path, required=True)
    args = cli.parse_args()
    sys.path.insert(0, str(args.oracle.resolve() / "tools"))
    from field_oracle import DEFAULT_SO, FieldOracle, vm_arm, vm_model

    inputs = (args.oracle / "tests/fixtures/field_vmop_vectors.json").read_bytes()
    binary = args.so or Path(DEFAULT_SO)
    if hashlib.sha256(inputs).hexdigest() != SOURCE or hashlib.sha256(binary.read_bytes()).hexdigest() != ARM:
        raise ValueError("Unexpected field VM vectors or Android binary")
    oracle = FieldOracle(str(binary))
    lines = [f"# FFOracle field_vmop_vectors.json {SOURCE}", f"# Original Android ARM {ARM}"]
    for row in json.loads(inputs)["vectors"]:
        state = row["state"]
        if not state["op"].startswith("70"):
            continue
        native = vm_arm(oracle, state)
        expected = row["expect"]["ret"]["gcx"][WORD]
        if native["ret"]["gcx"][WORD] != expected or vm_model(state)["ret"]["gcx"][WORD] != expected:
            raise ValueError(f"App-flag mismatch for {state['op']}")
        lines.append(f"{state['op']} {state['gcx'][WORD]:08x} {expected:08x}")
    args.out.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    print(f"Verified {len(lines) - 2} SetAppFlags cases on original ARM")


if __name__ == "__main__":
    main()
