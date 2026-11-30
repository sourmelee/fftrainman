"""Read-only exact-hash coverage audit of Mobile snd.dat versus Android OBB MFi banks."""
import argparse
import hashlib
import json
import struct
import subprocess
import sys
import zlib
from pathlib import Path
from mobile_oracle_smoke import PIN

XOR = bytes(value ^ 0x14 for value in range(256))


def file_hash(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def read_obb_sound(path):
    """Read only the FAT and selected payload; no unpacking to disk or full OBB load."""
    path = Path(path)
    size = path.stat().st_size
    with path.open("rb") as source:
        def read(at, count):
            if at < 4 or count > 8 * 1024 * 1024 or at > size or count > size - at:
                raise ValueError("OBB range/size limit")
            source.seek(at)
            data = source.read(count)
            if len(data) != count:
                raise ValueError("OBB truncated")
            return data.translate(XOR)
        chunks = struct.unpack("<I", read(8, 4))[0]
        if not 1 <= chunks <= 4096:
            raise ValueError("OBB chunk count")
        offsets = struct.unpack(f"<{chunks + 1}I", read(12, (chunks + 1) * 4))
        if offsets[0] < 12 + (chunks + 1) * 4 or offsets[-1] > size or any(a > b for a, b in zip(offsets, offsets[1:])):
            raise ValueError("OBB chunk bounds/order")
        fat = read(offsets[0], offsets[1] - offsets[0])
        if len(fat) < 20 or fat[:4] != b"FFDL":
            raise ValueError("OBB FAT header")
        info, strings_end, count = struct.unpack_from("<III", fat, 8)
        if not 1 <= count <= 100000 or info != 20 + count * 24 or not info <= strings_end <= len(fat):
            raise ValueError("OBB FAT bounds")
        candidates = []
        for index in range(count):
            name, compressed, expanded, chunk, offset, high = struct.unpack_from("<IIIIII", fat, 20 + 24 * index)
            start = info + name
            if start >= strings_end:
                raise ValueError("OBB name offset")
            length = fat[start]
            if start + 1 + length >= strings_end or fat[start + 1 + length] != 0:
                raise ValueError("OBB name bounds")
            filename = fat[start + 1:start + 1 + length].decode("utf-8")
            if filename.replace("\\", "/").split("/")[-1] != "snd.dat":
                continue
            if not 1 <= chunk < chunks or high or compressed != expanded or compressed > 4 * 1024 * 1024:
                raise ValueError("OBB sound entry unsupported")
            if offset > offsets[chunk + 1] - offsets[chunk] or compressed > offsets[chunk + 1] - offsets[chunk] - offset:
                raise ValueError("OBB sound entry bounds")
            candidates.append(read(offsets[chunk] + offset, compressed))
        if len(candidates) != 1:
            raise ValueError("expected exactly one OBB snd.dat member")
        return candidates[0]


def sound_slots(data):
    if len(data) < 12:
        raise ValueError("sound bank header truncated")
    banks = struct.unpack_from(">III", data)
    if banks[0] < 12 or not all(a < b for a, b in zip(banks, banks[1:])) or banks[-1] + 2 > len(data):
        raise ValueError("sound bank offsets invalid")
    slots, counts = [], []
    for bank, base in enumerate(banks):
        end = banks[bank + 1] if bank < 2 else len(data)
        count = struct.unpack_from(">H", data, base)[0]
        if count > 4096 or 2 + (count + 1) * 4 > end - base:
            raise ValueError("sound bank table bounds")
        offsets = struct.unpack_from(f">{count + 1}I", data, base + 2)
        if offsets[0] < 2 + (count + 1) * 4 or offsets[-1] > end - base or any(a > b for a, b in zip(offsets, offsets[1:])):
            raise ValueError("sound slot offsets invalid")
        counts.append(count)
        for slot, (start, stop) in enumerate(zip(offsets, offsets[1:])):
            blob = data[base + start:base + stop]
            if blob:
                if blob[:4] != b"melo" or len(blob) < 13 or int.from_bytes(blob[4:8], "big") != len(blob) - 8:
                    raise ValueError("non-MFi or malformed melody")
                slots.append({"bank": bank, "slot": slot, "sha256": hashlib.sha256(blob).hexdigest(),
                              "bytes": len(blob), "layout": mfi_layout(blob), **audio_fingerprints(blob)})
    return counts, slots


def mfi_layout(data):
    end = 10 + int.from_bytes(data[8:10], "big")
    if not 13 <= end <= len(data) or data[10:12] != b"\x01\x01":
        raise ValueError("unsupported MFi header")
    at, info_count, version = 13, 0, None
    while at < end:
        if end - at < 6:
            raise ValueError("MFi info header truncated")
        length = int.from_bytes(data[at + 4:at + 6], "big")
        if length > end - at - 6:
            raise ValueError("MFi info bounds")
        if data[at:at + 4] == b"vers":
            version = data[at + 6:at + 6 + length]
        info_count += 1
        at += 6 + length
    tracks = []
    while at < len(data):
        if len(data) - at < 8 or data[at:at + 4] != b"trac":
            raise ValueError("MFi track header")
        length = int.from_bytes(data[at + 4:at + 8], "big")
        if length > len(data) - at - 8:
            raise ValueError("MFi track bounds")
        tracks.append(length)
        at += 8 + length
    if len(tracks) != data[12] or version not in (b"0301", b"0400", b"0500"):
        raise ValueError("MFi track count/version")
    return {"header_chunks": info_count, "track_sizes": tracks, "version": int.from_bytes(version, "big")}


def verify_native(probe, data, counts, slots):
    result = subprocess.run([str(probe), "--stdin"], input=data, capture_output=True, timeout=20, check=True)
    observed = json.loads(result.stdout)
    expected = [[{"size": 0, "crc32": 0, "version": 0, "header_chunks": 0, "track_sizes": []}
                 for _ in range(count)] for count in counts]
    banks = struct.unpack_from(">III", data)
    for item in slots:
        base = banks[item["bank"]]
        start, stop = struct.unpack_from(">II", data, base + 2 + item["slot"] * 4)
        expected[item["bank"]][item["slot"]] = {"size": stop - start,
            "crc32": zlib.crc32(data[base + start:base + stop]), **item["layout"]}
    if observed["banks"] != expected or observed["playback_implemented"]:
        raise ValueError("native sound layout/checksum mismatch")
    return len(slots)


def audio_fingerprints(data):
    # Secondary diagnostics only: identical event bytes do not prove acoustic
    # equivalence when version/note/instrument metadata or synthesis differs.
    end = 10 + int.from_bytes(data[8:10], "big")
    at, headers = 13, []
    while at < end:
        length = int.from_bytes(data[at + 4:at + 6], "big")
        if data[at:at + 4] not in (b"titl", b"date", b"copy", b"auth"):
            headers.append(data[at:at + 6 + length])
        at += 6 + length
    events = []
    while at < len(data):
        length = int.from_bytes(data[at + 4:at + 8], "big")
        events.append(data[at + 4:at + 8 + length])
        at += 8 + length
    framed = b"".join(events)
    return {"events_sha256": hashlib.sha256(framed).hexdigest(),
            "nontext_sha256": hashlib.sha256(data[10:13] + b"".join(sorted(headers)) + framed).hexdigest()}


def coverage(mobile, android):
    by_id = {(r["bank"], r["slot"]): r["sha256"] for r in android}
    hashes = {r["sha256"] for r in android}
    return {"nonempty": len(mobile),
            "same_slot_exact": sum(by_id.get((r["bank"], r["slot"])) == r["sha256"] for r in mobile),
            "exact_any_slot": sum(r["sha256"] in hashes for r in mobile),
            "missing_unique_hashes": sorted({r["sha256"] for r in mobile} - hashes)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--obb", nargs="+", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--probe")
    args = parser.parse_args()
    oracle, mobile, output = (Path(p).resolve() for p in (args.oracle, args.mobile, args.output))
    obbs = [Path(p).resolve() for p in args.obb]
    if any(output == p or p in output.parents for p in [oracle, mobile, *obbs]):
        parser.error("output must be outside read-only inputs")
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    sources = obbs + sorted((mobile / "Scratchpads").glob("*.sp"))
    before = {str(p): file_hash(p) for p in sources}
    android_sources = []
    reference_slots = None
    native_checks = 0
    probe = Path(args.probe).resolve() if args.probe else None
    for obb in obbs:
        data = read_obb_sound(obb)
        counts, slots = sound_slots(data)
        if probe:
            native_checks += verify_native(probe, data, counts, slots)
        android_sources.append({"file": obb.relative_to(mobile.parent).as_posix(), "obb_sha256": before[str(obb)],
            "sound_sha256": hashlib.sha256(data).hexdigest(), "bank_slot_counts": counts,
            "nonempty": len(slots), "mfi_only": True})
        if reference_slots is None:
            reference_slots = slots
        elif slots != reference_slots:
            raise ValueError("different Android audio sets require separate comparison")
    chapters, union, mobile_events, mobile_nontext = [], set(), set(), set()
    for path in sources[len(obbs):]:
        data = parse_sp(path).get("snd.dat", b"")
        try:
            counts, slots = sound_slots(data)
        except ValueError:
            chapters.append({"scratchpad": path.name, "sha256": before[str(path)], "readable_sound_bank": False})
            continue
        row = {"scratchpad": path.name, "sha256": before[str(path)], "readable_sound_bank": True,
               "bank_slot_counts": counts, **coverage(slots, reference_slots)}
        row["mfi_versions"] = {version: sum(r["layout"]["version"] == int.from_bytes(version.encode(), "big") for r in slots)
                              for version in ("0301", "0400", "0500")}
        if probe:
            native_checks += verify_native(probe, data, counts, slots)
        chapters.append(row)
        union.update(r["sha256"] for r in slots)
        mobile_events.update(r["events_sha256"] for r in slots)
        mobile_nontext.update(r["nontext_sha256"] for r in slots)
    android_hashes = {r["sha256"] for r in reference_slots}
    missing = sorted(union - android_hashes)
    report = {"contract": "doja/audio/android-coverage-v1", "oracle_revision": PIN,
              "android_sources": android_sources, "mobile_chapters": chapters,
              "mobile_unique_mfi": len(union), "android_unique_mfi": len(android_hashes),
              "known_mobile_unique_present": len(union & android_hashes), "known_mobile_unique_missing": len(missing),
              "known_mobile_event_streams_missing": len(mobile_events - {r["events_sha256"] for r in reference_slots}),
              "known_mobile_nontext_variants_missing": len(mobile_nontext - {r["nontext_sha256"] for r in reference_slots}),
              "covers_known_recovered_mobile_set": bool(union) and not missing,
              "complete_original_mobile_audio_set": False,
              "completeness_limit": "Unrecovered episodes and damaged Online bank prevent exhaustive original-set proof",
              "android_restoration_enabled": False,
              "native_melody_layout_checks": native_checks,
              "native_probe_sha256": file_hash(probe) if probe else None,
              "inputs_unchanged": all(file_hash(p) == before[str(p)] for p in sources)}
    output.mkdir(parents=True, exist_ok=True)
    (output / "coverage.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    if not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
