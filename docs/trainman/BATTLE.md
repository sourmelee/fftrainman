# Battle port (class_16)

Audit snapshot: 2026-12-21, FFTrainman 0.0.11. Status: **in progress** (full port chosen).
Battles in the game still stop at the notice with the labelled debug continue.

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
| Battle setup (`method_553` case 0: actors from party and formation, pre-emptive roll) | next | — |
| Battle-script VM (`method_785`, bsc.dat) | planned | FFOracle `ffd/mobile/bsc.py` |
| Turn loop, commands (`method_582`, `method_763`..`778`), victory / defeat / escape, rewards | planned | — |
| Effects (`class_12`), sprite objects (`class_4`), animation clocks (`class_18`) | planned | FFOracle `effects.py`, `anim.py` |
| Drawing (`method_555`, `method_699`, `method_701`) and the field hand-off (load mode 3) | planned | — |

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
