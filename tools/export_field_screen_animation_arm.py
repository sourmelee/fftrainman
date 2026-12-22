"""Export Map 209 controller fingerprints after comparing original ARM and FFOracle."""

import argparse
import hashlib
import struct
import sys
from pathlib import Path
from oracle_checkout import oracle_root


SOURCE_HASHES = (
    "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e",
    "334662ec415dd07dfc2d8e6010c680f25f38a868898cc4828d5512f468e73d6c",
    "0b9dbcf49dc76934e35f9f3efcf2fc574c70f51473488ab79e2ec143298ce388",
)


def fingerprint(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return value


def map_effect(assets, parse_index, parse_events):
    for file_index, entries in enumerate(parse_index((assets / "mpkh4.dat").read_bytes())):
        for map_id, offset, size in entries:
            if map_id != 209:
                continue
            raw = (assets / f"mpk4_{file_index}.dat").read_bytes()[offset:offset + size]
            event = next(event for event in parse_events(raw, int.from_bytes(raw[:4], "big")) if event.id == 0)
            packet = event.scripts[55]
            assert len(packet) == 17 and packet[:3] == bytes((0x25, 6, 53))
            return packet
    raise ValueError("Map 209 is missing from story bank 4")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--oracle", type=Path, default=oracle_root())
    cli.add_argument("--assets", type=Path, default=Path("../Android/proper_obb"))
    cli.add_argument("--so", type=Path)
    cli.add_argument("--out", type=Path, required=True)
    args = cli.parse_args()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(args.oracle.resolve() / "tools"))
    import effect_oracle as oracle
    from ffd.effects import keyframe, lifecycle
    from ffd.field.map_load import parse_map_events
    from ffd.maps.mobile import parse_mpkh_index

    so = args.so or Path(oracle.DEFAULT_SO)
    sources = (so, args.assets / "btlefc_sp.dat", args.assets / "btlanm_sp.dat")
    binary, effects, animations = tuple(path.read_bytes() for path in sources)
    for path, data, expected in zip(sources, (binary, effects, animations), SOURCE_HASHES):
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError(f"Original input differs from the pinned copy: {path}")
    arm = oracle.EffectOracle(so)
    program = [map_effect(args.assets, parse_mpkh_index, parse_map_events),
               bytes((0x32, 0, 98)), bytes((0x26, 1)), bytes((0x57,))]
    pools = (32, 256, 1024)
    view = {"cam": (320.0, 192.0)}
    scene = oracle.Scene(arm, program, effects, animations, pools=pools, lang=1, view=view)
    reference = lifecycle.FieldEffects(
        lifecycle.RawEffectArchive(effects), obj_pool=pools[0], efc_pool=pools[1], anm_pool=pools[2],
        lang=1, anime=lifecycle.RawAnimeArchive(animations), view=view,
        sine=keyframe.SineTable.from_so(binary))
    script = lifecycle.Script(reference, program)
    graphics, matrix = arm.alloc(0x800), arm.alloc(0x40)
    arm.write(matrix, struct.pack("<16f", *(float(i % 5 == 0) for i in range(16))))

    rows = ["SERAPH_FIELD_SCREEN_ANIMATION_ARM_V1"]
    animation_calls = 0
    for tick in range(103):
        scene.frame()
        lifecycle.frame(reference, [script], tick)
        assert not arm.null_faults(), (tick, arm.null_faults())
        assert scene.snapshot() == oracle.model_snapshot(reference, script), tick
        keys = scene.kps()
        assert keys == [[bytes(key.b).hex() for key in ctrl.kps] for ctrl in reference.efc_list], tick
        assert bool(keys) == (tick < 98), tick
        if not keys:
            continue
        native = arm.r64(scene.A + 0x17438)
        layers = arm.r64(native + 0x100)
        arm.anm_layer = {ptr: i for i in range(arm.r32(native + 0x54))
                         if (ptr := arm.r64(layers + 0x20 * i + 8))}
        arm.ops, arm.G = [], graphics
        arm.call("_ZN10MtxEfcCtrl4DrawER13MtxGraphics3DP8matrix44", native, graphics, matrix)
        ops, arm.ops = arm.ops, None
        ctrl = reference.efc_list[0]
        draw = keyframe.DrawCtrl(bound={i: ctrl.anm[i] is not None for i in range(ctrl.layers)})
        assert ops == keyframe.draw_ops(ctrl.data, ctrl.kps, draw), tick
        draw_bytes = bytearray()
        for name, *values in ops:
            draw_bytes.extend(name.encode("ascii") + b"\0")
            draw_bytes.append(len(values))
            for value in values:
                draw_bytes.extend(struct.pack("<d", value or 0.0))
        anm = sum(op[0] == "anm" for op in ops)
        rect = sum(op[0] == "rect_fill" for op in ops)
        animation_calls += anm
        rows.append(f"{tick + 1} {fingerprint(bytes.fromhex(''.join(keys[0]))):016x} "
                    f"{fingerprint(draw_bytes):016x} {anm} {rect}")

    # Map 1000 leaves the same effect held when battle takes the field away.
    arm.native += ("BattleClass17ReleaseEffectWork",)
    held = oracle.Scene(arm, program, effects, animations, pools=pools, lang=1, view=view)
    held.frame()
    before = held.snapshot()
    assert len(before["records"]) == len(before["ctrls"]) == 1
    assert len(before["anm_used"]) == 3 and len(before["obj_used"]) == 2
    arm.call("_ZN10FieldClass13ReleaseEffectEv", held.F)
    assert not arm.null_faults(), arm.null_faults()
    after = held.snapshot()
    for key in ("records", "ctrls", "anm_used", "obj_used"):
        assert not after[key], (key, after[key])
    for key, count in zip(("obj_free", "efc_free", "anm_free"), pools):
        assert sorted(after[key]) == list(range(count)), key
    assert after["textures"] == before["textures"]
    args.out.write_text("\n".join(rows) + "\n", encoding="ascii", newline="\n")
    print(f"103 ticks agreed, {len(rows) - 1} active, {animation_calls} animation draws")
    print("Original field teardown released the held screen controller and its pool owners")


if __name__ == "__main__":
    main()
