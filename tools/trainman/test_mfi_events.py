"""Synthetic event framing/tick regressions; no game files or external parser required."""
import json
import os
import struct
import subprocess
import unittest
import zlib
from test_mobile_audio import mfi

PROBE = os.environ.get("TRAINMAN_MFI_EVENT_PROBE")


def container(events, note=0, exst=0, more_tracks=()):
    info = b"note\x00\x02" + struct.pack(">H", note) + b"exst\x00\x02" + struct.pack(">H", exst)
    return mfi(tracks=(events, *more_tracks), extra=info)


@unittest.skipUnless(PROBE, "set TRAINMAN_MFI_EVENT_PROBE for native event regressions")
class MfiEventTests(unittest.TestCase):
    def decode(self, data, accepted=True):
        run = subprocess.run([PROBE], input=data, capture_output=True, timeout=15)
        self.assertEqual(run.returncode, 0 if accepted else 1, run.stderr)
        if accepted:
            result = json.loads(run.stdout)
            self.assertFalse(result["loop_execution"])
            return result["tracks"]
        self.assertFalse(run.stdout)

    def test_note_fields_and_signed_bytes(self):
        stream = b"".join(bytes([voice, (voice << 6) | 62, 255]) for voice in range(4))
        track = self.decode(container(stream))[0]
        self.assertEqual(track["used_bytes"], 12)
        self.assertEqual([e[1] for e in track["events"]], [0, 1, 3, 6])
        for voice, event in enumerate(track["events"]):
            self.assertEqual(event[6:11], [voice, 62, 255, 63, 0])
        event = self.decode(container(bytes([0, 1, 2, 0xab, 0xff]), note=2))[0]["events"][0]
        self.assertEqual(event[6:11], [0, 1, 2, 42, 3])

    def test_all_special_envelopes(self):
        for status in (0x3f, 0x7f, 0xbf, 0xff):
            for command in (0x01, 0x80, 0xf1, 0xff):
                if status == 0xff and command == 0x80:
                    encoded = bytes([0, status, command, 7]); expected_kind = 1
                    payload = b""
                else:
                    payload = b"abc" if command < 0x80 or command >= 0xf0 else b"a"
                    encoded = bytes([0, status, command])
                    if command >= 0xf0: encoded += struct.pack(">H", len(payload))
                    encoded += payload
                    expected_kind = 2 if status == 0x7f else 4 if status == 0xff and command == 0xff else 3
                event = self.decode(container(encoded, exst=2))[0]["events"][0]
                self.assertEqual(event[2:5], [expected_kind, status, command])
                self.assertEqual(event[11:], [len(payload), zlib.crc32(payload)])

    def test_extended_delta_is_one_event_only(self):
        stream = bytes([5,255,220,1, 2,0,3, 0,1,4, 0,255,223,0])
        events = self.decode(container(stream))[0]["events"]
        self.assertEqual([e[0] for e in events], [5,258,0,0])
        self.assertEqual([e[1] for e in events], [5,263,263,263])

    def test_terminal_command_and_trailing_bytes(self):
        track = self.decode(container(bytes([0,255,223,99, 255,255])))[0]
        self.assertEqual((track["used_bytes"], track["trailing_bytes"]), (4,2))
        self.assertEqual(len(track["events"]), 1)
        self.assertEqual(self.decode(container(b""))[0]["events"], [])

    def test_loop_markers_are_not_expanded(self):
        stream = bytes([0,255,221,0, 3,0,2, 4,255,221,1])
        events = self.decode(container(stream))[0]["events"]
        self.assertEqual(len(events), 3)
        self.assertEqual([e[1] for e in events], [0,3,7])
        self.assertEqual(events[-1][4:6], [221,1])

    def test_event_truncations_and_dangling_prefix(self):
        fixtures = [(bytes([0,1,2,3,4]), 2, 0), (bytes([0,127,1,4,5,6]), 0, 2),
                    (bytes([0,255,255,0,3,1,2,3]), 0, 0)]
        for encoded, note, exst in fixtures:
            for end in range(1, len(encoded)):
                self.decode(container(encoded[:end], note, exst), False)
        self.decode(container(bytes([0,255,220,0])), False)
        self.decode(container(bytes([0,1,2]), note=65535), False)
        malformed = mfi(tracks=(b"",), extra=b"note\x00\x01\x00")
        self.decode(malformed, False)

    def test_global_event_budget(self):
        track = bytes([0,0,0]) * 33000
        self.decode(container(track, more_tracks=(track,)), False)

    def test_raw_ticks_do_not_overflow_signed_32_bits(self):
        stream = bytes([255,255,220,255, 255,0,1]) * 32768
        events = self.decode(container(stream))[0]["events"]
        self.assertEqual(len(events), 65536)
        self.assertEqual(events[-1][1], 65790 * 32768)
        self.assertGreater(events[-1][1], (1 << 31) - 1)


if __name__ == "__main__":
    unittest.main()
