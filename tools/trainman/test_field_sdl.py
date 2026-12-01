"""Asset-free integration tests for the actual SDL field executable."""
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
import zlib

APP = os.environ.get("TRAINMAN_FIELD_APP")


def fixture(events=False):
    body = bytearray(struct.pack("<IIII", 3, 3, 1, 1)) + bytes([15] * 9)
    def surface(w, h, color=0):
        body.extend(struct.pack("<II", w, h))
        body.extend(struct.pack("<I", color) * (w * h))
    surface(48, 48, 0xFF123456)
    surface(48, 48)
    surface(160, 192)
    for height in [24, 84, 56, 56]:
        surface(240, height)
    body.extend(struct.pack("<III", 1, 2, 1))  # one blocking object
    surface(32, 48)
    if events:
        condition = (bytes([0x3d, 0, 0, 1]) + struct.pack(">hhi", 0, 1, 9)
                     + bytes([0, 2]) + struct.pack(">hhihh", 0, 0, 0, 0, 4))
        program = [condition, bytes([0, 0, 7, 0, 0, 0x50, 0]),
                   bytes([4, 0, 0, 1, 0, 9, 0, 1]), bytes([0x57])]
        body.extend(struct.pack("<II", 1, len(program)))
        for command in program:
            body.extend(struct.pack("<I", len(command))); body.extend(command)
        body.extend(struct.pack("<IIII", 1, 0, 7, 2))
        surface(240, 56, 0xFFAA1122)
        surface(240, 56, 0xFF22AA11)
    return (b"FTFIELD2" if events else b"FTFIELD1") + struct.pack("<I", zlib.crc32(body)) + body


@unittest.skipUnless(APP, "set TRAINMAN_FIELD_APP to the SDL field executable")
class FieldSDL(unittest.TestCase):
    def run_app(self, bundle, replay=""):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = Path(self.tmp.name)
        scene, capture, report = [root / name for name in ["scene.ftf", "frame.bmp", "session.json"]]
        scene.write_bytes(bundle)
        result = subprocess.run([APP, "--scene", str(scene), "--smoke", "--replay", replay,
                                 "--capture", str(capture), "--report", str(report)],
                                env={**os.environ, "SDL_VIDEODRIVER": "dummy"},
                                capture_output=True, text=True, timeout=20)
        return result, capture, report

    def test_renderer_and_collision_replay(self):
        result, capture, report = self.run_app(fixture(), "RULD")
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual((state["x"], state["y"], state["steps"], state["blocked_attempts"]), (0, 1, 3, 1))
        self.assertFalse(state["mobile_behavior_verified"])
        self.assertFalse(state["audio"])
        pixels = capture.read_bytes()
        self.assertEqual(pixels[:2], b"BM")
        w, h = struct.unpack_from("<ii", pixels, 18)
        self.assertEqual((w, abs(h)), (480, 640))
        # A known lower-plane pixel survives the SDL texture upload and capture.
        bits = struct.unpack_from("<H", pixels, 28)[0]
        self.assertIn(bits, (24, 32))
        pitch = ((w * bits + 31) // 32) * 4
        row = abs(h) - 1 - 80 if h > 0 else 80
        offset = struct.unpack_from("<I", pixels, 10)[0] + row * pitch + 16 * (bits // 8)
        self.assertEqual(pixels[offset:offset+3], b"\x56\x34\x12")

    def test_damaged_bundle_stops_before_window(self):
        damaged = bytearray(fixture())
        damaged[-1] ^= 1
        result, capture, report = self.run_app(damaged)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("invalid_field_bundle", result.stderr)
        self.assertFalse(capture.exists())
        self.assertFalse(report.exists())

    def test_message_pages_pause_and_flag_after_acknowledgment(self):
        for replay, page, flag, opened in [("RIL", 0, 0, True), ("RII", 1, 0, True),
                                           ("RIII", 0, 512, False), ("RIIII", 0, 512, False)]:
            with self.subTest(replay=replay):
                result, _, report = self.run_app(fixture(events=True), replay)
                self.assertEqual(result.returncode, 0, result.stderr)
                state = json.loads(report.read_text())
                self.assertEqual((state["x"], state["y"], state["steps"]), (1, 1, 0))
                self.assertEqual(state["message_page"], page)
                self.assertEqual(state["session_flags"][1][0], flag)
                self.assertEqual(state["message_open"], opened)


if __name__ == "__main__":
    unittest.main()
