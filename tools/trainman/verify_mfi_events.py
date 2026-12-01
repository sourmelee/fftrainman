"""Compare native first-pass MFi event timelines with a hash-pinned independent parser."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
from mobile_oracle_smoke import PIN
from audit_mobile_audio import file_hash

HERE = Path(__file__).resolve().parent
MANIFEST = HERE / "reference" / "mld-parser-source.json"


def build_reference(root, output, extra_manifest=None, adapter="MfiReferenceProbe.java",
                    main_class="trainman.reference.MfiReferenceProbe"):
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    sources = []
    files = dict(manifest["files"])
    if extra_manifest:
        extra = json.loads(extra_manifest.read_text(encoding="utf-8"))
        if extra["commit"] != manifest["commit"]:
            raise ValueError("reference revisions differ")
        files.update(extra["files"])
    for path, digest in files.items():
        source = root / path
        if not source.is_file() or file_hash(source) != digest:
            raise ValueError("reference identity mismatch; run prepare_mfi_reference.py")
        if path.endswith(".java"):
            sources.append(source)
    java, javac = shutil.which("java"), shutil.which("javac")
    if not java or not javac:
        raise RuntimeError("JDK required for independent parser comparison")
    output.mkdir(parents=True, exist_ok=True)
    subprocess.run([javac, "--release", "11", "-encoding", "UTF-8", "-d", str(output),
                    *map(str, sources), str(HERE / "reference" / adapter)],
                   check=True, capture_output=True, text=True, timeout=45)
    return [java, "-Xmx256m", "-cp", str(output), main_class], manifest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True)
    parser.add_argument("--mobile", required=True)
    parser.add_argument("--probe", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--reference-source", default=str(HERE.parents[1] / "local" / "mfi-reference"))
    args = parser.parse_args()
    oracle, mobile, probe, output, ref_root = (Path(p).resolve() for p in
        (args.oracle, args.mobile, args.probe, args.output, args.reference_source))
    if any(output == p or p in output.parents for p in (oracle, mobile, ref_root)):
        parser.error("output must be outside read-only source directories")
    def git(*options):
        return subprocess.check_output(["git", "-C", str(oracle), *options], text=True).strip()
    if git("rev-parse", "HEAD") != PIN or git("status", "--porcelain", "--untracked-files=no"):
        parser.error("expected clean pinned FFOracle checkout")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    from ffd.music.parser import parse_snd
    paths = sorted((mobile / "Scratchpads").glob("*.sp"))
    before = {p.name: file_hash(p) for p in paths}
    unique = {}
    skipped = []
    for path in paths:
        entries = parse_snd(parse_sp(path).get("snd.dat", b""))
        if not entries:
            skipped.append(path.name)
        for entry in entries:
            if entry.fmt != "MFi":
                raise ValueError("unexpected sound format")
            unique[hashlib.sha256(entry.data).hexdigest()] = entry.data
    if not unique:
        raise ValueError("empty MFi corpus")
    ordered = sorted(unique)
    reference_cmd, manifest = build_reference(ref_root, output / "reference-build")
    framed = b"".join(struct.pack(">I", len(unique[key])) + unique[key] for key in ordered)
    reference = subprocess.run(reference_cmd, input=framed, capture_output=True, timeout=45, check=True).stdout.splitlines()
    if len(reference) != len(ordered):
        raise ValueError("reference omitted melodies")
    kinds = Counter(); commands = Counter(); loops = Counter()
    tracks = events = trailing = max_tick = 0
    mismatches = []
    for key, line in zip(ordered, reference):
        run = subprocess.run([str(probe)], input=unique[key], capture_output=True, timeout=15, check=True)
        native, expected = json.loads(run.stdout), json.loads(line)
        if native != expected:
            mismatches.append(key)
        for track in native["tracks"]:
            tracks += 1; events += len(track["events"]); trailing += track["trailing_bytes"]
            for event in track["events"]:
                max_tick = max(max_tick, event[1]); kinds[str(event[2])] += 1
                if event[2] == 1:
                    commands[f"{event[4]:02x}"] += 1
                    if event[4] == 0xdd:
                        operation = event[5] & 3
                        loops[str(operation)] += 1
    report = {"contract": "doja/audio/mfi-event-framing-v1", "evidence": "M-ASSET",
              "asset_parser_revision": PIN, "input_scratchpads": before,
              "reference_repository": manifest["repository"], "reference_commit": manifest["commit"],
              "reference_source_manifest_sha256": file_hash(MANIFEST),
              "native_probe_sha256": file_hash(probe), "unique_mfi": len(ordered),
              "corpus_hash_schedule_sha256": hashlib.sha256(json.dumps(ordered).encode()).hexdigest(),
              "tracks": tracks, "events": events, "event_kind_counts": dict(sorted(kinds.items())),
              "system_command_counts": dict(sorted(commands.items())), "loop_operation_counts": dict(sorted(loops.items())),
              "trailing_bytes_after_terminal_command": trailing, "maximum_first_pass_raw_tick": max_tick,
              "mismatching_melodies": mismatches, "skipped_unreadable_banks": skipped,
              "inputs_unchanged": all(file_hash(p) == before[p.name] for p in paths),
              "comparison": "every event's delta, raw tick, kind, fields, opaque-body length/CRC and track boundaries",
              "original_soundlib_executed": False, "loop_execution": False, "synthesis": False,
              "android_audio_enabled": False}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    if mismatches or not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
