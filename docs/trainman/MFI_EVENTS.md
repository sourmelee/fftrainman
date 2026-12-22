# Native MFi event framing and raw-tick timelines

Contract `doja/audio/mfi-event-framing-v1`, evidence **M-ASSET**. This advances the
native audio reader from chunk inspection to bounded event decoding, without
executing loops or producing sound.

## Implemented scope

- Header `note` and `exst` lengths drive variable-sized note/special envelopes.
- Notes retain voice, pitch field, gate byte, velocity field and octave index.
- All four low-six-bit sentinel statuses (`3f/7f/bf/ff`) preserve their framing.
- System values, reserved/resource bodies and machine-dependent payloads are read
  with checked bounds. Opaque bodies are represented by length and CRC32 rather
  than being discarded or interpreted as instruments.
- `FF DC` extends the next event's delta only. Accumulated raw ticks use 64 bits.
- `FF DF` stops that track immediately; any trailing bytes are counted explicitly.
- `FF DD` controls remain events with their original values. No loop unrolling,
  duration estimate or automatic replay is performed.
- A limit of 65,536 events applies across all tracks of one melody. The input
  remains capped at 4 MiB. Dangling delta prefixes and truncated envelopes fail.

Each track is a first-pass sequence. There is no cross-track dispatch scheduler,
gate-expiry/note-off processing, voice remapping, final pitch conversion, tempo-to-
elapsed-time conversion or backend command execution yet. A raw gate byte is not
a rendered note duration. Unknown device behavior is not replaced with guessed MIDI.

## Independent comparison

The reviewed [execution record](contracts/doja-mfi-events-v1.json) records:

- 132 unique recovered MFi blobs, from the five readable Mobile banks.
- 528 tracks and 61,914 events: 50,960 notes, 10,802 system events and 152 opaque
  machine-dependent envelopes.
- 82 loop-control events (41 start/end pairs), preserved without execution.
- Zero differences in normalized event fields or track-consumption boundaries.
- Maximum first-pass raw tick 11,136; no trailing bytes after terminal commands
  in this recovered corpus. The damaged Online bank is excluded explicitly.
- All six source scratchpad hashes remain unchanged. No Android audio is enabled.

The reference is the independent MIT-licensed
[MLD_Player TrackDecoder](https://github.com/Magstic/MLD_Player/blob/d6073f9dea260f1772d2cb36b0807418d7db6898/src/mld/decode/TrackDecoder.java)
at `d6073f9dea260f1772d2cb36b0807418d7db6898`. Fourteen source/license files are
hash-pinned in `tools/trainman/reference/mld-parser-source.json`, downloaded into
ignored local storage, and compiled with a small FFTrainman test adapter. The
native runtime includes none of that Java code, player backend or synthesizer.
Reference-source license notices remain alongside the local source cache.

The author's [format research](https://github.com/Magstic/MLD_Player/blob/d6073f9dea260f1772d2cb36b0807418d7db6898/docs/mld_canonical_spec.md)
describes reverse-engineered behavior and warns of possible inaccuracies. Agreement
with this parser is not an original DoJa Soundlib execution result. The FFOracle
JVM audio stubs do not decode these sequences. No M-VERIFIED audio or handset
timing/synthesis claim is made. Simple note fields are also corroborated by the
[vavi-sound note reader](https://raw.githubusercontent.com/umjammer/vavi-sound/master/src/main/java/vavi/sound/mfi/NoteMessage.java).

## Reproduce

Build the foundation, then from FFTrainman:

```powershell
python -B tools/trainman/prepare_mfi_reference.py
python -B tools/trainman/verify_mfi_events.py --oracle ../FFOracle --mobile ../Mobile --probe build/foundation/Release/trainman_mfi_event_probe.exe --output local/mfi-events
```

The first command requires network access only when a pinned source is absent.
It verifies every digest and refuses modified files. The comparison requires a
JDK with Java/Javac on PATH and a clean pinned FFOracle checkout for local asset
reading. Java compilation and results stay under ignored local storage; no game
files are written or exported. Full event traces are not committed.

Synthetic CTest tests require no game files, reference downloads or JDK. They cover
note extra bytes, every envelope family, extended delta reset, terminal/trailing
bytes, non-expanded loops, malformed headers, event budgets and ticks above signed
32-bit range. Manual unittest runs include them when `TRAINMAN_MFI_EVENT_PROBE` is
set to the native probe's absolute path.

### Probe schema

`trainman_mfi_event_probe` reads one MFi container from binary stdin. JSON output
contains `tracks`, each with `used_bytes`, `trailing_bytes` and `events`, plus
`loop_execution:false`. Each event is a fixed array:

| Index | Field |
| ---: | --- |
| 0 | Effective delta |
| 1 | Accumulated first-pass raw tick |
| 2 | Kind: note 0, system 1, resource 2, reserved 3, machine 4 |
| 3 | Status byte |
| 4 | Command byte, or -1 |
| 5 | System value, or -1 |
| 6–10 | Note voice, pitch field, gate, velocity field, octave index; otherwise -1 |
| 11–12 | Opaque payload length and CRC32; zero for note/system events |

These are inspection records, not a playback API. Next: bounded loop-aware dispatch,
gate scheduling, verified timing and instrument handling before sound synthesis.

Subsequent work adds [bounded dispatch and a separate resolved-note gate primitive](MFI_DISPATCH.md).
The first-pass decoder remains unchanged in scope; it does not itself execute loops.
