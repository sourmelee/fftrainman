import json
import os
import subprocess
import unittest
from mfi_dispatch_cases import dd, end, mfi, note, reference_cases

PROBE = os.environ.get("TRAINMAN_MFI_DISPATCH_PROBE")

def system(delta, command, value):
    return bytes([delta, 255, command, value])


@unittest.skipUnless(PROBE, "set TRAINMAN_MFI_DISPATCH_PROBE for native scheduler tests")
class DispatchTests(unittest.TestCase):
    def run_case(self, case, *options):
        return self.run_mfi(reference_cases()[case], *options)

    def run_mfi(self, binary, *options):
        process = subprocess.run([PROBE, *options], input=binary, capture_output=True, timeout=10, check=True)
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

    def test_timing_keeps_default_then_applies_absolute_tempo(self):
        track = system(1, 0xc2, 60) + note() + note() + end(1)
        result = self.run_mfi(mfi(track), "--timed")
        self.assertEqual(result["tempo_points"], [[0, 0, 48, 125], [1, 10000, 24, 60]])
        self.assertEqual(result["timestamps_us"], [10000, 51666, 93333, 135000])
        self.assertEqual(result["end_us"], 135000)

    def test_same_tick_controls_set_tempo_for_the_next_interval(self):
        track = (system(0, 0xc2, 0) + system(0, 0xbc, 0) + system(0, 0xbc, 127)
                 + system(1, 0xbf, 0) + end(1))
        other_track = system(1, 0xc0, 250) + end()
        result = self.run_mfi(mfi(track, other_track), "--timed")
        self.assertEqual(result["tempo_points"], [[0, 0, 24, 83], [1, 30120, 24, 125]])
        self.assertEqual(result["timestamps_us"], [0, 0, 0, 30120, 30120, 30120, 50120])

    def test_carries_relative_tempo_across_loop_rewind(self):
        track = dd() + system(1, 0xbc, 89) + note() + dd(1, operation=1, repeats=1) + end(1)
        result = self.run_mfi(mfi(track), "--timed")
        self.assertEqual(result["tempo_points"], [[0, 0, 48, 125], [1, 10000, 48, 150], [4, 35000, 48, 175]])
        self.assertEqual(result["timestamps_us"], [0, 10000, 18333, 26666, 35000, 42142, 49285, 56428])

    def test_ignores_reserved_tempo_controls_and_clamps_high_relative_tempo(self):
        track = (system(0, 0xce, 250) + system(0, 0xbc, 127) + system(1, 0xc7, 22)
                 + system(1, 0xcf, 22) + system(1, 0xbc, 128) + end(1))
        result = self.run_mfi(mfi(track), "--timed")
        self.assertEqual(result["tempo_points"], [[0, 0, 960, 255]])
        self.assertEqual(result["timestamps_us"], [0, 0, 245, 490, 735, 980])

    def test_timed_preview_ends_at_last_dispatched_event(self):
        result = self.run_case("infinite", "--timed", "--infinite-rewinds", "0")
        self.assertEqual(result["reason"], "infinite_preview_limit")
        self.assertEqual(result["timestamps_us"], [0, 10000, 20000])
        self.assertEqual(result["end_us"], 20000)
        empty = self.run_case("infinite", "--events", "0", "--timed")
        self.assertEqual((empty["reason"], empty["timestamps_us"], empty["end_us"]), ("event_limit", [], 0))

if __name__ == "__main__":
    unittest.main()
