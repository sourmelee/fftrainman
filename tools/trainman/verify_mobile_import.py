"""Compare native container metadata/checksums with pinned FFOracle and Python ZIP."""
import argparse
import hashlib
import io
import json
import struct
import subprocess
import sys
import zipfile
import zlib
from pathlib import Path
from mobile_oracle_smoke import PIN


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
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    from ffd.containers.sp import parse_sp
    paths = [mobile / "Final_Fantasy_Legends.jar", mobile / "Final_Fantasy_Legends.jam"]
    paths += sorted((mobile / "Scratchpads").glob("*.sp"))
    def hashes():
        return {p.relative_to(mobile).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
    before = hashes()
    def native(*options):
        run = subprocess.run([str(probe), *map(str, options)], capture_output=True, text=True, timeout=30, check=True)
        return json.loads(run.stdout)
    jar = native("--zip", paths[0])
    reference_jar = []
    with zipfile.ZipFile(paths[0]) as archive:
        for item in archive.infolist():
            data = archive.read(item)
            reference_jar.append((item.filename, len(data), zlib.crc32(data)))
    mismatch = []
    if [(r["name"], r["decoded_size"], r["crc32"]) for r in jar] != reference_jar:
        mismatch.append("jar_metadata_or_crc")
    corpus = native("--inputs", *paths)
    chapters = []
    checked = 0
    for path, observed in zip(paths[2:], corpus["scratchpads"]):
        raw = path.read_bytes()
        directory_bytes, directory_size, flags = struct.unpack_from(">IIB", raw, 16868)
        index = raw[16877:16877 + directory_bytes]
        if flags & 1:
            with zipfile.ZipFile(io.BytesIO(index)) as archive:
                index = archive.read(archive.namelist()[0])
        if len(index) != directory_size:
            raise ValueError("reference directory length mismatch")
        count = struct.unpack_from(">H", index)[0]
        declarations = [struct.unpack_from(">IIIB", index, 2 + i * 13) for i in range(count)]
        reference = parse_sp(path)
        actual = observed["container"]["resources"]
        if [r["name"] for r in actual] != list(reference) or len(actual) != count:
            mismatch.append(path.name + ":resource_names_or_count")
            continue
        valid = 0
        invalid = []
        trimmed = 0
        for item, (name, data), (_, _, declared, encoded) in zip(actual, reference.items(), declarations):
            expected_valid = True
            if encoded & 1:
                # FFOracle preserves invalid ZIP blobs as raw bytes. Do not copy
                # that recovery fallback into the strict native runtime importer.
                if data.startswith(b"PK") and not zipfile.is_zipfile(io.BytesIO(data)):
                    expected_valid = False
            else:
                trimmed += len(data) != declared
                data = data[:declared]
            if not expected_valid:
                invalid.append(name)
                if item["valid"] or item["decoded_size"] != 0:
                    mismatch.append(path.name + ":invalid_resource_accepted")
                continue
            expected = (True, declared, len(data), zlib.crc32(data))
            got = (item["valid"], item["declared_size"], item["decoded_size"], item["crc32"])
            if got != expected:
                mismatch.append(path.name + ":resource_metadata_or_crc")
            checked += 1
            valid += 1
        if observed["container"]["app_data_version"] != raw[70] or observed["container"]["sync_flag"] != raw[75]:
            mismatch.append(path.name + ":header_metadata")
        chapters.append({"scratchpad": path.name, "entries": count, "valid_resources": valid,
                         "invalid_resources": invalid, "raw_padding_exclusions": trimmed})
    if len(corpus["scratchpads"]) != len(paths[2:]):
        mismatch.append("missing_chapters")
    expected_invalid = [("ChapterOnline.sp", ["snd.dat"])]
    if [(c["scratchpad"], c["invalid_resources"]) for c in chapters if c["invalid_resources"]] != expected_invalid:
        mismatch.append("unexpected_recovery_gaps")
    if corpus["resources_valid"]:
        mismatch.append("partial_corpus_incorrectly_marked_valid")
    report = {"contract": "doja/import/container-v1", "evidence": "M-ASSET", "oracle_revision": PIN,
              "inputs": before, "native_probe_sha256": hashlib.sha256(probe.read_bytes()).hexdigest(),
              "jar_entries_checked": len(reference_jar), "classes": corpus["classes"],
              "scratchpads": chapters, "valid_resource_checksums_compared": checked,
              "mismatches": mismatch, "inputs_unchanged": before == hashes(),
              "comparison": "name, declared/decoded lengths and CRC32; not byte-for-byte proof",
              "original_execution": False, "resource_upconversion": False}
    output.mkdir(parents=True, exist_ok=True)
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    # Detailed names/checksums stay local; only reviewed aggregate report is tracked.
    (output / "native.json").write_text(json.dumps(corpus, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))
    if mismatch or not report["inputs_unchanged"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
