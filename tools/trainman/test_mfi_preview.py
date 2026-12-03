"""Play no audio device. Check WAV files rendered from generated MFi fixtures."""
import math
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
import wave

from mfi_dispatch_cases import end, mfi, note

APP = os.environ.get("TRAINMAN_APP")


def system(delta, command, value):
    return bytes([delta, 255, command, value])


@unittest.skipUnless(APP, "set TRAINMAN_APP to the built executable")
class PreviewTests(unittest.TestCase):
    def setUp(self):
        project = tempfile.TemporaryDirectory()
        self.addCleanup(project.cleanup)
        self.source = Path(project.name) / "synthetic input.mld"
        self.output = Path(project.name) / "preview tone.wav"

    def render(self, data):
        self.source.write_bytes(data)
        result = subprocess.run(
            [APP, "--render-mfi-preview", str(self.source), str(self.output)],
            text=True, capture_output=True, timeout=15,
        )
        self.assertEqual(self.source.read_bytes(), data)
        return result

    def samples(self):
        with wave.open(str(self.output), "rb") as wav:
            self.assertEqual((wav.getnchannels(), wav.getsampwidth(), wav.getframerate()), (1, 2, 48000))
            count = wav.getnframes()
            return struct.unpack("<" + str(count) + "h", wav.readframes(count))

    def test_pitch_and_gate_lifetime_across_tempo_change(self):
        # A4 starts at 100 ms. Its gate expires at 225 ms after tempo doubles.
        track = note(10, 24, 15) + system(10, 0xc3, 250) + end(15)
        result = self.render(mfi(track))
        self.assertEqual(result.returncode, 0, result.stderr)
        samples = self.samples()
        self.assertEqual(len(samples), 13200 + 384)
        self.assertFalse(any(samples[:4801]))
        steady = samples[5000:9500]
        crossings = sum(a <= 0 < b for a, b in zip(steady, steady[1:]))
        self.assertGreaterEqual(crossings, 40)
        self.assertLessEqual(crossings, 42)
        self.assertGreater(max(abs(i) for i in samples[10800:11184]), 100)
        self.assertFalse(any(samples[11184:]))

    def test_incomplete_plan_is_reported_and_faded(self):
        track = note(0, 24, 120) + system(2, 0xba, 2) + end(50)
        result = self.render(mfi(track))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("unsupported_note_mode", result.stdout)
        samples = self.samples()
        self.assertEqual(len(samples), 960 + 384)
        self.assertTrue(any(samples[-384:-1]))
        self.assertEqual(samples[-1], 0)

    def test_mix_keeps_melodic_and_percussion_tones(self):
        track0 = system(0, 0xba, 9) + note(0, 24, 11) + end(13)
        track1 = system(0, 0xe5, 1) + note(0, 41, 10) + end(13)
        result = self.render(mfi(track0, track1))
        self.assertEqual(result.returncode, 0, result.stderr)
        overlap = self.samples()[480:2880]

        def magnitude(frequency):
            step = 2 * math.pi * frequency / 48000
            sine = sum(value * math.sin(step * index) for index, value in enumerate(overlap))
            cosine = sum(value * math.cos(step * index) for index, value in enumerate(overlap))
            return math.hypot(sine, cosine)

        noise_floor = magnitude(1000)
        self.assertGreater(magnitude(440), 5 * noise_floor)
        self.assertGreater(magnitude(659.255), 5 * noise_floor)

    def test_long_plan_is_capped(self):
        track = system(0, 0xc0, 20) + note(0, 24, 255) + end()
        result = self.render(mfi(track))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Limited to 30 seconds", result.stdout)
        samples = self.samples()
        self.assertEqual(len(samples), 30 * 48000)
        self.assertEqual(samples[-1], 0)

    def test_level_changes_follow_tempo_without_retrigger_or_channel_leak(self):
        other_track = note(0, 31, 33) + end(33)
        tempo = system(10, 0xc3, 250)
        baseline = note(0, 24, 33) + tempo + end(23)
        self.assertEqual(self.render(mfi(baseline, other_track)).returncode, 0)
        full = self.samples()
        self.output.unlink()
        self.assertEqual(self.render(mfi(tempo + end(23), other_track)).returncode, 0)
        other_only = self.samples()
        self.output.unlink()
        track = (note(0, 24, 33) + tempo + system(0, 0xe2, 0)
                 + system(8, 0xe6, 63) + system(4, 0xe2, 63) + end(11))
        result = self.render(mfi(track, other_track))
        self.assertEqual(result.returncode, 0, result.stderr)
        controlled = self.samples()
        self.assertEqual(controlled[:4800], full[:4800])
        self.assertEqual(controlled[4800:6720], other_only[4800:6720])
        self.assertNotEqual(controlled[6720:7680], other_only[6720:7680])
        self.assertNotEqual(controlled[6720:7680], full[6720:7680])
        self.assertEqual(controlled[7680:], full[7680:])

    def test_reset_restores_level_without_reviving_a_muted_tail(self):
        track = (note(0, 24, 20) + system(4, 0xe2, 0) + system(4, 0xbf, 0)
                 + note(1, 24, 10) + end(10))
        result = self.render(mfi(track))
        self.assertEqual(result.returncode, 0, result.stderr)
        samples = self.samples()
        self.assertTrue(any(samples[:1920]))
        self.assertFalse(any(samples[1920:4320]))
        self.assertGreater(max(abs(i) for i in samples[4800:8500]), 4000)

    def test_too_many_preview_voices_produces_no_file(self):
        track = b"".join(note(0, key, 100) for key in range(62))
        track += note(0, 0x40, 100) + note(0, 0x41, 100) + note(0, 0x42, 100)
        result = self.render(mfi(track + end(10)))
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("64-voice limit", result.stderr)
        self.assertFalse(self.output.exists())

    def test_bad_input_and_existing_output(self):
        broken = self.render(b"not an MFi file")
        self.assertNotEqual(broken.returncode, 0)
        self.assertFalse(self.output.exists())
        self.output.write_bytes(b"existing file")
        exists = self.render(mfi(note(0, 24, 10) + end(10)))
        self.assertNotEqual(exists.returncode, 0)
        self.assertEqual(self.output.read_bytes(), b"existing file")


if __name__ == "__main__":
    unittest.main()
