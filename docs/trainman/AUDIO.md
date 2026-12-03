# Mobile audio recovery and native reader

The user's authorization permits Android-leftover Mobile audio if it is the complete
Mobile audio set. **That condition is not met by the supplied Android archives.**
Android audio is therefore not enabled as a restoration source or default dependency.
The original readable Mobile banks remain the source for native audio development.

## Read-only OBB audit

Four local archives were checked directly: `Android/main.obb`, the 1.2.0 extract's
`main.obb`, the cached 1.0.1 archive, and the modified `main_mobile.obb`.
Each contains the same 200,135-byte `snd.dat`, SHA-256
`fd16c99d004d61be274fcb63752612c4c76f242c8d468f241f9ccde81e7d39ff`.
The streaming reader accesses only the index and selected sound-bank payload; it
does not unpack the OBB to disk. Seven existing extracted copies were also inspected
and share this sound-bank identity. Android's separate OGG assets are not counted
as recovered original MFi data.

The Android bank has 111 non-empty MFi slots (18/3/90 across banks 0/1/2), with total
slot counts 39/4/134 including empty placeholders. The five readable Mobile banks
contain 132 distinct MFi blobs in their union. All 111 Android blobs appear in that
union; **21 recovered Mobile variants have no exact Android counterpart**.
Secondary comparisons also find 21 Mobile track-event-stream variants absent from
Android, including after excluding text/date/copyright/author headers. These are
not merely differently titled copies. Event-stream inequality alone does not count
distinct compositions or establish audible differences without decoding/synthesis.

| Recovered dump | Non-empty slots | Android exact match at same bank/slot | Exact match anywhere in Android |
| --- | ---: | ---: | ---: |
| Chapter1 | 111 | 109 | 109 |
| Chapter3 | 118 | 106 | 107 |
| Chapter4 | 115 | 105 | 106 |
| Chapter5 | 118 | 107 | 107 |
| ChapterGladiatorHall | 114 | 101 | 101 |
| ChapterOnline | unreadable sound archive | unknown | unknown |

Some exact blobs move slots between banks, so matching IDs alone is insufficient.
The damaged Online bank and unrecovered episodes also prevent exhaustive original
release coverage. This is a conservative byte/event audit, not a claim that the
132 recovered variants are the complete historical soundtrack.

The reviewed [coverage record](contracts/doja-audio-coverage-v1.json) contains source
hashes, per-dump counts and missing-blob hashes. All ten source inputs (four OBBs,
six scratchpads) have unchanged SHA-256 identities after the audit. No payloads,
MIDI conversions, game titles or sound recordings were committed.

## Native foundation

`mobile_audio.hpp` exposes a bounded C++17 `snd.dat` reader and MFi layout parser.
It preserves every bank/slot, including empty placeholders, and validates bank
tables, monotonic offsets, member lengths, headers and track-chunk boundaries.
The reader is capped at 4 MiB per sound bank, 4,096 total slots, 128 header chunks
per melody and 32 tracks. [Event decoding](MFI_EVENTS.md) now reads first-pass raw
timelines; device-specific effects and instrument synthesis remain unimplemented.

The corpus contains MFi `0301`, `0400` and `0500` versions, all with major/minor 1/1
and four `trac` chunks. This refines FFOracle's older broad description of the set
as MFi v5; FFOracle itself remains read-only. The implementation accepts those three
observed versions, rejects unsupported type/version/audio-data chunk profiles, and
never treats structural validity as successful sound playback.

The fixed MFi header includes type and track-count fields before the information
chunks; the header length includes those fields. This is corroborated by the
[vavi-sound header reader](https://raw.githubusercontent.com/umjammer/vavi-sound/master/src/main/java/vavi/sound/mfi/vavi/HeaderChunk.java).
The native implementation is independent; no external Java player or synthesizer
code is bundled or executed by this work.

The native probe was compared with independent Python parsing across all five
readable Mobile banks and all four OBB sound banks: 1,020 non-empty melody-layout
checks, including duplicates, with matching lengths, CRC32, version, header counts,
track lengths and empty-slot positions. The 132 unique recovered blob identities
are checked with SHA-256 in the coverage audit. Evidence is M-ASSET, not M-VERIFIED
audio behavior or acoustic fidelity.

## Reproduce

After building the foundation, inspect a local extracted bank without playing it:

```powershell
.\build\foundation\Release\trainman_audio_probe.exe --sound ..\Android\proper_obb\snd.dat
python -B tools/trainman/audit_mobile_audio.py --oracle ../Python --mobile ../Mobile --obb ../Android/main.obb --probe build/foundation/Release/trainman_audio_probe.exe --output local/audio-audit
```

Supply additional archive paths after `--obb` to reproduce the four-archive audit.
The script enforces the pinned clean FFOracle checkout, leaves inputs read-only,
and sends only in-memory bank data to the native probe. Reports stay in ignored
local storage until aggregate metadata is reviewed for committing.
Synthetic CTest/Python tests require no game files.

Native MFi first-pass decoding, bounded loop dispatch, elapsed-time scheduling
and [ordinary-note planning](MFI_DISPATCH.md#ordinary-note-planning) are
available. The diagnostic renderer now makes that note schedule audible.

## Diagnostic preview

From the repository root, render an original or synthetic MFi file to a new WAV:

```powershell
.\build-field\foundation\Release\fftrainman.exe --render-mfi-preview local\test.mld local\preview.wav
```

The SDL2 build can play the same tones through the default audio device.

```powershell
.\build-field\foundation\Release\fftrainman.exe --play-mfi-preview local\test.mld
```

Playback uses the same PCM as WAV export and creates no files. The command
waits for SDL to empty its audio queue, then allows two device buffer periods
for the final samples. WAV export is also available in builds without SDL2.
[SDL2 audio queue documentation](https://wiki.libsdl.org/SDL2/SDL_GetQueuedAudioSize).

Contract `doja/audio/diagnostic-tone-preview-v4` renders 48 kHz, 16-bit PCM.
The renderer converts elapsed microseconds to sample indices and preserves
dispatch order when events land on the same sample. Mode 0 uses a sine wave.
Mode 1 uses a decaying two-harmonic tone. Equal temperament with A4 at 440 Hz,
the 2 ms attack and 8 ms release, and the soft limiter are diagnostic choices.
The renderer uses no RNG or instrument samples.

Channel volume follows the [planned MFi level changes](MFI_DISPATCH.md#channel-levels)
in both playback and WAV export. Sustained notes use linear gain from 0 to 1
at the controller's sample, with level 63 at full gain. Muting preserves the
oscillator phase, and release tails keep their level at release. The gain curve
and release behavior are diagnostic choices. The handheld's gain curve and
audio output remain unverified.

The [planned pitch bends](MFI_DISPATCH.md#channel-pitch-bends) retune sustained
tones without restarting them. The diagnostic renderer scales each tone by
`2^(signed_bend * range / (8192 * 12))` from the bend's sample onward, retaining
oscillator phase. Release tails keep the pitch at release. The diagnostic
oscillators use equal temperament. Handset pitch and instrument response
remain unverified.

The [pan controller](MFI_DISPATCH.md#channel-pan) moves sustained tones at the
controller's sample. Pan 0 is all left, 32 is center, and 63 is all right.
The preview attenuates the opposite side linearly and limits each side
independently. Release tails keep their pan at release. An off-center change
before the preview cutoff selects stereo PCM with interleaved left/right
samples. Center-only previews stay mono. This balance curve is a diagnostic
choice.

Output is capped at 30 seconds, including the final fade. A partial note plan can
produce a faded prefix and the command reports why the plan stopped. A dense
preview above 64 concurrent voices, including release tails, fails before
creating the WAV. The command creates a new file and refuses to replace an
existing destination. Source data stays read-only. [RIFF/WAVE format](https://learn.microsoft.com/en-us/windows/win32/xaudio2/resource-interchange-file-format--riff-).

Windows Release tests check frame count, pitch bends, tempo changes, simultaneous
tones, channel isolation, pan and volume changes during a sustained note, reset,
partial renders, output limits, and preservation of existing files. Direct
playback tests use SDL's dummy driver to check mono and stereo queue draining
and report driver initialization failures. A Windows Release check captured
the stereo preview with SDL 2.32.10's disk driver and matched its PCM to the
WAV payload byte-for-byte. These checks use generated sequences only.
[SDL2 disk driver](https://github.com/libsdl-org/SDL/blob/release-2.32.10/src/audio/disk/SDL_diskaudio.c).
Physical audio output, patch mapping, device-specific controls, handheld
timbre and in-game audio playback remain unverified.
