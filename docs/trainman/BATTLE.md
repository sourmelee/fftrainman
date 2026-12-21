# Battle port (class_16)

Audit snapshot: 2026-12-22, FFTrainman 0.0.16. Status: **in progress** (full port chosen).
Battles in the game run up to the first command or action, then offer the labelled debug continue.

Authority: the original jar. The research decompile (`class_16`, 14,335 lines; `class_17` actors)
is an older build, so every routine FFOracle has verified against the jar is ported from FFOracle's
model, not re-read from the decompile. Each further layer is to be checked against the jar through
FFOracle's JVM oracle (as `verify_party.py` does for New Game).

## Layers

| Layer | State | Evidence |
| --- | --- | --- |
| Monster pictures (GIF/BMP) | done (0.0.9) | M-ASSET, [NATIVE_ASSETS.md](NATIVE_ASSETS.md) |
| Record tables, party state, progression | done (0.0.10) | New Game M-VERIFIED, [PARTY_STATE.md](PARTY_STATE.md) |
| Actor (`class_17`) and resolution routines | done (0.0.11) | **jar vectors**: 90/90 |
| **Layer 1** (0.0.15): start (`class_10.method_281`, `method_810` form.bin), setup (`method_553` case 0: party and monster actors, pictures, background, pre-emptive / back-attack rolls, opening ATB), the entrance (phases 0 and 1, walk-in), the screen (`method_554` / `555`, `method_699` / `701`) | done | **M-VERIFIED** with the JVM oracle ([record](contracts/trainman-mobile-battle-layer1-v1.json)): 200 actor + 14 state fields, RNG draws, 39 frames' battle area pixel-exact |
| **Layer 2** (0.0.16): battle-script VM (`method_782` / `785`, bsc.dat, bem.dat), the scheduler (`method_553` case 1, `method_642`), the top message (`method_592` / `594`, phase 0), the ATB of phase 2 (`method_565`), status ticks, the end check (`method_560` / `561`) | done | **M-VERIFIED** with the JVM oracle ([record](contracts/trainman-mobile-battle-layer2-v1.json)): two battles, 168 + 188 actor-frames of ATB, 73 VM fields at each stop, frames outside text pixel-exact; synthetic VM contracts |
| **Layer 3**: commands (`method_582`, `method_677` queue), action execution (`method_739`, `method_763`..`778`), the bottom message (`method_595`..`597`), victory / defeat / escape, rewards | next | — |
| Effects (`class_12`), sprite objects (`class_4`), animation clocks (`class_18`) | ported in 0.0.14 ([EFFECTS.md](EFFECTS.md)); swing-layer weapon pictures pending | FFOracle `effects.py`, `anim.py` |
| Field hand-off (load mode 3) | done (0.0.13), with a debug win until the result layer exists | contract `mobile_field_tests` |

## Layer 1 (0.0.15) — `mobile_battle.hpp`, `mobile_ui.hpp`

`mbattle::Battle` keeps class_16's fields under their decompile numbers. Its sprites are objects
of the effect engine (`class_4` / `class_18`, [EFFECTS.md](EFFECTS.md)); image slots are
`class_20.field_1033` (0 `icon_all.bmp`, 1 `btl_system.bmp`, 3.. the background, 5 + slot the
party sheets, 10 + 2 (slot - 5) the monsters). The background and both HUD windows are drawn once
into a 256 x 336 buffer, as the jar does; each frame copies its battle area, draws the pictures by
priority, copies the HUD and draws HP, MP and the ATB gauges.

Where layer 1 ends: phase 2 (`method_565`) first runs every actor's opening script, so the ATB
clock needs the script VM (layer 2). The game shows the battle up to there, then offers the debug
win. Paths that need later layers are skipped and named, not errors: `script` (a formation's
opening script; battle 150 on the Forest Path has one), `guest`, `status` (kinds 3 / 16), `timer`,
`mimic` (`Battle::unported()`). Not yet drawn: the pre-emptive message (phase 0), status icons in
the HUD, palette tints by status (`method_659`), screen shake and the floating bob.

Verification (`tools/trainman/verify_battle.py`, local; game data stays in `--output`): the jar
boots Chapter1.sp, loads its save and walks the world map until a random battle starts (formation
6, background 8); at that frame the RNG is reseeded and the start state dumped; the probe
rebuilds the battle from the dump. Every compared actor field and state field, the RNG draw count
(6), the battle area of 39 frames (walk-in and animation timing included) and the HUD outside the
strings (the font differs) match; the HUD is compared until the jar's ATB clock starts (frame 9).
Harness: the oracle's stub DoJa graphics and virtual clock.

## Layer 2 (0.0.16) — `mobile_battle_vm.cpp`

The VM keeps class_16's script state under its field numbers: 32 frames `field_673` (bank, mode,
priority, owner, selected, pc, op, attacker, target, preset mode, preset target), the stack top
`field_670`, flags `field_674`, vars `field_675`, messages `field_527` (bem.dat: s16 count, u8-length
CP932 strings — not sysmes.dat's u16 lengths). Records: `section = s32(bank * 4)`, record =
`s32(section + id * 4) + section`; hooks 0..3 are s16 words at record + 2 mode, relative to the
word; modes 4 and 100 enter the body at record + 8 (mode 4 takes hook 2 when confused).

Ops ported: 1-17, 21, 28-30, 55, 71, 72, 81-83, 100, 101, 103, 111-114, 230, 240-242, 247, 253-255.
Ops that need layer 3 or the field are skipped with their operands and named
(`Battle::unported()`): 15 (story message), 22-27, 50-54, 56, 60, 61, 80, 102, 104 and 110 (these
end the frame), 105, 210, 220/221, 245/246, 250-252. Any other op ends the script frame, as in the
jar. Jar checks that differ from the research decompile: CALC divides and remainders by zero give 0
(the jar guards them); SELECT (op 11) searches by its kind operand; `method_788` bank 2 keeps the key.

The scheduler: when no wait of `method_642` holds (frame timer, moving objects, effects, the field
fade, top / bottom messages), the newest work runs — a queued action (`field_649`, priority
`field_796[field_797][1]`) or the top script frame (`field_673[k][2]`), whichever priority is
highest, lowering `field_647` to it — and only with no work the phase runs. Phase 0 shows the
pre-emptive / back-attack / surround message (sysmes 265 / 266 / 267) for 24 frames; phase 2 is the
ATB: init hooks once per actor, the formation's monitor (mode 100), field magic (`method_816`),
death and counter hooks, the end check, status ticks, the ready-queue pop (monsters run their mode 4
script, or act automatically when confused / berserk), then each clock adds `stat(5, 5)`.

Where layer 2 ends (`Battle::stop()`): `command` when a party member's gauge fills (`method_677`
queues it, `field_723` bit 19); `action` when a queued action outranks everything (the jar starts
`method_739` on that frame); `end` in phases 3-6. Verification (`verify_battle.py --seed`): seed
20261221 stops on ソール's command (frame 46), seed 18 is a pre-emptive battle where the monster's
own bsc.dat script (TARGET, ACTION_RANDOM) queues its attack (stop frame 41). The ATB of every
actor on every frame, the top message (string and position), the battle area and HUD outside
text, and 73 VM fields at the stop (stack, frames, queues, flags, vars, the actors' chosen actions,
RNG count) match. An action stop is compared on the frame before, since on the stop frame the jar
has already pushed `field_671` (`field_647` 2, `field_797` 1). Battle 150's opening script now
runs natively with nothing skipped.

## Resolution routines (0.0.11) — `mobile_battle_math.hpp`

`mbattle::Actor` is `class_17` field for field (decompile numbers; meanings from FFOracle
`ACTOR_NAMES`). `mbattle::Math` ports FFOracle `ffd/mobile/battle.py`: `stat` (method_818),
`element_point` / `race_point` (704 / 705), `revision` (706), `phys_damage` (710),
`normal_attack` (711), `spell_attack` (712), `magic_hit` (713), `magic_power` (714),
`ability_damage` (715), `add_status` / `dispel` (717 / 718), `magic_damage` (720),
`magic_attack` (721), `rebuild_side_mods` (816), target list / live targets / split damage
(695 / 697 / 696), `select_hand` (749), HP / MP deltas (707 / 708 / 709). Java int semantics
(32-bit wrap, truncating division); where the jar throws (division by zero, null item or member,
array bounds) the port throws `JavaException`.

Verification: `trainman_battle_math_contracts` replays FFOracle's 90 exported jar vectors
(`foundation/tests/fixtures/mobile_battle_vectors.txt`, converted by
`tools/trainman/convert_battle_vectors.py`; synthetic actors and the jar's outputs only): return
value, exception parity, RNG draw count, target count and every actor field — **0 mismatches**.
The vectors cover physical damage, the normal attack and the fixed-power spell; the ability
paths (`magic_hit`, `ability_damage`, `magic_damage`) are ported from the same verified model but
have no exported vectors yet (FFOracle verified them with 9,750 live oracle cases).

## Jar ground truth (findings, 2026-12-21)

The plan is to record the original jar playing battle 150 frame by frame under FFOracle's JVM oracle
and compare the native battle with the same RNG seed. Notes from the first attempts (scripts were
local, not committed):

- Title: boot, step 180 frames, then SELECT ("PUSH ANY KEY"), UP (the cursor starts on ロードゲーム
  because the retail Chapter1.sp holds a save), wait 10 frames, SELECT = ニューゲーム. A key press
  during boot instead resumes the dump's suspend data (world map, airship).
- `class_20.field_897` = game mode (1 title, 3 field, 4 battle), `class_10.field_350` = current map,
  `class_10.field_312` = field mode, `class_10.field_386` = event stacks (via FFOracle's
  declaration-order jar index).
- The intro (map 0, event 1) advances its text pages on digit keys but not on SELECT or the soft keys;
  it then waits at WaitKey (mask 0x1f, pc 13) and did not resume with SELECT or digit 1 sent with a held
  mask through the oracle's step input. Not yet understood: either the oracle input needs another
  form or FFTrainman's WaitKey / page-advance key handling differs from the jar (FFTrainman advances
  the intro on its confirm key). **Open; check before relying on either.**
- The jar draws the intro text on a dark blue background; FFTrainman draws white because the palette
  ops (0x25-0x29) are skipped. A visible fidelity gap.
- Battle entry (decompile): 0x50 → `class_10.method_281` (formation `field_600` via `method_810` from
  `form.bin`, background `field_601/602`, BGM `field_603`, flags `field_604/607`), field mode 262144
  (transition), `class_20.method_1013(4, 3, 3)`, battle mode 4 runs `class_16.method_553` each frame;
  afterwards the field reloads the map with load mode 3 (`method_189`) and queues trigger (8, 0).
