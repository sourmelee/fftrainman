import copy
import unittest
from compare_observations import compare


class ComparatorTests(unittest.TestCase):
    def setUp(self):
        self.capture = {"context": {"schema": 1, "contract": "synthetic/counter",
            "edition": "doja", "game_sha256": "synthetic-no-game",
            "oracle_revision": "synthetic", "seed": 1, "patches": [], "stub_settings": {}},
            "cases": [{"case_id": "zero", "return": 0, "state": {}, "exception": None,
                "rng_draws": 0, "clock_ms": 0, "frame_digest": None,
                "display_list_digest": None, "audio_requests": []}]}

    def test_equal(self):
        self.assertEqual(compare(self.capture, copy.deepcopy(self.capture)), [])

    def test_each_observable(self):
        for field in self.capture["cases"][0]:
            if field == "case_id":
                continue
            other = copy.deepcopy(self.capture)
            other["cases"][0][field] = 1
            self.assertEqual(compare(self.capture, other), [f"zero:{field}"])

    def test_empty_duplicate_context_and_missing_case_rejected(self):
        for change in ("empty", "duplicate", "context", "missing"):
            other = copy.deepcopy(self.capture)
            if change == "empty": other["cases"] = []
            if change == "duplicate": other["cases"] *= 2
            if change == "context": other["context"]["seed"] = 2
            if change == "missing": del other["cases"][0]["exception"]
            with self.assertRaises(ValueError):
                compare(self.capture, other)


if __name__ == "__main__":
    unittest.main()
