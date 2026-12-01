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
rewind counts and last dispatched tick. Native code does not execute instrument,
resource, conditional-stop or synthesizer handlers, or convert ticks to elapsed
time. Those commands remain in the dispatch stream for future handlers.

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

`NoteGates` is a separate, synthetically tested primitive. Its caller supplies an
already-resolved channel, note key, velocity and gate length. It does not guess MFi
voice assignment, percussion mode, suppression, patch state or instrument behavior.
It is not yet attached to recovered-file note events and has no corpus-level
original-audio verification claim.

Advancing expires gates in chronological order, with insertion order breaking
equal-expiry ties. A note at an existing unexpired key refreshes its expiry while
retaining its original velocity; it does not emit a second note-on. Expiry at the
incoming note's tick occurs first, so that note emits a new start. Zero gates can
expire at the same tick on the next advance. Time is monotonic. Identity, capacity
and timestamp overflow errors are explicit; the default active-gate cap is 256.
The caller must advance this primitive and deliver returned actions; the dispatcher
does not silently flush, synthesize or route them.

## Reproduce

After a Release build, from FFTrainman:

```powershell
python -B tools/trainman/prepare_mfi_reference.py --scheduler
python -B tools/trainman/verify_mfi_dispatch.py --oracle ../Python --mobile ../Mobile --probe build/foundation/Release/trainman_mfi_dispatch_probe.exe --output local/mfi-dispatch
```

The comparison requires JDK tools and a clean pinned FFOracle checkout for asset
reading. Optional scheduler sources have a separate digest manifest; the existing
event-parser manifest remains unchanged. Research cache, Java builds and reports
stay local. The runtime has no Java dependency.

Asset-free tests cover limits, finite repeats, cursor-delay restoration, nested
counters, tie ordering, zero-duration loops and gate lifecycle behavior. CTest runs
these when Python is available; manual unittest runs can set
`TRAINMAN_MFI_DISPATCH_PROBE` to the built probe's absolute path.

Next: verified tempo-to-time mapping, MFi voice/patch resolution, gate integration
and instrument/device commands before actual sound synthesis.
