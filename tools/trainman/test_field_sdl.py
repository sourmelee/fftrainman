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


def menu_fixture():
    body = bytearray()
    def word(*values):
        body.extend(struct.pack("<" + "I" * len(values), *values))
    def text(value):
        data = value.encode("utf-8"); word(len(data)); body.extend(data)
    def surface(w, h):
        word(w, h); body.extend(bytes(w * h * 4))
    word(51)
    for _ in range(51):
        text("Menu"); text("English")
    for i in range(10):
        word(160, 10 + i * 18)
    text("Test area"); word(0, 2)
    for i in range(2):
        word(i); text("Actor " + str(i)); text("Job")
        word(5, 100, 20, 42); word(100, 20, *range(1, 12)); word(1, 0, 0, 0, 0); surface(32, 48)
    word(12)
    for i in range(1, 13):
        word(i, 3); text("Item " + str(i)); text("Synthetic item description")
    word(12); word(*range(1, 13))
    word(1, ord("?"), 6); surface(1024, 16)
    return b"FTMENU01" + struct.pack("<I", zlib.crc32(body)) + body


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
    def run_app(self, bundle, replay="", menu=None):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = Path(self.tmp.name)
        scene, capture, report = [root / name for name in ["scene.ftf", "frame.bmp", "session.json"]]
        scene.write_bytes(bundle)
        menu_args = []
        if menu is not None:
            menu_path = root / "menu.ftm"
            menu_path.write_bytes(menu_fixture() if menu is True else menu)
            menu_args = ["--menu", str(menu_path)]
        result = subprocess.run([APP, "--scene", str(scene), *menu_args, "--smoke", "--replay", replay,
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

    def test_menu_status_selection_and_pause(self):
        result, capture, report = self.run_app(fixture(), "MDDDIDIR", menu=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual((state["menu_screen"], state["menu_member"], state["menu_page"]), (6, 1, 1))
        self.assertEqual((state["x"], state["y"], state["steps"]), (1, 1, 0))
        pixels = capture.read_bytes()
        w, h = struct.unpack_from("<ii", pixels, 18)
        bits = struct.unpack_from("<H", pixels, 28)[0]
        pitch = ((w * bits + 31) // 32) * 4
        row = abs(h) - 1 - 400 if h > 0 else 400
        offset = struct.unpack_from("<I", pixels, 10)[0] + row * pitch + 200 * (bits // 8)
        self.assertNotEqual(pixels[offset:offset+3], b"\x00\x00\x00")  # actual menu covers the field

    def test_disabled_menu_command_and_resume(self):
        result, _, report = self.run_app(fixture(), "MUIBL", menu=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual((state["menu_screen"], state["menu_command"]), (0, 1))
        self.assertEqual((state["x"], state["steps"]), (0, 1))

    def test_menu_inventory_pages_and_details(self):
        result, _, report = self.run_app(fixture(), "MIRIL", menu=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual((state["menu_screen"], state["menu_item"]), (4, 8))

    def test_menu_settings_change_language_scale_and_help(self):
        result, capture, report = self.run_app(fixture(), "MDDDDDIIDIDI", menu=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual((state["menu_screen"], state["menu_language"], state["menu_scale"]), (7, 1, 3))
        self.assertFalse(state["field_help"])
        self.assertEqual(struct.unpack_from("<ii", capture.read_bytes(), 18), (720, 960))

    def test_menu_cannot_interrupt_dialogue(self):
        result, _, report = self.run_app(fixture(events=True), "RIM", menu=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual(state["menu_screen"], 0)
        self.assertTrue(state["message_open"])

    def test_menu_equipment_slot_and_member_navigation(self):
        result, _, report = self.run_app(fixture(), "MDDIDIUR", menu=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        state = json.loads(report.read_text())
        self.assertEqual((state["menu_screen"], state["menu_member"], state["menu_equipment_slot"]), (5, 0, 4))

    def test_menu_fullscreen_then_window_size(self):
        for replay, fullscreen, scale in [("MDDDDDIDDDI", True, 2), ("MDDDDDIDDDIUUR", False, 3)]:
            with self.subTest(replay=replay):
                result, _, report = self.run_app(fixture(), replay, menu=True)
                self.assertEqual(result.returncode, 0, result.stderr)
                state = json.loads(report.read_text())
                self.assertEqual(state["menu_fullscreen"], fullscreen)
                self.assertEqual(state["menu_scale"], scale)

    def test_damaged_menu_stops_before_window(self):
        damaged = bytearray(menu_fixture()); damaged[-1] ^= 1
        result, capture, report = self.run_app(fixture(), "M", menu=damaged)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("invalid_menu_bundle", result.stderr)
        self.assertFalse(capture.exists())
        self.assertFalse(report.exists())


if __name__ == "__main__":
    unittest.main()
