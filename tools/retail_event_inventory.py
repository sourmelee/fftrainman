"""Inventory Android gameplay and the installed Mobile chapter archives.

Use FFOracle's platform-specific decoders. Output only identities, locations,
opcodes, links and counts. Dispatch gaps are static candidates, not stops.
"""

import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
from oracle_checkout import oracle_root
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def commit(root):
    return subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()


def dispatch(file, function, selector, end):
    source = (ROOT / "src" / file).read_text(encoding="utf-8")
    body = source.split(function, 1)[1].split(end, 1)[0].split(selector, 1)[1]
    return {int(case, 0) for case in re.findall(r"\bcase\s+(0x[0-9a-fA-F]+|\d+)\s*:", body)}


def word(data, offset):
    return int.from_bytes(data[offset:offset + 2], "big", signed=True)


def field_links(blocks):
    """Keep direct field control edges and mark runtime-resolved operands."""
    links = []
    for i, op in enumerate(blocks):
        code = op[0] if op else -1
        if code in (0x3b, 0x3d, 0x3f):
            offset = {0x3b: 4, 0x3d: 24, 0x3f: 1}[code]
            links.append([i, "jump" if code == 0x3f else "branch", word(op, offset)])
        elif code == 0x40:
            links.append([i, "random", [word(op, 2 + 2*j) for j in range(max(1, op[1]))]])
        elif code == 0x3c:
            links.append([i, "choice", [word(op, 5 + 4*j) for j in range(op[2])]])
        elif code == 0x66:
            event, block = word(op, 3), word(op, 5)
            links.append([i, "call", None if op[2] & 1 else event, None if op[2] & 2 else block])
        elif code == 0x41:
            links.append([i, "map", None if op[1] & 1 else word(op, 2)])
        elif code == 0x50:
            links.append([i, "formation", None if op[1] else word(op, 2)])
    return links


def event_row(header, commands, offset, decoded, dispatch_codes=None):
    counts = Counter(op[0] for op in commands if op)
    source = header + b"".join(bytes([len(op)]) + op for op in commands)
    row = dict(id=word(header, 0), type=header[7], boot=header[8], offset=offset,
               identity=sha(source), blocks=len(commands), opcodes=dict(sorted(counts.items())),
               decoder_unlisted=sorted(counts.keys() - decoded.keys()))
    row["sites"] = []
    pc = offset + len(header) + 2
    for op in commands:
        row["sites"].append([pc + 1, op[0] if op else None])
        pc += len(op) + 1
    if dispatch_codes is not None:
        row["links"] = field_links(commands)
        row["missing_dispatch"] = [[i, pc, code] for i, (pc, code) in enumerate(row["sites"])
                                   if code is not None and code not in dispatch_codes]
        row["appearance_guards"] = [name for name, at in (("item", 28), ("timer", 34)) if header[at]]
    return row


def android_maps(read, names, result, dispatch_codes):
    from ffd.events.android import parse_android_event_pack
    from ffd.events.opcodes import EVENT_SCRIPT_OPCODES
    from ffd.maps.android import parse_android_map_engine
    from ffd.maps.mobile import parse_mpkh_index

    for name in sorted(names):
        match = re.fullmatch(r"mpkh(\d+)\.dat", name)
        if not match:
            continue
        bank = int(match[1])
        for pack, records in enumerate(parse_mpkh_index(read(name))):
            if not records:
                continue
            packed = read(f"mpk{bank}_{pack}.dat")
            for mid, offset, length in records:
                chunk = packed[offset:offset + length]
                parsed = parse_android_event_pack(chunk)
                if len(chunk) != length or parsed["parse_error"]:
                    result["issues"].append([bank, mid, parsed["parse_error"] or "short map chunk"])
                    continue
                at = parsed["edo"] + 5
                events = []
                for event in parsed["events"]:
                    ops = event["scripts"]
                    if len(ops) != word(chunk, at + 63):
                        result["issues"].append([bank, mid, "short event", event["event_id"]])
                    packet = at + 65
                    for op in ops:
                        if chunk[packet] != len(op):
                            result["issues"].append([bank, mid, "short packet", event["event_id"], packet])
                        packet += 1 + len(op)
                    events.append(event_row(event["header"], ops, at, EVENT_SCRIPT_OPCODES, dispatch_codes))
                    at += 65 + sum(1 + len(op) for op in ops)
                # The common event map can exist without a playable map header.
                header = parse_android_map_engine(chunk)
                encounter_ids = sorted({entry["set_id"] for entry in (header or {}).get("encount_areas", [])})
                result["maps"].append(dict(bank=bank, map=mid, pack=pack, identity=sha(chunk),
                                           encounter_sets=encounter_ids, events=events))


def mobile_maps(read, result):
    from ffd.mobile.events import MOBILE_EVENT_OPCODES, MOBILE_NOOP_OPCODES
    from ffd.mobile.maps import map_bytes, parse_map
    from ffd.mobile.tables import parse_pack_directory

    decoded = dict.fromkeys(MOBILE_NOOP_OPCODES) | MOBILE_EVENT_OPCODES
    boot = read("boot_data.dat")
    directory = parse_pack_directory(boot)
    packs = {"boot_data.dat": boot}
    for mid, (pack, offset, length) in sorted(directory.items()):
        if not length:
            continue
        name = f"mpk{pack}.dat"
        if name not in packs:
            packs[name] = read(name)
        chunk = map_bytes(packs, mid, directory)
        if chunk is None or len(chunk) != length:
            result["issues"].append([mid, "short map chunk"])
            continue
        try:
            parsed = parse_map(chunk)
        except (ValueError, IndexError) as error:
            result["issues"].append([mid, type(error).__name__, str(error)])
            continue
        at = parsed["npc_offset"] + 1
        events = []
        for npc in parsed["npcs"]:
            header, commands = npc["record"], npc["commands"]
            events.append(event_row(header, commands, at, decoded))
            at += 62 + sum(1 + len(op) for op in commands)
        if at > len(chunk):
            result["issues"].append([mid, "short event section"])
        result["maps"].append(dict(map=mid, pack=pack, identity=sha(chunk),
                                   trigger_count=len(parsed["triggers"]), events=events))


def battle_rows(read, result, dispatch_codes):
    from ffd.abilities.parser import parse_command_abilities_android, parse_magic_android
    from ffd.bsc.census import action_links, slot_map
    from ffd.bsc.container import parse_bsc
    from ffd.bsc.disasm import iter_reachable
    from ffd.formats.form_bin import parse_form_bin, parse_form_bin_android
    from ffd.mobile import bsc as mobile_bsc
    from ffd.mobile.tables import parse_table

    mobile = dispatch_codes is None
    bsc_data, boot, form_data = (read(name) for name in ("bsc.dat", "boot_data.dat", "form.bin"))
    result["battle_sources"] = {name: sha(data) for name, data in
                                (("bsc.dat", bsc_data), ("boot_data.dat", boot), ("form.bin", form_data))}
    bsc = mobile_bsc.parse(bsc_data) if mobile else parse_bsc(bsc_data)
    walk = mobile_bsc.iter_reachable if mobile else iter_reachable
    formations, monsters = defaultdict(list), defaultdict(list)
    if mobile:
        # The legacy decoder considers a zero pointer valid. Inventory only
        # defined table slots and leave enemy/script interpretation to Android.
        result["formation_slots_legacy"] = [r["id"] for r in parse_form_bin(form_data)
                                            if r["valid"] and word(form_data, r["id"] * 2)]
        magic_defs = [dict(id=i, body=r["_body"]) for i, r in enumerate(parse_table(boot, "magic"))]
        command_defs = [dict(id=i, body=r["_body"]) for i, r in enumerate(parse_table(boot, "commands"))]
        magic, commands = action_links(magic_defs, command_defs)
    else:
        magic_defs, command_defs = parse_magic_android(boot), parse_command_abilities_android(boot)
        magic, commands = action_links(magic_defs, command_defs)
        result["formations"] = []
        for bank, table in parse_form_bin_android(form_data).items():
            for fid, form in sorted(table.items()):
                script = form["battle_script"]
                ids = [enemy["enemy_id"] for enemy in form["enemies"]]
                result["formations"].append([bank, fid, script, ids])
                if script > 0:
                    formations[script].append([bank, fid])
                for mid in sorted(set(ids)):
                    monsters[mid].append([bank, fid])
    result["magic_ids"] = [r["id"] for r in magic_defs]
    result["command_ids"] = [r["id"] for r in command_defs]
    result["battle_banks"] = []
    for bank, table in bsc.records.items():
        slots = slot_map(bsc, bank)
        rows = []
        for rec in bsc.distinct_records(bank):
            entries = rec.entries()
            instructions = walk(bsc.data, entries.values(), rec.offset + 8, rec.end)
            owners = sorted(slots[rec.offset])
            counts = Counter(ins.name for ins in instructions.values())
            row = dict(id=rec.script_id, offset=rec.offset, identity=sha(bsc.data[rec.offset:rec.end]),
                       slots=owners, entries=entries, instructions=len(instructions),
                       opcodes=dict(sorted(counts.items())))
            if not mobile:
                row["missing_dispatch"] = [
                    [pc, ins.op, ins.name] for pc, ins in sorted(instructions.items())
                    if ins.op not in dispatch_codes and not ins.name.startswith("END_")
                ]
                if bank == 0:
                    row["formation_hooks"] = [[sid, formations[sid]] for sid in owners if sid in formations]
                    row["monster_placements"] = [[sid, monsters[sid]] for sid in owners if sid in monsters]
            if bank == 1:
                row["magic"] = [mid for sid in owners for mid, _ in magic.get(sid, [])]
                row["commands"] = [cid for sid in owners for cid, _ in commands.get(sid, [])]
            rows.append(row)
        result["battle_banks"].append(dict(bank=bank, slots=len(table),
                                          empty_slots=[i for i, rec in enumerate(table) if rec is None],
                                          records=rows))


def summarize(result):
    events = [event for m in result["maps"] for event in m["events"]]
    scripts = [record for bank in result["battle_banks"] for record in bank["records"]]
    return dict(maps=len(result["maps"]), field_events=len(events),
                field_events_with_commands=sum(e["blocks"] > 0 for e in events),
                field_blocks=sum(e["blocks"] for e in events),
                field_dispatch_candidates=dict(sorted(Counter(
                    site[-1] for e in events for site in e.get("missing_dispatch", [])).items())),
                field_appearance_candidates=dict(Counter(
                    guard for e in events for guard in e.get("appearance_guards", []))),
                bsc_slots=sum(bank["slots"] for bank in result["battle_banks"]),
                bsc_records=len(scripts), bsc_instructions=sum(r["instructions"] for r in scripts),
                battle_dispatch_candidates=dict(sorted(Counter(
                    site[1] for r in scripts for site in r.get("missing_dispatch", [])).items())),
                formations=len(result.get("formations", result.get("formation_slots_legacy", []))),
                issues=len(result["issues"]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workspace", type=Path, help="portable launcher-data folder")
    parser.add_argument("output", type=Path, help="new local JSON output file")
    parser.add_argument("--oracle", type=Path, default=oracle_root())
    parser.add_argument("--field-trace", action="append", type=Path, default=[],
                        help="optional headless FIELD BLOCK logs for this exact asset layout")
    args = parser.parse_args()
    sys.path.insert(0, str(args.oracle.resolve()))
    from ffd.containers.sp import parse_sp

    profile = json.loads((args.workspace / "active.json").read_bytes())
    assets = args.workspace / profile["android"]
    files = {path.name: path for path in assets.iterdir() if path.is_file()}
    identities = {}

    def read(name):
        data = files[name].read_bytes()
        identities[name] = sha(data)
        return data

    field_codes = dispatch("field_runtime.cpp", "FieldOutcome FieldMachine::step", "switch(opcode)",
                           "bool FieldMachine::tickWait")
    battle_codes = dispatch("battle_script.cpp", "Step ScriptMachine::step", "switch(op)", "return out;")
    android = dict(platform="Android", inputs=identities, maps=[], issues=[])
    android_maps(read, files, android, field_codes)
    battle_rows(read, android, battle_codes)
    android["totals"] = summarize(android)

    chapters = {}
    for name, source in sorted(profile["inputs"]["chapters"].items()):
        archive = Path(source["path"])
        if not archive.is_file() or sha(archive.read_bytes()) != source["sha256"]:
            chapters[name] = dict(platform="Mobile", issues=[["Archive missing or changed"]])
            continue
        chapter_files = parse_sp(archive)
        chapter = dict(platform="Mobile", identity=source["sha256"], maps=[], issues=[])
        mobile_maps(chapter_files.__getitem__, chapter)
        battle_rows(chapter_files.__getitem__, chapter, None)
        chapter["totals"] = summarize(chapter)
        chapters[name] = chapter

    # A block trace establishes a visit. Only an explicit checked endpoint can
    # establish the completed branch. Keep the provenance per run.
    traces = []
    if args.field_trace:
        common_map = word(read("field_constant.dat"), 0x8d)
        sites = {(m["bank"], m["map"], event["id"], block, pc)
                 for m in android["maps"] for event in m["events"]
                 for block, (pc, code) in enumerate(event["sites"]) if code is not None}
    for path in args.field_trace:
        raw = path.read_bytes()
        site = re.compile(r"FIELD BLOCK (\d+) (\d+) (-?\d+) (\d+) (\d+)")
        visits = sorted({tuple(map(int, match.groups())) for line in raw.decode("utf-8").splitlines()
                         if (match := site.fullmatch(line))})
        if not visits:
            raise ValueError(f"No field block trace in {path}")
        matched = []
        for bank, mid, event, block, pc in visits:
            for source in (mid, common_map):
                if (bank, source, event, block, pc) in sites:
                    matched.append([bank, mid, event, block, pc, source])
                    break
        traces.append(dict(log=str(path), sha256=sha(raw), visits=matched,
                           unmatched_locations=len(visits) - len(matched)))
    inventory = dict(schema=1, seraph=commit(ROOT), oracle=commit(args.oracle), android=android,
                     chapters=chapters, traces=traces)
    with args.output.open("x", encoding="utf-8", newline="\n") as out:
        json.dump(inventory, out, separators=(",", ":"))
        out.write("\n")
    for name, records in [("Android", android), *chapters.items()]:
        print(name, json.dumps(records.get("totals", records["issues"])))


if __name__ == "__main__":
    sys.dont_write_bytecode = True
    main()
