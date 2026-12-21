# Party state, record tables and progression

Audit snapshot: 2026-12-21, FFTrainman 0.0.10. Code: `foundation/include/trainman/mobile_data.hpp`
(`src/mobile_data.cpp`), `mobile_party.hpp` (`src/mobile_party.cpp`), `src/party_probe.cpp`.
Verification: `tools/trainman/verify_native_assets.py` (tables), `tools/trainman/verify_party.py`
(New Game against the original jar).

Labels: **M-VERIFIED** = the original jar's bytecode produced the same values (FFOracle's JVM
oracle; harness limits below). HIGH = agrees with FFOracle's jar-verified model. MEDIUM =
read from the research decompile only.

## Authority and build note

Jack's jar is a *later* build than the research decompile (`Mobile/Decompiled_Java_Classes`):
FFOracle `docs/formats/mobile_runtime.md` and `ffd/mobile/progression.py` record that the jar
adds the per-item 99 attribute clamp, the 26/27 maximum rule for modifier kinds, a
32-entry modifier block (25 in the decompile) and `InitMemberAbilitySlot`. FFTrainman follows the
jar: progression is ported from FFOracle's jar-verified transcription, not re-read from the
decompile. Decompile names (`class_7.field_201` …) are kept as field comments so the code can be
read side by side with it.

## Record tables (`mdata::read_tables`) — HIGH

boot_data §1 magic (version 6 dumps read `f166[0..2]` as u8: Chapter1, Online), §2 abilities, §3
commands, §4 items (640, `f270[0] = f270[1]`), §5 jobs, §6 records, §7 level rows, §8 monsters
(0xff = empty slot), §0 chapters with the detail block, §10 magic tree. Layouts: FFOracle
`ffd/mobile/tables.py` (jar-verified). `verify_native_assets.py` compares one CRC per record over
every field: **0 mismatches** on all six dumps (contract record
[doja-native-assets-v2.json](contracts/doja-native-assets-v2.json)).

## Members and party (`mparty::MemberStatus`, `mparty::GameState`)

`MemberStatus` is `class_7` field for field (32-entry modifier block). `GameState` holds the
`class_20` statics the field and battle share: 20 members, both sides' five slots (`f998`), the
party side (`f997`), the inventory side (`f1006`, `method_882`), gil per side (`f999`), items and
their order per side (`f1007` / `f1008`), side-wide learned magic and abilities (`f1000` /
`f1001`), unlocked jobs (`f1002`), the memory pool (`f1049`), the chapter caps
(`f984` = §0 `v946` max level, `f985` = `v949` max job level, `f986` = `v950`) and the
battle/message speed indices (`f975` / `f976`).

Progression (`mparty::Progression`), HIGH (FFOracle `progression.py`):

| Routine | Decompile |
| --- | --- |
| `level_for_exp` | `class_20.method_922` |
| `job_status` (SetJobStatus, then SetMemberEquipStatus) | `method_907` → `method_918` |
| `innate_slots` (jar InitMemberAbilitySlot) | not in the decompile |
| `add_ability` | `method_917` |
| `magic_learned` / `ability_learned` | `method_999` / `method_1007` |
| `add_ap` (AddAp) | `method_926` |

MEDIUM (decompile only): `change_job` (`method_903`), `slot_fits` / `set_slot` / `clear_slot`
(`method_911` / `915` / `916`), `learn_magic` / `learn_ability` (`method_1001` / `1009`), item
counts (`method_888`).

## New Game — M-VERIFIED (scope below)

`Progression::new_game` = `method_860` (reset; job caps = §0 `v948`) + `method_932` (members from
`chara_set.dat`: name, graphics, side, job via `method_903`, level, flat bonuses, hand, equipment,
slot abilities, then the learned-ability and learned-magic lists), job 1 unlocked, every member
through SetJobStatus with full HP/MP, then the leaders: slot 0 of side 0 = §0 `v951`, of side 1 =
`v952`; party side = `v953`; inventory side = `v954`. The chapter record is the scratchpad's
chapter id (byte 8 of the scratchpad body, `method_1019(8)`): Chapter1 0, Chapter3 3, Chapter4 4,
Chapter5 5, Gladiator Hall 15.

`verify_party.py` runs the jar's own New Game routine (research `class_20.method_862`, resolved to
the jar's `j.o()V` by FFOracle's declaration-order index) and compares every field of the 20
members and ten party statics with `trainman_party_probe`: **7,000 member fields and 50 state
values, 0 mismatches** on Chapter1, 3, 4, 5 and Gladiator Hall (ChapterOnline does not boot: its
`snd.dat` is truncated). Record: [doja-party-new-game-v1.json](contracts/doja-party-new-game-v1.json).

Harness limits: FFOracle JVM oracle (desktop JVM, stub DoJa classes, virtual clock, seeded
instrumented `java.util.Random`, offline header patch); Chapter1's version-6 boot_data is
upconverted to the jar's magic layout; the routine is called directly after 40 boot frames, not
reached through the title menu. Names are compared as decoded strings.

**Correction to 0.0.8.** 0.0.8 started New Game with an empty party (all slots -1) and the player
invisible until op 0x18. The jar puts §0 `v951` in slot 0 (Chapter1: member 0) and loads the
leader's picture at every map load (`method_190`); the intro's own scripts hide the player
(map 0 event 0: `SetNPCVisible` on the player). Op 0x18 adding member 0 again is a no-op
(`method_289`).

## Field ops that use member stats (0.0.10)

0x10 / 0x11 (member HP / MP, `method_488` / `489`), 0x12 with the repair flag (`method_491`:
death clears the statuses in mask 8253 and zeroes HP, a living member at 0 HP gets 1) and 0x13
(FullHeal: `method_490` + HP 9999 + MP 999, capped by the totals) are implemented (MEDIUM:
decompile reading; covered by synthetic contracts). Gil (0x07) is `f999[f1006]`.

## Saves

ftsave v3 (ENHANCEMENT) stores the whole `GameState` (see TITLE_AND_SAVES.md).
