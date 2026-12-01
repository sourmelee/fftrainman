"""Compare bounded native dispatch with the pinned independent scheduler, never synthesize audio."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
from audit_mobile_audio import file_hash
from mobile_oracle_smoke import PIN
from mfi_dispatch_cases import reference_cases
from verify_mfi_events import HERE, build_reference

SCHEDULER_MANIFEST = HERE / "reference" / "mld-scheduler-source.json"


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
    melodies = {}
    for path in paths:
        for entry in parse_snd(parse_sp(path).get("snd.dat", b"")):
            if entry.fmt != "MFi": raise ValueError("unexpected audio format")
            melodies[hashlib.sha256(entry.data).hexdigest()] = entry.data
    if not melodies: raise ValueError("empty MFi corpus")
    samples = [(digest, melodies[digest]) for digest in sorted(melodies)]
    samples += list(reference_cases().items())
    reference_cmd, manifest = build_reference(ref_root, output / "reference-build", SCHEDULER_MANIFEST,
        "MfiDispatchReference.java", "mld.semantic.MfiDispatchReference")
    framed = b"".join(struct.pack(">I", len(data)) + data for _, data in samples)
    reference = subprocess.run(reference_cmd, input=framed, capture_output=True, timeout=45, check=True).stdout.splitlines()
    if len(reference) != len(samples): raise ValueError("reference omitted cases")
    mismatches = []; reasons = Counter(); corpus_reasons = Counter()
    corpus_events = synthetic_events = finite_rewinds = infinite_rewinds = 0
    for index, ((identity, data), line) in enumerate(zip(samples, reference)):
        expected = json.loads(line)
        process = subprocess.run([str(probe)], input=data, capture_output=True, timeout=15, check=True)
        actual = json.loads(process.stdout)
        if expected["infinite"]:
            # A bounded prefix is not a proof of a periodic semantic playback state.
            matches = (actual["reason"] == "infinite_preview_limit"
                and len(actual["events"]) <= len(expected["events"])
                and actual["events"] == expected["events"][:len(actual["events"])])
        else:
            matches = (actual["reason"] in ("complete", "zero_duration_loop")
                and actual["events"] == expected["events"]
                and actual["finite_rewinds"] == expected["finite_rewinds"])
        if not matches: mismatches.append(identity)
        reasons[actual["reason"]] += 1
        finite_rewinds += actual["finite_rewinds"]; infinite_rewinds += actual["infinite_rewinds"]
        if index < len(melodies):
            corpus_events += len(actual["events"]); corpus_reasons[actual["reason"]] += 1
        else: synthetic_events += len(actual["events"])
    report = {"contract": "doja/audio/bounded-dispatch-v1", "evidence": "M-ASSET",
        "asset_parser_revision": PIN, "reference_repository": manifest["repository"],
        "reference_commit": manifest["commit"], "scheduler_manifest_sha256": file_hash(SCHEDULER_MANIFEST),
        "native_probe_sha256": file_hash(probe), "source_scratchpads": before,
        "unique_mfi": len(melodies), "synthetic_cases": len(reference_cases()),
        "corpus_dispatches_compared": corpus_events, "synthetic_dispatches_compared": synthetic_events,
        "corpus_stop_reasons": dict(sorted(corpus_reasons.items())), "all_stop_reasons": dict(sorted(reasons.items())),
        "all_finite_rewinds": finite_rewinds, "all_infinite_preview_rewinds": infinite_rewinds,
        "mismatching_cases": mismatches, "infinite_policy": "one rewind; compare prefix, do not claim periodicity",
        "inputs_unchanged": all(file_hash(p) == before[p.name] for p in paths),
        "original_soundlib_executed": False, "tempo_to_elapsed_time": False,
        "gate_routing_integrated": False, "synthesis": False, "android_audio_enabled": False}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    if mismatches or not report["inputs_unchanged"]: raise SystemExit(1)


if __name__ == "__main__":
    main()
