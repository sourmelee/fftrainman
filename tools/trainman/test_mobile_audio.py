"""Synthetic sound-bank, MFi boundary, coverage and OBB read-only tests."""
import json
import os
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from audit_mobile_audio import audio_fingerprints, coverage, read_obb_sound, sound_slots

PROBE = os.environ.get("TRAINMAN_AUDIO_PROBE")


def mfi(version=b"0500", tracks=(b"\x00\x00",), extra=b""):
    info = b"vers" + struct.pack(">H", len(version)) + version + extra
    body = struct.pack(">HBBB", 3 + len(info), 1, 1, len(tracks)) + info
    for data in tracks:
        body += b"trac" + struct.pack(">I", len(data)) + data
    return b"melo" + struct.pack(">I", len(body)) + body


def snd(banks):
    output = bytearray(16)
    for bank, slots in enumerate(banks):
        struct.pack_into(">I", output, bank * 4, len(output))
        offset = 2 + 4 * (len(slots) + 1)
        offsets = [offset]
        for data in slots:
            offset += len(data)
            offsets.append(offset)
        output += struct.pack(">H", len(slots)) + struct.pack(f">{len(offsets)}I", *offsets) + b"".join(slots)
    return bytes(output)


class AudioAuditTests(unittest.TestCase):
    def test_exact_hash_does_not_imply_same_slot_or_completeness(self):
        source = [{"bank": 0, "slot": 3, "sha256": "known"}, {"bank": 2, "slot": 1, "sha256": "missing"}]
        target = [{"bank": 0, "slot": 4, "sha256": "known"}]
        result = coverage(source, target)
        self.assertEqual((result["same_slot_exact"], result["exact_any_slot"]), (0, 1))
        self.assertEqual(result["missing_unique_hashes"], ["missing"])

    def test_sound_index_preserves_empty_slots(self):
        counts, slots = sound_slots(snd([[b"", mfi(), b""], [], [mfi(b"0301")]]))
        self.assertEqual(counts, [3, 0, 1])
        self.assertEqual([(r["bank"], r["slot"]) for r in slots], [(0, 1), (2, 0)])

    def test_metadata_only_difference_is_not_a_missing_event_stream(self):
        plain = audio_fingerprints(mfi())
        titled = audio_fingerprints(mfi(extra=b"titl\x00\x04test"))
        changed = audio_fingerprints(mfi(tracks=(b"different",)))
        self.assertEqual(plain, titled)
        self.assertNotEqual(plain["events_sha256"], changed["events_sha256"])

    def test_obb_member_read_and_bounds(self):
        # A synthetic two-chunk XOR container, not copied from a game archive.
        payload = snd([[mfi()], [], []])
        name = b"raw/obb/snd.dat"
        strings = bytes([len(name)]) + name + b"\x00"
        fat = b"FFDL" + struct.pack("<IIII", 16, 44, 44 + len(strings), 1)
        fat += struct.pack("<IIIIII", 0, len(payload), len(payload), 1, 0, 0) + strings
        start = 24
        raw = bytearray(b"FFDL" + struct.pack("<IIIII", 0, 2, start, start + len(fat), start + len(fat) + len(payload)) + fat + payload)
        raw[4:] = bytes(b ^ 0x14 for b in raw[4:])
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "test.obb"
            path.write_bytes(raw)
            self.assertEqual(read_obb_sound(path), payload)
            self.assertEqual(path.read_bytes(), raw)
            path.write_bytes(raw[:-1])
            with self.assertRaises(ValueError):
                read_obb_sound(path)


@unittest.skipUnless(PROBE, "set TRAINMAN_AUDIO_PROBE for native audio regressions")
class NativeAudioTests(unittest.TestCase):
    def inspect(self, data, accepted=True):
        run = subprocess.run([PROBE, "--stdin"], input=data, capture_output=True, timeout=10)
        self.assertEqual(run.returncode, 0 if accepted else 1, run.stderr)
        if accepted:
            return json.loads(run.stdout)
        self.assertFalse(run.stdout)

    def test_versions_tracks_and_empty_slots(self):
        for version in (b"0301", b"0400", b"0500"):
            result = self.inspect(snd([[b"", mfi(version, (b"a", b"bc")), b""], [], [mfi()]]))
            slots = result["banks"][0]
            self.assertEqual([r["size"] == 0 for r in slots], [True, False, True])
            self.assertEqual(slots[1]["track_sizes"], [1, 2])
            self.assertEqual(slots[1]["version"], int.from_bytes(version, "big"))
            self.assertFalse(result["playback_implemented"])

    def test_bank_bounds_order_and_limits(self):
        original = snd([[mfi()], [], []])
        for at, value in ((0, 0), (4, 0xffffffff), (8, 12), (16 + 2, 0), (16 + 6, 0xffffffff)):
            changed = bytearray(original)
            struct.pack_into(">I", changed, at, value)
            self.inspect(changed, False)
        changed = bytearray(original); struct.pack_into(">H", changed, 16, 65535)
        self.inspect(changed, False)
        self.inspect(b"x" * (4 * 1024 * 1024 + 1), False)

    def test_mfi_truncation_at_every_byte(self):
        original = mfi()
        for end in range(1, len(original)):
            self.inspect(snd([[original[:end]], [], []]), False)

    def test_mfi_header_track_and_version_errors(self):
        original = mfi()
        cases = [mfi(b"9999"), mfi(extra=b"vers\x00\x040500"), mfi(tracks=()), mfi(extra=b"x")]
        for at, fmt, value in ((4, ">I", 0xffffffff), (8, ">H", 2), (8, ">H", 65535), (12, ">B", 3)):
            changed = bytearray(original); struct.pack_into(fmt, changed, at, value); cases.append(changed)
        changed = bytearray(original)
        at = 10 + struct.unpack_from(">H", original, 8)[0]
        changed[at:at + 4] = b"adat"; cases.append(changed)
        for data in cases:
            self.inspect(snd([[data], [], []]), False)


if __name__ == "__main__":
    unittest.main()
