# Native saves (`*.ffsave`)

Audit snapshot: 2026-11-19.

Current extension: 0.1.253 adds required `SUSP` continuations below. The
historical persistent-save evidence remains intact. See `FFSERAPH_BASELINE_CURRENT.md` for
current implementation and test scope.

*FFSeraph 0.1.205. Code: `src/native_save.{h,cpp}`, `src/portable_random.h`,
`FieldStoryRuntime::enterLoadedGame`. Tests: `tests/native_save_tests.cpp`
(CTest `native_save_contracts`). Independent reader: FFOracle
`ffd/formats/ffseraph_save.py`.*

A native save holds the persistent game state itself. Loading it builds a fresh
runtime from the retail data, applies that state and enters the saved map
through the original **init_load** path (ModeInit 0x10001: InitInit, clear flag
bank 0 and variable banks 0 and 2, `LoadMap(map, layer, x, y, dir, 0)`, variable
0:[`field_constant` 0x27] = 1). No input journal is replayed, so load time does
not grow with play time. This is the retail Save/Load model ("a load is a map
load: every stack starts empty", FFOracle `formats/saves.md`).

Replay checkpoints (`*.ffs`, `story_save.h`) are unchanged and remain the
deterministic debug/regression format. They are not RAM snapshots either: they
reconstruct a moment by replaying every input from New Game.

## State ownership inventory

| Owner | Class | Native save |
|---|---|---|
| `FieldBanks` flag banks 1–5, variable banks 1, 3, 4 (all 6 pages), base page, current page | persistent | **saved** (`BANK`) |
| flag bank 0, variable banks 0 and 2 (work 0..31) | scratch | cleared by init_load (retail) |
| `banks.story`, `language`, `messageBank` | persistent registers | saved |
| `banks.system5/6/7`, `map`, `controlMotion`, reference callbacks | per-map / owner handles | rebuilt by LoadMap / constructor |
| `FieldItemInventory` counts, slots (3 bags), active bag | persistent | saved (`BAGS`); catalog rebuilt from `boot_data.dat` |
| `FieldMoney` wallets, side | persistent | saved (`GILS`) |
| `InitialParty` groups (3 × 8), active side | persistent | saved (`PRTY`) |
| `BattlePersistentState::members` (24 × MEMBER_STATUS 0x4c4) | persistent | saved whole, little-endian image (`MEMB`) |
| member names (`FieldNames::members`) | persistent | saved (`NAME`); defaults rebuilt |
| learned jobs, Config values, shared ability/magic tables, bag side, Recollect counters, EXP/gil/AP rates | persistent | saved (`PERS`) |
| item / magic / monster / command records, member tables, fusions | immutable retail data | rebuilt |
| `scene.dungeon` (DegeonReset arguments), mini-map words 2..4 | persistent | saved (`WRLD`) |
| field RNG (`PortableMt19937`), `randomDraws`, battle RNG draw count | determinism | saved (`RAND`) |
| legacy behaviour profiles (actor frequency / relative waits, teleport) | replay compatibility | saved (`PROF`) |
| `frame` (30 Hz play counter), debug profile | persistent | saved (`META`) |
| actors (64 × 50 words), event loop, roots, waits, trigger queue, message / yes-no / sentences | field runtime | rebuilt by init_load (every stack empty) |
| textures, animations, palettes, effects, scroll, chip attributes, map bytes | resources / caches | rebuilt from retail data |
| field scene widgets (`FieldSceneOwnership`) | UI owners | rebuilt (FieldSceneInit, as on title → field) |
| battle image (`BattleState`), battle scene / scheduler / script work | battle runtime | not saved; saving is refused in battle |
| music clock, sound reservations | audio | rebuilt by the map BGM |
| menu adoption markers, lifecycle log, traces, `legacy*` validation hooks | replay-fingerprint / diagnostics | not saved |
| `std::function` callbacks, `shared_ptr`/`unique_ptr` owners, borrowed pointers, paths | host objects | never serialized |

The retail record (FFOracle `android_save.py`) was the reference for what a
save contains. Deliberate differences, all more faithful than the retail file:
every member keeps its own permanent HP/MP bonus (retail loads member 0's), the
whole status word survives (retail turns Venom into bit 13), flag bank 5 keeps
all 32 bits, the current event page and RNG state are kept, and the full member
image is kept rather than a reduced record. A native file never claims to be a
retail `save.bin`.

## Save points

`nativeSaveBlocker()` decides. A native save is accepted when:

* the field is idle and controllable (`canOpenFieldMenu()`: field game mode,
  mode 0x20000, no synchronous event, no message / name / help input, no fade,
  no foreground event count, player not mid-step, no menu or shop), or
* the party menu's **Save** command is waiting on the host save scene (menu
  state 10, `saveAllowed` from the original eligibility common, menu mode), or
* **HIGH:** the story-bank-3 Map 1401 or story-bank-4 Map 1201 scripted save
  scene is waiting at field mode `0x30005` with next mode `0x31000`,
  including after host acknowledgement. Map 1201 also requires its
  persistent resume flag 2:1
  (`FieldStoryRuntime::menuHostReady`, `fieldModeFrame`,
  `nativeSaveBlocker`), or
* the Prologue chapter gate opened the numbered save scene. Loading the
  saved location reruns Map 9's own boot event to reopen the gate.

The predicate also accepts an idle field so tools and tests can save there.
Saving is refused in battle, in a shop, with a pending field service or retained
boundary, and during other mid-event or mid-message states. The retail Save
command keeps its original eligibility common;
Quick Save accepts any idle field frame, like the original Suspend command.

**HIGH:** FFSeraph's Map 1401 chapter-ending save can be written and loaded;
its replayed entry script advances the restored game into story bank 4, Map 0.
`tests/native_save_tests.cpp` checks the host acknowledgement, disk round trip,
next-bank transition and persistent flags, variables, members and resources.
The Map 1201 chapter-ending save uses the same field modes. Its event 0
sets flag 2:1 before requesting the prompt. On load the entry script uses
that flag to skip the prompt and enter story bank 5. Both asset sets cold-load
and reach the gryphon landing. Other scripted save scenes remain gated.
[Map 1201 verification](../reports/chapter-save-280.md)

**HIGH:** The original `FieldClass::MoveScript` opcode `0x51` requests
`GameClass::StartSaveScene(0)` through mode `0x30005`; it resumes the waiting
event in memory after the save scene closes. A normal Android save does not
preserve that event stack; the exact native Map 1401 reload route remains
unverified. The `OpenItemBag` name in FFOracle's `ffd/field/dialog_ops.py` and
`docs/formats/events.md` is an unresolved naming/semantic mismatch with this
call path. Original evidence: `libjniproxy.so_new.c`, `FieldClass::MoveScript`
and `FieldClass::ModeInit`; retail script: `mpkh3`, Map 1401 event 0 block 13.

## File format (version 1)

Little-endian. Header (32 bytes):

| Off | Size | Field |
|---|---|---|
| 0 | 4 | magic `FFSV` |
| 4 | 2 | format version (1) |
| 6 | 2 | header size (32) |
| 8 | 4 | reserved (0) |
| 12 | 4 | chunk count (1..64) |
| 16 | 8 | payload length (= file size − 32) |
| 24 | 8 | FNV-1a 64 over bytes 0..23 and the payload |

Then chunks: 4-byte ASCII id, u32 flags (bit 0 = required), u32 length, data.
Each id appears once. All eleven v1 chunks are required. An unknown chunk with
bit 0 set makes the file unloadable ("needs a newer FFSeraph"); an unknown
optional chunk is ignored by the engine and preserved by tools. Files are at
most 4 MiB; every count and length is bounded before use.

Optional `MPNM` is a signed 32-bit little-endian retail map-name ID for the
slot label. It is excluded from the persistent gameplay fingerprint. Slots
without it use the map header and the same localized table as the field banner.

| Chunk | Layout |
|---|---|
| `META` | u8 kind (0 normal, 1 quick), u8 0, u16 0, str engine, u64 game-data fingerprint, u64 artwork fingerprint, u64 saved-at (Unix s), u32 frames, i32 map, layer, x, y, direction, facing, u32 debug profile, str leader name |
| `BANK` | i32 base page, page, story, language, message bank; flags1 6×16 u32; flags2 3 u32; flags3 6×16 u32; flags4 6 u32; flags5 u32; vars1 6×80 i32; vars3 24 i32; vars4 6×8 i32 |
| `BAGS` | u32 active bag; counts 3×640 i32 (0..99); slots 3×640 i32 (−1..639) |
| `GILS` | u32 side (0..1); 2 × i32 gil (0..99 999 999) |
| `PRTY` | u32 active side (0..2); 3×8 i32 member ids (−1..23, no repeats) |
| `MEMB` | u32 count (≤24); per member: i32 id, u32 size (0x4c4), 0x4c4 bytes MEMBER_STATUS image |
| `NAME` | u32 count (≤64); per name: str (≤47 bytes, no NUL) |
| `PERS` | u32 learned jobs; 10 i32 config (active, battle speed, message speed, command memory, BGM, SE, movement, cursor, fixed screen, soundtrack); 2×16 u8 shared abilities; 2×32 u8 shared magic; u32 bag side; 5 i32 Recollect; 3 i32 EXP/gil/AP rates |
| `WRLD` | u8 has-dungeon, 4 i32 DegeonReset arguments; 3 i32 mini-map words 2..4 |
| `RAND` | u32 MT19937 position (0..624), 624 u32 state words, u32 field draw count, u64 battle draw count |
| `PROF` | u8 legacy frequency waits, u8 legacy relative waits, u8 legacy teleport, u8 0 |

### Required session continuation (`SUSP`, 0.1.253)

A file with `SUSP` has a different restoration purpose: its ordinary chunks
are a persistent anchor, not a complete endpoint. `META.kind` retains the
anchor's normal/quick kind. The presence of **required** `SUSP` distinguishes
the session. Older readers reject it. `loadNativeSave` refuses anchor-only
loading; `readStorySuspend` / `StorySuspendReplay` own restoration. The
persistent fingerprint remains the anchor's fingerprint; `SUSP.state` is the
separate full runtime endpoint fingerprint.

The chunk is ASCII, with whitespace-separated fields and C++ `std::quoted`
strings (double quotes, backslash escape). Layout:

```text
FFSERAPH_SESSION 1 "runtime"
layout_u64 state_u64 frame_u32 map_i32 formation_i32 background_i32 input_count
kind repeat keys confirm amount "text"
... input_count records ...
```

The input enum and semantic validation are shared with historical story
journals; all repetitions together are limited to 12,000 actions. Runtime,
layout and endpoint verification are required before publication. Unknown
versions, trailing data, nested sessions and invalid inputs are refused.
The outer native checksum and 4 MiB bound cover the continuation too.
Ordinary persistent-save bytes and their format version remain unchanged.

Windows 0.1.283 can restore sessions recorded by the headless tools with
layout ID 10. It uses the recorded ten pixels per text byte for replay and
keeps that layout while continuing the session, so another exact suspend
can be verified. Ordinary field saves start a fresh desktop-layout
recording. Either layout requires compatible game data and a verified exact
endpoint.

This schema preserves the existing bounded suspend capability. It is not
direct event/battle/effect serialization and does not retire whole-journal
legacy fixtures. FFOracle 0.39.0 inspects/round-trips sessions, but refuses
edits to either the anchor or continuation. Only FFSeraph executes the journal
and validates runtime availability, resource/layout identity and final state.

**Retry Bookmarks** use the same native container. A Field Reload bookmark
stores an ordinary save captured at a safe field point. An Exact Session
bookmark stores the verified bounded continuation and shows its endpoint frame
in the list. Each name gets its own directory under
`saves/debug-tools/retry-bookmarks`. Loading a field bookmark starts a fresh
exact recording for that route.

**Compare Checkpoints** reads ordinary files as saved and reconstructs
bounded sessions in a temporary runtime. It shows persistent member HP and
MP separately from live battle vitals. Map-local flags and variables are
compared within the same map and chapter bank. The report shows changes in
the displayed fields and requires matching gameplay data between sources.

`str` = u16 length + bytes. The MEMBER_STATUS image uses the ARM byte layout
(`battle_state.h` views): name +0, job +0x34, EXP +0x38, permanent bonuses
+0x3c/+0x3e, equipment +0x4e.., learned magic +0x5c, learned abilities +0x9c,
JP +0xc0, job levels +0xc4, caps +0xd8, AP +0xec, HP/MP +0x118/+0x11c, status
+0x120, max HP/MP +0x1f0/+0x1f4, ability cells +0x302/+0x304.

**Compatibility.** Three separate notions: the *format version* (this table),
the *engine version* (`META` engine string, informational for persistent saves;
the reader must also understand every required chunk), and *gameplay-data
compatibility*. The saved `storyReplayDataFingerprint` excludes artwork
and includes system text and audio. FFSeraph 0.1.285 accepts either member
of the audited Android 1.1.9 and 1.2.0 pair for native saves. The persistent
tables and scripts are byte-identical and the changed clips have equal
gameplay durations. The raw fingerprints and recorded session layout checks
remain intact. [Release comparison](../reports/android-save-compatibility-285.md)

The artwork fingerprint is stored for information only. A future
schema change adds chunks or bumps the format version with a reader that
upgrades older versions; unknown optional chunks survive tools.

## Loading

`loadNativeSave(state, root, configure, gameData)`:

1. require compatible game data and validate members, names, map and items
   against the retail data the candidate is built from;
2. construct a new `FieldStoryRuntime` (immutable data, owners, callbacks);
3. apply the persistent owners, then re-capture and require an identical
   persistent fingerprint;
4. FieldSceneInit (as the title → field entry does);
5. `enterLoadedGame({map, layer, x, y, direction, 0})` (init_load);
6. require the saved map and position and an unchanged persistent state
   (the map load's own RNG draws are allowed, as in the original);
7. return the candidate. The frontend replaces the live game only now; a
   failed load never touches it.

## Frontend

The party menu, the post-Asmodai chapter save scene and the Prologue chapter
gate can write native saves.

| Action | Format |
|---|---|
| Party menu **Save** (original eligibility) | `save-N.ffsave` (30 slots) / `debug.ffsave` (Debug profile only) |
| Post-Asmodai chapter-ending **Save** | `save-N.ffsave` (30 slots) |
| Prologue chapter gate **Save** | `save-N.ffsave` (30 slots) |
| Party menu **Quick Save** | `quick-save.ffsave` (numbered slots untouched; returns to title) |
| Title **Load Game** | native slots, metadata from `META` only |
| Title **Continue Quick Save** | `quick-save.ffsave`, else a legacy `quick-save.ffs` replay |
| **Resume Field Recovery** in the title or pause menu | latest compatible automatic map-entry checkpoint |
| **F5**, pause **Save State** | save state (`slot-N.ffs`, `slot-4-normal.ffs`, Debug `slot-4.ffs`) |
| **F6**, pause **Load State**, title **Load State** | load state (the same `.ffs` files) |

Legacy `.ffs` files are read through `StoryReplay` exactly as before and are
never renamed, rewritten or deleted. To convert one: load it with F6, then use
the party-menu Save at a safe point. Native sessions write automatic stop
diagnostics and direct field recovery. Writing a Replay State still requires
a complete input journal.

### Field recovery

The automatic-stop directory rotates two recovery saves independently of the
existing replay bundles and numbered saves. A recovery saves the last complete
tick before a fresh field map load. The required `MOVE` chunk carries the
destination, map generation, surviving scratch banks, field observer counter,
battle result bits read by field events, and logical BGM clock. Loading rebuilds
the map and runs its pending transition once, including the original map-local
reset. The menu only offers completed recovery bundles with compatible game data.

Recovery covers fresh map transitions. A stop within an in-progress battle or
field event can fall back to the last captured transition. Exact mid-event and
mid-battle state still needs the replay journal, where available. Audio restarts
the current cue on recovery. The logical clock remains available to event waits.

## Verification (0.1.205, Linux g++ -O1 harness)

* `PortableMt19937` equals `std::mt19937` for 8 M draws over four seeds and
  passes the standard's 10 000th-value check; existing `story_save_tests`
  (0.1.97 / 0.1.98 upgrades, two routes, six checkpoints each) still pass.
* Format: byte-identical decode/encode; truncation, trailing data, altered
  byte, wrong magic, bad length and a future version rejected; invalid member
  id, repeated member, map id, quantity 500, bag slot 700, negative gil,
  repeated party member, kind 7, RNG position 900 and page 9 rejected; an
  optional unknown chunk is preserved and a required one rejected; a failed
  write leaves the previous file and no temporary file.
* World map after the first battle (frame 7866): live runtime vs a fresh load,
  the live one entering the same init_load in place, then 2 400 ticks of the
  same inputs (walking, two random encounters fought through to the field return): identical
  persistent state, actors, scratch banks, RNG draws and modes on every tick.
* Two loads of one file: identical full engine fingerprints for 1 500 ticks.
* Three further save → fresh load cycles from the continued game (frames 11 110,
  13 244, 14 898), each followed by 900 identical ticks with a battle.
* Party-menu Save: an ordinary open menu is refused; the Save scene is
  accepted; the file loads into field control with the menu closed.
* Legacy conversion: 0.1.130 (post-battle Poison, debug profile 1), 0.1.148
  (Dragoon loadout, profile 2) and 0.1.149 (Memorandom, profile 3) replay
  checkpoints → native save → fresh load → 900 identical ticks each.
* Timing at frame 7 866: `.ffs` replay 3.3 s, `.ffsave` 0.27 s (file 47 KB vs
  1.7 KB journal). At 8 464 / 8 770 frames: replay 3.9 / 4.1 s, native 0.29 /
  0.27 s. Native time is the cost of building a runtime from the retail data.
* Observation: during later battles 100 words of the battle image (stale
  per-actor work from earlier battles, never cleared by BattleSceneInit) differ
  between a continuous session and a loaded one. No outcome differed.

Not covered here: player saves made with the Windows text layout (their
journals need GDI+ glyph widths, so this Linux harness cannot replay them),
saves in story banks other than 0, saves during battles or cutscenes.
