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

    def test_routes_octave_and_patch_from_current_voice_assignment(self):
        track = (system(0, 0xe5, 0x43) + system(0, 0xba, 0x19)
                 + system(0, 0xe1, 0x47) + system(0, 0xe0, 0x4c)
                 + bytes([1, 0x44, 3, 0x13]) + end(1))
        plan = self.run_mfi(mfi(track, note_extra=1), "--notes")["note_plan"]
        self.assertEqual(plan["actions"], [
            [True, 1, 10000, 3, 27, 8, [1, 7, 12]],
            [False, 4, 40000, 3, 27, 8, None],
        ])
        self.assertEqual((plan["reason"], plan["end_us"], plan["open_gates"]), ("complete", 40000, 0))

    def test_gate_refresh_crosses_tempo_change_and_preserves_attack(self):
        track0 = (bytes([0, 2, 4, 0x80]) + system(1, 0xc3, 60)
                  + system(0, 0xe0, 20) + bytes([2, 2, 4, 0x40]) + end(1))
        other = system(0, 0xe5, 0) + bytes([2, 2, 2, 0x60]) + end()
        plan = self.run_mfi(mfi(track0, other, note_extra=1), "--notes")["note_plan"]
        self.assertEqual(plan["actions"], [
            [True, 0, 0, 0, 47, 64, [0, 0, 0]],
            [False, 7, 135000, 0, 47, 64, None],
        ])

    def test_reset_stops_gates_and_restores_voice_and_patch(self):
        track = (system(0, 0xe5, 5) + system(0, 0xe0, 13) + note(0, 1, 9)
                 + system(2, 0xbf, 0) + note(0, 1, 0) + note(0, 1, 3)
                 + system(1, 0xbe, 0) + end())
        plan = self.run_mfi(mfi(track), "--notes")["note_plan"]
        self.assertEqual(plan["actions"], [
            [True, 0, 0, 5, 46, 126, [0, 0, 13]],
            [False, 2, 20000, 5, 46, 126, None],
            [True, 2, 20000, 0, 46, 126, [0, 0, 0]],
            [False, 2, 20000, 0, 46, 126, None],
            [True, 2, 20000, 0, 46, 126, [0, 0, 0]],
            [False, 3, 30000, 0, 46, 126, None],
        ])

    def test_voice_assignment_carries_across_loop_rewind(self):
        track = dd() + note(0, 2, 1) + system(1, 0xe5, 7) + dd(1, operation=1, repeats=1) + end()
        plan = self.run_mfi(mfi(track), "--notes")["note_plan"]
        self.assertEqual(plan["actions"], [
            [True, 0, 0, 0, 47, 126, [0, 0, 0]],
            [False, 1, 10000, 0, 47, 126, None],
            [True, 2, 20000, 7, 47, 126, [0, 0, 0]],
            [False, 3, 30000, 7, 47, 126, None],
        ])

    def test_channel_level_follows_voice_map_loop_and_reset(self):
        track = (system(0, 0xe5, 0x43) + system(0, 0xe2, 0x4a) + dd()
                 + system(1, 0xe6, 0x40) + system(1, 0xe6, 0x7f)
                 + dd(1, operation=1, repeats=1)
                 + system(0, 0xe6, 0x7f) + system(0, 0xe6, 0x7f)
                 + system(0, 0xe2, 0x45) + system(0, 0xe5, 0x60)
                 + system(0, 0xe2, 0x79) + system(1, 0xbf, 0) + end(1))
        plan = self.run_mfi(mfi(track), "--notes")["note_plan"]
        self.assertEqual(plan["reason"], "complete")
        self.assertEqual(plan["level_changes"], [
            [0, 0, 3, 10], [1, 10000, 3, 0], [2, 20000, 3, 31],
            [4, 40000, 3, 0], [5, 50000, 3, 31], [6, 60000, 3, 62],
            [6, 60000, 3, 63], [6, 60000, 3, 5], [7, 70000, 3, 63],
        ])

    def test_pitch_applies_cached_fine_and_range_to_the_mapped_channel(self):
        track = (system(0, 0xe5, 0x43) + system(0, 0xe9, 0x40) + system(0, 0xe7, 0x4c)
                 + system(1, 0xe4, 0x70) + system(1, 0xe9, 0x7f)
                 + system(0, 0xe7, 0x58) + system(0, 0xe7, 0x59)
                 + system(1, 0xe8, 0x60) + system(0, 0xe5, 0x60)
                 + system(1, 0xe4, 0x40) + system(1, 0xbf, 0)
                 + system(0, 0xe5, 0x43) + system(1, 0xe4, 0x70) + end(1))
        plan = self.run_mfi(mfi(track), "--notes")["note_plan"]
        self.assertEqual(plan["reason"], "complete")
        self.assertEqual(plan["pitch_changes"], [
            [1, 10000, 3, 3840, 12], [3, 30000, 3, 4096, 24],
            [5, 50000, 3, 0, 2], [6, 60000, 3, 4096, 2],
        ])

    def test_pan_uses_mapped_channel_and_resets_to_center(self):
        track = (system(0, 0xe5, 0x43) + system(0, 0xe3, 0x40)
                 + system(1, 0xe3, 0x7f) + system(0, 0xe3, 0x7f)
                 + system(0, 0xe5, 0x60) + system(1, 0xe3, 0x40)
                 + system(1, 0xbf, 0) + system(1, 0xe3, 0x40) + end(1))
        plan = self.run_mfi(mfi(track), "--notes")["note_plan"]
        self.assertEqual(plan["pan_changes"], [
            [0, 0, 3, 0], [1, 10000, 3, 63], [3, 30000, 3, 32], [4, 40000, 1, 0],
        ])

    def test_note_plan_limits_leave_open_gates_without_guessed_releases(self):
        track = note(0, 1, 5) + system(1, 0xba, 2) + note() + end()
        result = self.run_mfi(mfi(track), "--notes")
        self.assertEqual(result["reason"], "complete")
        stopped = result["note_plan"]
        self.assertEqual((stopped["reason"], stopped["end_tick"], stopped["open_gates"]),
                         ("unsupported_note_mode", 1, 1))
        self.assertEqual(len(stopped["actions"]), 1)

        bounded = self.run_mfi(mfi(note(0, 1, 5) + end(1)), "--notes", "--max-tick", "2")["note_plan"]
        self.assertEqual((bounded["reason"], bounded["end_tick"], bounded["open_gates"]),
                         ("gate_tick_limit", 1, 1))

        infinite = dd() + note(1, 1, 5) + dd(1, operation=1) + end()
        partial = self.run_mfi(mfi(infinite), "--notes", "--infinite-rewinds", "0")["note_plan"]
        self.assertEqual((partial["reason"], partial["end_tick"], partial["open_gates"]),
                         ("infinite_preview_limit", 2, 1))
        self.assertEqual(len(partial["actions"]), 1)

if __name__ == "__main__":
    unittest.main()
