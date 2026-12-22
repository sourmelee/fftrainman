# Bounded MFi dispatch and note-gate primitive

Contract `doja/audio/bounded-dispatch-v1`. Recovered-file scheduling evidence is
**M-ASSET**, compared with a pinned independent scheduler. It is not original
Soundlib execution, an acoustic fidelity result, or a complete playback engine.

## Native dispatch

`dispatch_mfi` merges decoded tracks by next raw tick, with lower track index first
on ties. Track-zero `DD` commands use four independent bookmark slots. A start
captures all parser cursors after advancing the start command, including each
track's remaining delay and finished state. Rewind restores those cursors relative
to the current execution tick; it does not restore loop counters. Recapturing a
bookmark replaces its positions without clearing an already-active repeat counter.

Finite repeat nibbles specify additional passes. A zero nibble denotes an infinite
loop. Zero-duration loop ends terminate dispatch before later same-tick tracks.
Uninitialized ends and operations 2/3 are consumed without rewind. DD commands
outside track zero are preserved without controlling the global parser.

Default limits:

- 131,072 emitted dispatches; the preceding decoder still caps source events at 65,536.
- 256 total rewinds and one infinite rewind across the preview.
- Maximum raw tick 2^40; additions also check unsigned-64 overflow.

Stop reasons are `complete`, `zero_duration_loop`, `event_limit`, `rewind_limit`,
`tick_limit` and `infinite_preview_limit`. Limits are never reported as completion.
`complete` means the selected event streams exhausted, not that original sound
playback was reproduced. Increasing the preview limit does not certify periodic
audio state. No unbounded execution or cycle-detection claim is made.

The probe reads one MFi container from binary stdin and emits a bounded JSON event
list `[track_index, source_event_index, executed_raw_tick]`, plus stop reason,
rewind counts and last dispatched tick. With `--timed`, it also reports elapsed
microseconds. Instrument, resource, conditional-stop and synthesizer commands
remain in the dispatch stream for future handlers.

The first infinite rewind is recorded (`loop_event`, the index of the first event dispatched
after it, and `loop_tick`). The note plan turns it into `loops`, `loop_microseconds` and the
action / level / pitch / pan indices at that point: past the plan's end (the next infinite rewind)
a player continues there with the same state. The 25 looping BGMs of Chapter 1 all mark it.

## Tempo scheduling

Contract `doja/audio/tempo-timeline-v1` assigns an elapsed time to each event on
the bounded execution timeline. It starts at 125 BPM and 48 ticks per beat.
An effective tempo command at a tick changes the interval after that tick. Only
track zero drives the clock. Valid `C0–CE` absolute commands set the timebase
and clamp the tempo to at least 20 BPM. Reserved `C7` and `CF` leave the clock
alone. `BC` values below 128 adjust BPM by the value minus 64 and clamp to
20–255 BPM. `BF` resets BPM to 125 while keeping the timebase.

The last effective change at a tick determines the next interval. Loop rewinds
restore track positions while keeping the tempo state. The clock sums complete
tempo segments, converting each with integer division of
`60,000,000 × ticks / (ticks_per_beat × beats_per_minute)`. Notes inside a
segment do not restart its rounding. The API rejects queries past the last
emitted tick and preserves the dispatcher's stop reason for bounded previews.

Opt-in probe fields are `tempo_points` as
`[tick, microseconds, ticks_per_beat, BPM]`, `timestamps_us` in dispatch order,
and `end_us` at the last emitted tick. Invocations without `--timed` retain the
original output. Scheduling consumes no RNG.

The Windows Release build matched 6,351 event identities and timestamps across
71 synthetic sequences against the pinned Java reference, with zero mismatches.
The comparison used seven finite dispatch fixtures and 64 generated two-track
sequences with seed 310806. Half of the generated sequences included finite
loops. The synthetic regression suite separately covers the infinite preview.
The reference derives from MFi research. The result establishes agreement with
that timeline model and leaves original Soundlib and handset timing unverified.
[TimingState](https://github.com/Magstic/MLD_Player/blob/d6073f9dea260f1772d2cb36b0807418d7db6898/src/mld/semantic/TimingState.java)
and [TimingModel](https://github.com/Magstic/MLD_Player/blob/d6073f9dea260f1772d2cb36b0807418d7db6898/src/mld/semantic/TimingModel.java).

## Reference comparison

The [reviewed execution record](contracts/doja-mfi-dispatch-v1.json) covers:

- 132 unique recovered MFi files and 110,407 compared dispatches.
- 91 recovered files exhaust their streams; 41 reach the infinite-preview limit.
- Eight synthetic cases covering finite, nested, crossing, cross-track snapshot,
  zero-duration, nonzero-track, missing-start and infinite-loop behavior.
- 65 synthetic dispatches; zero mismatching cases.
- Six unchanged source scratchpad hashes. The damaged Online sound bank supplies
  no melodies. Android audio remains disabled under the completeness condition.

Finite schedules compare the complete event list and rewind count. Infinite cases
compare the entire bounded native prefix with the reference; this is explicitly
not proof that semantic state, controllers or audio repeat periodically.

The independent reference is MIT-licensed MLD_Player at
`d6073f9dea260f1772d2cb36b0807418d7db6898`, specifically
[NativeEventScheduler](https://github.com/Magstic/MLD_Player/blob/d6073f9dea260f1772d2cb36b0807418d7db6898/src/mld/semantic/NativeEventScheduler.java)
and its LoopModel. It derives from reverse-engineered research and remains a
provisional reference, not the canonical original runtime. Sources and license
stay in the hash-checked ignored local cache; no reference code enters the runtime.

## Resolved-note gate primitive

`NoteGates` accepts an already-resolved channel, note key, velocity and gate
length. The ordinary-note planner below uses it for modes 0 and 1.

Advancing expires gates in chronological order, with insertion order breaking
equal-expiry ties. A note at an existing unexpired key refreshes its expiry while
retaining its original velocity; it does not emit a second note-on. Expiry at the
incoming note's tick occurs first, so that note emits a new start. Zero gates can
expire at the same tick on the next advance. Time is monotonic. Identity, capacity
and timestamp overflow errors are explicit; the default active-gate cap is 256.
Forced stop expires any already-due gates, then releases the remaining notes at
the stop tick in original attack order.

## Ordinary-note planning

Contract `doja/audio/ordinary-note-plan-v1` schedules note attacks and releases
from the bounded event stream. Initial voice assignments are one lane per
`track × 4 + voice`. `E5` remaps a lane. Track-zero `BA` selects melodic mode 0
or percussion mode 1. The native keys are the mode's pitch base (45 or 35),
plus the raw pitch and octave adjustment. Velocity is twice the six-bit value,
including zero. `E0` and `E1` capture program and bank for mapped channels
0–15. Each attack carries that patch state. Releases address the original
logical channel and key, even if a lane has since changed assignments.

Voice and patch state carry across loop rewinds. Track-zero `BE 00` releases
active gates. Track-zero `BF` releases gates and resets voice and patch state
alongside the tempo reset. A refresh extends or shortens the active gate without
restarting its note or replacing its attack metadata.

The planner reports modes 2–7 and unmapped lanes as explicit stops. The default
capacity is 256 simultaneous gates. Fully dispatched streams can ring out after
the last parsed event using the final tempo, within the tick limit. For a stopped
or partial stream, the result reports open gates rather than inventing releases.
The note-plan stop reason and end time can differ from raw dispatch.

Use the dispatch probe with `--notes` to include a `note_plan` object. Each action
contains `[on, tick, microseconds, channel, key, velocity, patch]`. An attack's
patch is `[mode, bank, program]`. A release carries null in that field.
The opt-in output includes the existing timing fields. Raw and `--timed` output
retain their previous shapes.

### Channel levels

The planner records `E2` absolute level and `E6` relative level on the currently
mapped channel when it is in range 0–15. The initial level is 63. Relative commands
add the low six bits minus 32 and clamp the result to 0–63. Levels persist across
loop rewinds. Track-zero `BF` releases gates before restoring channel defaults.
These rules use the pinned Soundlib research for the Mobile edition.
[MFi channel commands](https://raw.githubusercontent.com/Magstic/MLD_Player/511c07235cbd3b1f90615745cb30da380359097c/docs/mld_canonical_spec.md).

The additive `--notes` field `level_changes` contains
`[tick, microseconds, channel, level]` entries in dispatch order. It excludes
commands that leave the level unchanged. The planner records each gate release's
channel level separately for the diagnostic renderer. Synthetic Windows Release
tests cover remapping, both clamps, changes at the same tick, rewind, reset, and
ignored controller destinations. No RNG is consumed.

### Channel pitch bends

`E4` applies a coarse value with the cached fine value. `E8` stores and applies
the fine value with the cached coarse value. `E9` stores a fine value for later
use. `E7` stores a range of 0–24 semitones, which takes effect at the next
`E4` or `E8`. These commands use the current voice map and act on channels
0–15. Coarse and fine start at 32 and range starts at two semitones. Track-zero
`BF` releases gates before restoring these defaults. The Mobile command rules
and default range use the pinned Soundlib research.
[MFi channel commands](https://raw.githubusercontent.com/Magstic/MLD_Player/511c07235cbd3b1f90615745cb30da380359097c/docs/mld_canonical_spec.md) ·
[Reference channel state](https://github.com/Magstic/MLD_Player/blob/511c07235cbd3b1f90615745cb30da380359097c/src/mld/semantic/MelodyState.java).

The `--notes` field `pitch_changes` contains
`[tick, microseconds, channel, signed_bend, range]` entries in dispatch order.
The signed bend is the backend value minus 8192. Entries record changes to
applied settings. A gate release retains the pitch applied when it ends.
Synthetic Windows Release tests cover remapping, deferred controls, an ignored
range and channel, and reset. No RNG is consumed.

### Channel pan

`E3` takes its pan value from the low six bits and resolves the high two bits
through the current track's voice map. The command applies to channels 0–15.
Pan starts at 32 and persists during loop rewinds. Track-zero `BF` releases
active gates before restoring center. These Mobile rules use the pinned
Soundlib research. [MFi channel commands](https://raw.githubusercontent.com/Magstic/MLD_Player/511c07235cbd3b1f90615745cb30da380359097c/docs/mld_canonical_spec.md) ·
[Reference channel state](https://github.com/Magstic/MLD_Player/blob/511c07235cbd3b1f90615745cb30da380359097c/src/mld/semantic/MelodyState.java).

The `--notes` field `pan_changes` contains
`[tick, microseconds, channel, pan]` for changed values. A release retains the
pan of its channel at the end of the gate. Synthetic Windows Release coverage
checks mapped channels, ignored destinations, repeated values and reset.
No RNG is consumed.

Synthetic Windows Release checks cover mapped pitch and patch metadata,
cross-track refresh, tempo changes during a gate, held gates at bounded stops,
same-tick expiries, force stops, resets and loop-carried assignments.
The contract consumes no RNG. It models ordinary note scheduling from the
reference rules and has no original Soundlib or handset verification.
Native keys and raw patch values still need instrument selection. Sampled and
device commands, expression controls, uncommon channel modes and synthesis
remain outside this planner. [MFi ordinary-note and channel rules](https://raw.githubusercontent.com/Magstic/MLD_Player/main/docs/mld_canonical_spec.md).

## Reproduce

After a Release build, from FFTrainman:

```powershell
python -B tools/trainman/prepare_mfi_reference.py --scheduler
python -B tools/trainman/verify_mfi_dispatch.py --oracle ../FFOracle --mobile ../Mobile --probe build/foundation/Release/trainman_mfi_dispatch_probe.exe --output local/mfi-dispatch
```

The comparison requires JDK tools and a clean pinned FFOracle checkout for asset
reading. Optional scheduler sources have a separate digest manifest; the existing
event-parser manifest remains unchanged. Research cache, Java builds and reports
stay local. The runtime has no Java dependency.

Asset-free tests cover limits, finite repeats, cursor-delay restoration, nested
counters, tie ordering, zero-duration loops and gate lifecycle behavior. CTest runs
these when Python is available; manual unittest runs can set
`TRAINMAN_MFI_DISPATCH_PROBE` to the built probe's absolute path.

The [diagnostic renderer](AUDIO.md#diagnostic-preview) consumes this
plan with reference tones. Handset instruments and device commands remain open.
