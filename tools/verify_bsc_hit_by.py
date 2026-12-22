"""Project original Android hit-history checks and verify the actor ID read."""

import argparse
import hashlib
import struct
import sys
from pathlib import Path
from oracle_checkout import oracle_root

ARM_SHA256 = "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e"

# Selected slot, active byte, kind, signed ID, command, effect, relative jump.
CASES = (
    (5, 1, 0, 12, 12, 303, 12),
    (5, 1, 0, 12, 2, 12, 12),
    (5, 1, 0, -1, -1, 0, 12),
    (5, 1, 1, 303, 2, 303, 12),
    (5, 1, 1, 303, 3, 303, 12),
    (5, 1, 1, 303, 303, 301, 12),
    (5, 1, 1, -32768, 8, -32768, 12),
    (5, 1, 1, -1, 8, 65535, 12),
    (5, 1, 2, 303, 2, 303, 12),
    (5, 1, 2, 303, 1, 303, 12),
    (5, 1, 2, 303, 2, 301, 12),
    (5, 1, 2, -1, 2, -1, 12),
    (5, 1, 3, 303, 303, 303, 12),
    (5, 1, 255, 303, 303, 303, 12),
    (-1, 0, 0, 0, 0, 0, 12),
    (13, 0, 1, 0, 0, 0, 12),
    (0, 0, 0, 12, 12, 303, 12),
    (12, 0, 2, 303, 2, 303, 12),
    (5, 1, 1, 0, 0, 0, 12),
    (12, 1, 1, 32767, -1, 32767, 12),
    # Bank 0, record 216, original instruction at PC 25802.
    (5, 1, 1, 95, 1, -1, 5),
    (5, 1, 1, 95, 6, 95, 5),
)


def verify_actor_ids(oracle, start):
    from ffd.battle.actor import Battle, Btlact, Member
    from ffd.battle.bsc_exec import get_value

    # Selection, side, actor ID, optional signed member ID.
    cases = (
        (0, 0, 4, 94),
        (0, 0, 4, -1),
        (0, 0, 4, None),
        (5, 1, 400, -1),
        (5, 2, -50, None),
        (-1, 0, 4, None),
        (13, 0, 4, None),
    )
    # CALC var[0] = selected actor parameter 56, then yield.
    code = b"\0" * start + bytes.fromhex("08030000000000020000003852")
    for slot, side, actor_id, member_id in cases:
        actors = ((slot, side, actor_id),) if 0 <= slot < 13 else ()
        oracle.reset(code, start, actors=actors, selected=slot)
        model = Battle()
        model.frames[0] = {"sel": slot}
        if actors:
            actor = Btlact()
            actor.put(0x14, side)
            actor.put(0x10, actor_id)
            if member_id is None:
                oracle.w64(oracle.actor(slot) + 8, 0)
            else:
                oracle.uc.mem_write(oracle.MEM + slot * 0x800 + 0x30, bytes((member_id & 255,)))
                actor.member = Member()
                actor.member.b[0x30] = member_id & 255
            model.actors[slot] = actor
        oracle.run()
        if oracle.r32(oracle.BC + 0x87CC, signed=True) != get_value(model, 2, 56):
            raise ValueError(f"Actor ID mismatch for {slot, side, actor_id, member_id}")
        if any("Rand" in name for name, *_ in oracle.calls):
            raise ValueError("Actor ID read unexpectedly drew RNG")
    print(f"Original ARM and FFOracle agree on all {len(cases)} actor ID cases")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--oracle", type=Path, default=oracle_root())
    cli.add_argument("--so", type=Path)
    cli.add_argument("--out", type=Path, required=True)
    args = cli.parse_args()
    sys.path.insert(0, str(args.oracle.resolve() / "tools"))
    from bsc_oracle import DEFAULT_SO, START, Oracle
    from ffd.battle.actor import Battle, Btlact
    from ffd.battle.bsc_exec import _if

    binary = args.so or Path(DEFAULT_SO)
    if hashlib.sha256(binary.read_bytes()).hexdigest() != ARM_SHA256:
        raise ValueError("Unexpected original Android ARM library")
    oracle = Oracle(str(binary))
    rows = [f"# Original Android ARM {ARM_SHA256}", "# selected active kind id command effect rel next_relative"]
    for case in CASES:
        selected, active, kind, ident, command, effect, rel = case
        code = b"\0" * START + bytes((9, 3, kind)) + struct.pack(">hh", ident, rel) + b"\x52" * 32
        oracle.reset(code, START, selected=selected)
        model = Battle()
        model.frames[0] = {"sel": selected}
        if 0 <= selected < 13:
            address = oracle.actor(selected)
            oracle.uc.mem_write(address, bytes((active,)))
            oracle.w32(address + 0x4F8, command)
            oracle.w32(address + 0x4FC, effect)
            actor = Btlact()
            actor.put(0, active, "u8")
            actor.put(0x4F8, command)
            actor.put(0x4FC, effect)
            model.actors[selected] = actor
        observed = oracle.run()
        # The following 0x52 yields and stores its own next PC.
        relative_pc = observed["pc"] - START - 1
        if observed["top"] != 0 or observed["selected"] != selected or relative_pc not in (7, 5 + rel):
            raise ValueError(f"Original ARM branch mismatch for {case}: {observed}")
        if _if(model, code, START) != START + relative_pc:
            raise ValueError(f"FFOracle branch mismatch for {case}")
        if any("Rand" in name for name, *_ in oracle.calls):
            raise ValueError(f"Unexpected RNG use for {case}")
        if 0 <= selected < 13:
            history = (oracle.r32(address + 0x4F8, signed=True), oracle.r32(address + 0x4FC, signed=True))
            if history != (command, effect):
                raise ValueError(f"Hit history mutated for {case}")
        rows.append(" ".join(map(str, (*case, relative_pc))))
    args.out.write_text("\n".join(rows) + "\n", encoding="ascii", newline="\n")
    print(f"Original ARM and FFOracle agree on all {len(CASES)} BSC hit-history cases")
    verify_actor_ids(oracle, START)


if __name__ == "__main__":
    main()
