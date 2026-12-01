import json
import os
import subprocess
import unittest
from mfi_dispatch_cases import reference_cases

PROBE = os.environ.get("TRAINMAN_MFI_DISPATCH_PROBE")


@unittest.skipUnless(PROBE, "set TRAINMAN_MFI_DISPATCH_PROBE for native scheduler tests")
class DispatchTests(unittest.TestCase):
    def run_case(self, case, *options):
        process = subprocess.run([PROBE, *options], input=reference_cases()[case], capture_output=True, timeout=10, check=True)
        return json.loads(process.stdout)

    def test_finite_additional_passes(self):
        result = self.run_case("finite")
        self.assertEqual(result["reason"], "complete")
        self.assertEqual(result["finite_rewinds"], 2)
        self.assertEqual([e[1] for e in result["events"]], [0,1,2,1,2,1,2,3])
        self.assertEqual([e[2] for e in result["events"]], list(range(8)))

    def test_snapshot_restores_other_track_remaining_delay(self):
        result = self.run_case("cross_track")
        notes = [e[2] for e in result["events"] if e[0] == 1 and e[1] < 2]
        self.assertEqual(notes, [2,5,7])
        self.assertEqual(result["reason"], "complete")

    def test_nested_counters_and_missing_start(self):
        result = self.run_case("nested")
        self.assertEqual(result["finite_rewinds"], 3)
        self.assertEqual((result["reason"], result["end_tick"]), ("complete",13))
        self.assertEqual(self.run_case("missing_start")["finite_rewinds"], 0)

    def test_zero_duration_tie_stops_all_tracks(self):
        result = self.run_case("zero_duration")
        self.assertEqual(result["reason"], "zero_duration_loop")
        self.assertEqual(result["events"], [[0,0,0],[0,1,0]])

    def test_loops_on_nonzero_tracks_are_consumed_without_rewind(self):
        result = self.run_case("nonzero_track_ignored")
        self.assertEqual((result["reason"], result["finite_rewinds"]), ("complete",0))

    def test_infinite_previews_are_explicit_and_bounded(self):
        for rewinds in (0,1,2):
            result = self.run_case("infinite", "--infinite-rewinds", str(rewinds))
            self.assertEqual(result["reason"], "infinite_preview_limit")
            self.assertEqual(result["infinite_rewinds"], rewinds)
            self.assertEqual(len(result["events"]), 3 + 2 * rewinds)

    def test_global_limits_do_not_report_completion(self):
        for options, reason in ((["--events","2"], "event_limit"),
                                (["--rewinds","0"], "rewind_limit"),
                                (["--max-tick","1"], "tick_limit")):
            self.assertEqual(self.run_case("finite", *options)["reason"], reason)


if __name__ == "__main__":
    unittest.main()
