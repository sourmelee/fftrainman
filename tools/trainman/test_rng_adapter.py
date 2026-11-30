import copy
import unittest
from verify_mobile_rng import cases, differences


class RNGAdapterTests(unittest.TestCase):
    def test_detects_value_and_draw_drift(self):
        reference = [{"values": [0, 12], "draws": [0, 1]}]
        self.assertEqual(differences(reference, copy.deepcopy(reference)), [])
        for key in ("values", "draws"):
            other = copy.deepcopy(reference)
            other[0][key][1] += 1
            self.assertEqual(differences(reference, other), [0])

    def test_rejects_missing_empty_and_malformed_captures(self):
        valid = [{"values": [0], "draws": [0]}]
        for other in ([], [{"values": [], "draws": []}], [{"values": [0], "draws": [False]}]):
            with self.assertRaises(ValueError):
                differences(valid, other)

    def test_schedule_covers_boundaries(self):
        schedule = cases()
        self.assertEqual(schedule, cases())
        self.assertEqual(len(schedule), 100)
        self.assertEqual(sum(len(bounds) for _, bounds in schedule), 4470)
        self.assertIn(-(1 << 63), [seed for seed, _ in schedule])
        self.assertIn(-(1 << 31), schedule[0][1])


if __name__ == "__main__":
    unittest.main()
