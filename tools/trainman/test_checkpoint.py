"""Asset-free checks of checkpoint persistence through the FFTrainman CLI."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
import zlib

APP = os.environ.get("TRAINMAN_APP")


def checkpoint(identity, payload, version=1):
    content = identity + payload
    header = struct.pack("<IIII", version, len(identity), len(payload), zlib.crc32(content))
    return b"FTCPOINT" + header + content


@unittest.skipUnless(APP, "set TRAINMAN_APP to the built executable")
class Checkpoint(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.directory = Path(work.name)
        self.path = self.directory / "survey check.ftc"

    def run_demo(self, keys, path=None):
        return subprocess.run(
            [APP, "--checkpoint-demo", str(path or self.path)],
            text=True, input=keys, capture_output=True, timeout=10,
        )

    def test_save_reload_replace_and_resume(self):
        first = self.run_demo("d\nd\nd\nd\nk\ns\nl\nq\n")
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertIn("Checkpoint saved.", first.stdout)
        self.assertIn("Readings 1/3   Position (4, 1)", first.stdout)
        restored = first.stdout.split("Checkpoint restored.\n", 1)[1]
        self.assertIn("Readings 1/3   Position (4, 0)", restored)
        before = self.path.read_bytes()

        second = self.run_demo("s\ns\na\na\nk\nq\n")
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertTrue(second.stdout.startswith("Checkpoint restored."))
        self.assertIn("Readings 2/3   Position (2, 2)", second.stdout)
        self.assertNotEqual(self.path.read_bytes(), before)
        self.assertEqual(list(self.directory.iterdir()), [self.path])

        third = self.run_demo("q\n")
        self.assertEqual(third.returncode, 0, third.stderr)
        self.assertIn("Readings 2/3   Position (2, 2)", third.stdout)

    def test_bad_checkpoint_is_preserved(self):
        valid = checkpoint(b"weather-station.v1", b"\0\0")
        cases = {
            "checksum": (valid[:-1] + b"\x01", "checksum"),
            "truncation": (valid[:-1], "length"),
            "trailing bytes": (valid + b"a", "length"),
            "wrong scenario": (checkpoint(b"other.v1", b"\0\0"), "another scenario"),
            "future version": (checkpoint(b"weather-station.v1", b"\0\0", version=2), "version"),
            "invalid position": (checkpoint(b"weather-station.v1", b"\x19\0"), "survey state"),
            "unrecorded sensor": (checkpoint(b"weather-station.v1", b"\x04\0"), "survey state"),
            "completed away from base": (checkpoint(b"weather-station.v1", b"\x04\x07\x01"), "survey state"),
            "completed without readings": (checkpoint(b"weather-station.v1", b"\x00\x06\x01"), "survey state"),
            "unrecognized mission flag": (checkpoint(b"weather-station.v1", b"\x00\x07\x02"), "survey state"),
        }
        for case, (payload, diagnostic) in cases.items():
            with self.subTest(case=case):
                self.path.write_bytes(payload)
                result = self.run_demo("k\nq\n")
                self.assertEqual(result.returncode, 1)
                self.assertIn(diagnostic, result.stderr)
                self.assertEqual(self.path.read_bytes(), payload)

    def test_existing_survey_can_complete_and_resume(self):
        legacy = checkpoint(b"weather-station.v1", b"\x14\x07")
        self.path.write_bytes(legacy)
        away = self.run_demo("t\nq\n")
        self.assertIn("Return to base (B)", away.stdout)
        self.assertNotIn("Readings transmitted.", away.stdout)
        self.assertEqual(self.path.read_bytes(), legacy)

        result = self.run_demo("w\nw\nw\nw\nt\nq\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Press T to transmit", result.stdout)
        self.assertIn("Readings transmitted. Checkpoint saved.", result.stdout)
        self.assertEqual(self.path.read_bytes(), checkpoint(b"weather-station.v1", b"\x00\x07\x01"))

        resumed = self.run_demo("d\nn\nl\nq\n")
        self.assertEqual(resumed.returncode, 0, resumed.stderr)
        self.assertTrue(resumed.stdout.startswith("Checkpoint restored."))
        self.assertNotIn("Position (1, 0)", resumed.stdout)
        self.assertIn("Readings 0/3   Position (0, 0)", resumed.stdout)
        self.assertEqual(resumed.stdout.count("Mission complete."), 3)

    def test_transmission_failure_keeps_mission_ready(self):
        missing = self.directory / "missing" / "survey.ftc"
        route = ["d"] * 4 + ["s"] * 2 + ["a"] * 2 + ["s"] * 2 + ["a"] * 2 + ["w"] * 4
        result = self.run_demo("\n".join(route + ["t", "q", ""]), missing)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.count("Press T to transmit"), 2)
        self.assertNotIn("Mission complete.", result.stdout)
        self.assertFalse(missing.exists())

    def test_non_file_and_missing_parent(self):
        self.path.mkdir()
        blocked = self.run_demo("k\nq\n")
        self.assertEqual(blocked.returncode, 1)
        self.assertTrue(self.path.is_dir())
        missing = self.directory / "missing" / "survey.ftc"
        result = self.run_demo("d\nk\nq\n", missing)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("Checkpoint saved.", result.stdout)
        self.assertIn("Position (1, 0)", result.stdout)
        self.assertFalse(missing.parent.exists())


if __name__ == "__main__":
    unittest.main()
