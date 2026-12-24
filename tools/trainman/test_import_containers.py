"""Synthetic parser regressions; no retail files or Java required."""
import io
import json
import os
import random
import struct
import subprocess
import tempfile
import unittest
import warnings
import zipfile
import zlib
from pathlib import Path

PROBE = os.environ.get("TRAINMAN_IMPORT_PROBE")
APP = os.environ.get("TRAINMAN_APP")


def archive(entries, method=zipfile.ZIP_DEFLATED):
    output = io.BytesIO()
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", UserWarning)
        with zipfile.ZipFile(output, "w", compression=method) as container:
            for name, payload in entries:
                container.writestr(name, payload)
    return output.getvalue()


def wrapped_deflate(payload, compressed):
    original = archive([("sample.dat", payload)], zipfile.ZIP_STORED)
    start = 30 + len("sample.dat")
    result = bytearray(original[:start] + compressed + original[start + len(payload):])
    central = start + len(compressed)
    struct.pack_into("<H", result, 8, 8)
    struct.pack_into("<I", result, 18, len(compressed))
    struct.pack_into("<H", result, central + 10, 8)
    struct.pack_into("<I", result, central + 20, len(compressed))
    struct.pack_into("<I", result, len(result) - 6, central)
    return result


def scratchpad(compressed_directory=True, corrupt_resource=False):
    names = [b"sample.dat", b"last.dat"]
    payload = b"synthetic-container-check" * 40
    stored = archive([("0", payload)])
    if corrupt_resource:
        stored = b"not-a-zip" + stored[9:]
    index = struct.pack(">H", 2)
    offset = 2 + 2 * 13
    index += struct.pack(">IIIB", offset, 0, len(payload), 1)
    index += struct.pack(">IIIB", offset + len(names[0]), len(stored), 3, 0)
    index += b"".join(names) + b"\x00"
    encoded = archive([("0", index)]) if compressed_directory else index
    result = bytearray(800064)
    result[70], result[75] = 8, 1
    struct.pack_into(">IIB", result, 16868, len(encoded), len(index), int(compressed_directory))
    start = 16877
    result[start:start + len(encoded)] = encoded
    start += len(encoded)
    result[start:start + len(stored)] = stored
    result[start + len(stored):start + len(stored) + 3] = b"xyz"
    return result, payload


@unittest.skipUnless(PROBE, "set TRAINMAN_IMPORT_PROBE to run native container regressions")
class ImportContainerTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)

    def inspect(self, data, mode="--zip", accepted=True):
        path = self.root / "input.bin"
        path.write_bytes(data)
        run = subprocess.run([PROBE, mode, str(path)], capture_output=True, text=True, timeout=10)
        self.assertEqual(run.returncode, 0 if accepted else 1, run.stderr)
        self.assertEqual(path.read_bytes(), data, "reader changed input")
        if accepted:
            return json.loads(run.stdout)

    def test_stored_fixed_dynamic_empty_and_multiple_blocks(self):
        generator = random.Random(20261130)
        for size in (0, 1, 25, 1000, 70000):
            payload = bytes(generator.randrange(256) for _ in range(size))
            for method in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
                result = self.inspect(archive([("sample.dat", payload)], method))[0]
                self.assertEqual((result["decoded_size"], result["crc32"]), (size, zlib.crc32(payload)))
        # Repetition exercises backreferences, including distance-one overlap.
        for payload in (b"a" * 90000, b"abcdefghijklmnop" * 10000, bytes(range(256)) * 1000):
            result = self.inspect(archive([("sample.dat", payload)]))[0]
            self.assertEqual(result["crc32"], zlib.crc32(payload))

    def test_truncation_at_every_byte(self):
        data = archive([("sample.dat", b"synthetic-check")])
        for end in range(len(data)):
            with self.subTest(end=end):
                self.inspect(data[:end], accepted=False)

    def test_names_and_duplicates(self):
        for name in ("../bad", "/bad", "a/../bad", "C:bad", "./bad", "a//bad"):
            with self.subTest(name=name):
                self.inspect(archive([(name, b"x")]), accepted=False)
        self.inspect(archive([("same.dat", b"x"), ("same.dat", b"y")]), accepted=False)
        # zipfile normalizes backslashes on Windows; mutate both header names
        # after generation so the native reader actually receives a backslash.
        self.inspect(archive([("a/bad", b"x")]).replace(b"a/bad", b"a\\bad"), accepted=False)

    def test_deflate_against_independent_zlib_strategies(self):
        generator = random.Random(20261130)
        for strategy in (zlib.Z_DEFAULT_STRATEGY, zlib.Z_FIXED, zlib.Z_HUFFMAN_ONLY, zlib.Z_RLE):
            for size in (0, 5, 600, 50000):
                payload = bytes(generator.randrange(12) for _ in range(size))
                compressor = zlib.compressobj(6, zlib.DEFLATED, -15, strategy=strategy)
                encoded = compressor.compress(payload) + compressor.flush()
                result = self.inspect(wrapped_deflate(payload, encoded))[0]
                self.assertEqual((result["decoded_size"], result["crc32"]), (size, zlib.crc32(payload)))
        compressor = zlib.compressobj(0, zlib.DEFLATED, -15)
        payload = b"z" * 90000
        encoded = compressor.compress(payload) + compressor.flush()
        self.assertEqual(self.inspect(wrapped_deflate(payload, encoded))[0]["crc32"], zlib.crc32(payload))

    def test_invalid_deflate_and_archive_budgets(self):
        payload = b"synthetic-repeated-data" * 100
        compressor = zlib.compressobj(wbits=-15)
        encoded = compressor.compress(payload) + compressor.flush()
        for invalid in (b"\x07", encoded[:-1], encoded + b"\x00", b"\x01\x01\x00\x00\x00x"):
            self.inspect(wrapped_deflate(payload, invalid), accepted=False)
        self.inspect(archive([(f"{i}.dat", b"x") for i in range(513)]), accepted=False)
        self.inspect(archive([(f"{i}.dat", b"x" * (4 * 1024 * 1024)) for i in range(5)]), accepted=False)

    def test_crc_metadata_flags_and_oversize_rejection(self):
        original = archive([("sample.dat", b"synthetic-check")], zipfile.ZIP_STORED)
        central = original.index(b"PK\x01\x02")
        mutations = []
        for offset in (30 + len("sample.dat"), 14, central + 16, 6, central + 8):
            changed = bytearray(original); changed[offset] ^= 1; mutations.append(changed)
        changed = bytearray(original)
        struct.pack_into("<I", changed, len(changed) - 6, 0xffffffff); mutations.append(changed)
        changed = bytearray(original)
        struct.pack_into("<H", changed, len(changed) - 12, 65535); mutations.append(changed)
        changed = bytearray(original)
        for offset in (22, central + 24):
            struct.pack_into("<I", changed, offset, 4 * 1024 * 1024 + 1)
        mutations.append(changed)
        for changed in mutations:
            self.inspect(changed, accepted=False)

    def test_scratchpad_raw_and_compressed_directory_padding(self):
        for compressed in (True, False):
            data, payload = scratchpad(compressed)
            result = self.inspect(data, "--sp")
            self.assertEqual((result["app_data_version"], result["sync_flag"]), (8, 1))
            self.assertEqual([r["decoded_size"] for r in result["resources"]], [len(payload), 3])
            self.assertEqual([r["crc32"] for r in result["resources"]], [zlib.crc32(payload), zlib.crc32(b"xyz")])

    def test_scratchpad_corruption_isolated(self):
        data, _ = scratchpad(corrupt_resource=True)
        result = self.inspect(data, "--sp")["resources"]
        self.assertFalse(result[0]["valid"])
        self.assertEqual(result[0]["decoded_size"], 0)
        self.assertTrue(result[1]["valid"])
        self.assertEqual(result[1]["decoded_size"], 3)

    def test_scratchpad_invalid_index_and_profile(self):
        original, _ = scratchpad(False)
        for offset in (16868, 16872, 16877 + 2, 16877 + 6, 16877 + 10):
            changed = bytearray(original)
            struct.pack_into(">I", changed, offset, 0xffffffff)
            self.inspect(changed, "--sp", accepted=False)
        self.inspect(original[:-1], "--sp", accepted=False)
        self.inspect(original[:-1], "--sp", accepted=False)
        self.inspect(original + bytes(4096), "--sp")                      # a rebuilt chapter may be larger
        self.inspect(original.ljust(64 + (4 << 20) + 1, b"\0"), "--sp", accepted=False)

    def test_explicit_jar_jam_profile_and_unicode_path(self):
        root = self.root / "入力"; root.mkdir()
        jar = root / "sample.jar"; jam = root / "sample.jam"; sp = root / "sample.sp"
        jar.write_bytes(archive([("FFL.class", b"\xca\xfe\xba\xbe\x00\x00\x00\x2e")]))
        descriptor = f"AppVer=1.7.0\nAppClass=FFL\nAppParam=008 0\nAppSize={jar.stat().st_size}\nSPsize=800000\nDrawArea=240x320\n"
        jam.write_text(descriptor, encoding="ascii"); sp.write_bytes(scratchpad()[0])
        def run():
            return subprocess.run([PROBE, "--inputs", str(jar), str(jam), str(sp)], capture_output=True, text=True, timeout=10)
        self.assertEqual(run().returncode, 0)
        for invalid in (descriptor + "AppSize=1\n", descriptor.replace("1.7.0", "9.9.9"),
                        descriptor.replace("AppSize=", "AppSize=-"), descriptor + "\x00"):
            jam.write_text(invalid, encoding="ascii")
            self.assertEqual(run().returncode, 1)

    @unittest.skipUnless(APP, "set TRAINMAN_APP for native importer interface test")
    def test_application_importer_interface(self):
        jar = self.root / "test.jar"; jam = self.root / "test.jam"
        pads = self.root / "pads"; pads.mkdir()
        jar.write_bytes(archive([("FFL.class", b"\xca\xfe\xba\xbe\x00\x00\x00\x2e")]))
        jam.write_text(f"AppVer=1.7.0\nAppClass=FFL\nAppParam=008 0\nAppSize={jar.stat().st_size}\nSPsize=800000\nDrawArea=240x320\n", encoding="ascii")
        pad = pads / "sample.sp"
        def run():
            return subprocess.run([APP, "--inspect-mobile", str(jar), str(jam), str(pads)], capture_output=True, text=True, timeout=10)
        pad.write_bytes(scratchpad()[0])
        self.assertEqual(run().returncode, 0)
        pad.write_bytes(scratchpad(corrupt_resource=True)[0])
        self.assertEqual(run().returncode, 1)
        pad.unlink()
        self.assertEqual(run().returncode, 1)


if __name__ == "__main__":
    unittest.main()
