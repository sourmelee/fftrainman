"""Exercise direct playback without opening a physical audio device."""
import os
from pathlib import Path
import subprocess
import tempfile
import time
import unittest

from mfi_dispatch_cases import end, mfi, note

APP = os.environ.get("TRAINMAN_APP")


@unittest.skipUnless(APP, "set TRAINMAN_APP to the SDL2 executable")
class PlaybackTests(unittest.TestCase):
    def play(self, driver, track):
        data = mfi(track)
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "synthetic input.mld"
            source.write_bytes(data)
            started = time.monotonic()
            result = subprocess.run(
                [APP, "--play-mfi-preview", str(source)],
                cwd=directory, env={**os.environ, "SDL_AUDIODRIVER": driver},
                text=True, capture_output=True, timeout=10,
            )
            elapsed = time.monotonic() - started
            self.assertEqual(list(Path(directory).iterdir()), [source])
            self.assertEqual(source.read_bytes(), data)
            return result, elapsed

    def test_waits_for_preview_to_play(self):
        track = note(0, 24, 40) + end(40)
        for layout, data in (("mono", track), ("stereo", bytes([0, 255, 0xe3, 63]) + track)):
            with self.subTest(layout=layout):
                result, elapsed = self.play("dummy", data)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertIn("Playing diagnostic tones (19584 frames at 48000 Hz, " + layout + ")", result.stdout)
                self.assertIn("Playback finished.", result.stdout)
                self.assertGreaterEqual(elapsed, 0.25)

    def test_audio_driver_failure(self):
        result, _ = self.play("fftrainman-missing-driver", note(0, 24, 40) + end(40))
        self.assertEqual(result.returncode, 1)
        self.assertIn("Could not start SDL audio", result.stderr)
        self.assertNotIn("Playback finished.", result.stdout)


if __name__ == "__main__":
    unittest.main()
