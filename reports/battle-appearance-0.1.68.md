# FFSeraph 0.1.68 — character appearance on the actual opening encounter

2026-10-06. Starting HEAD **6546cc1358ea81213e9b9ed8a9f25d1a1cc090cc**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-appearance-0.1.68.md`. The final chat
records it too. No push. Existing/concurrent FFOracle and FFSmith work is
preserved; neither sibling is edited, committed or staged.

## Live advancement and exact retained end

Start: **frame4274 / Map300 / generation9 / game4 before AppearBtlCharacter**,
source62861. End: same frame/map/generation/game, **before CheckEnemyPosition**,
source62862. AppearBtlCharacter now runs on the actual pending formation150
encounter after background12, field-element reset and script1000's absent init
hook. No synthetic start, extra frame, skipped opcode or premature main script.

Last field source remains **4238 / common257 / block11 / payload406 / opcode0x50**,
packet `5001000001000101000201000301000401000501000600`, operands
**[150,0,0,2,31,18,2]**. Advancement is inside the same original initializer,
not a new field instruction or script PC. Interactive key timing can change
displayed ticks without changing this provenance.

## Native behavior and state proven

Original party order, enemies5–12, all present actors' automatic-status scan/
palette and final startup wait execute in order. Holes, back-attack row flip
`~row & 1`, exact32-byte stack cell clear/decrement/queue count, wait pose/display,
edition-specific home x, separate home/current positions, facing and12-tick
movement setup including Confusion are preserved. SetAnimeID resets phase
without changing rate/Exec. Native progress cursors retain a later unsupported
callee instead of replaying prior stack/row mutations.

Sol actor0/member0/object31 remains level3/HP71/MP21/hand20/type2,
texture14/image13/palette0/animation0. Home/current **400,80,0**, row0/facing1,
wait pose0/clock0; display834/505 cleared,838=-1 preserved. Enemy48 actor5/object30
remains level2/HP43/MP5/SPD11/hand20/type2, texture19/model532→fldchr20_0/sub2;
home/current **156,140,0**, facing0/clock0. Both depths=-1 and action-active
flags clear. Neither movement nor manager Exec runs. Startup **wait5 / flags6**,
escape59/debt1/time90/start26/phase0/escape_count0 and **zero battle RNG** are proven.
Party/enemy counts1/1 and only actors0/5 present. Original source does **not**
reveal scene objects in this call: both remain hidden until later scene work.

All21 persistent member owners, actual640 item/512 magic/645 monster definitions,
script/menu/image/model/background12 owners, field root and33 Map300 events
survive. Object allocation order31,30/free30 and1024/256/512 pools are unchanged.
Script1000 still has hook0=-1, zero init frames, main108018/op09 deferred and
script reference1. Field actor125/member0 remains hidden at tile1,2/pixel48,80/
layer0/direction0; NPC0/1/2 retain13,24 /13,1 /14,24. Bank0 variables13=1,
10/11/12=1/2/0,60=5; wallets300/0, item418 stock0, field40004/next40100 survive.
Retries preserve BC words, placement, clocks/calls, script/menu/field owners,
image/background pixel addresses and lifecycle order.

The labelled stationary preview reads actual native placement/facing; Sol's
ambush pose faces right. B shows the captured actual Map300 stage. Painting
does not reveal objects, move actors, tick controllers or change wait/RNG.
Inspection is separate from original scene reveal/Android drawing; GL/filter/
allocation/pixel parity is not claimed. Opening Preview.cmd runs the updated
0.1.68 executable and saves the precise stop after closing.

Nonzero timed start statuses, actor-bound wait effects and remaining palette
effects retain explicit unsupported callee boundaries. The real roster needs
none, so none is skipped. Neutral and existing KO palette paths are reused.
This proves the actual encounter's appearance call and isolated supported
leaves, not whole-InitBtl or whole-action ARM verification. CheckEnemyPosition,
ATB/BGM/tail/reveal/Exec/formation main/combat/field return remain pending.
No event script may survive the future battle-return reload.

## Frozen authority and fixture hashes

**FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96** remains gameplay
authority: battle-core handoff, canonical battle_resolution§8.19 and existing
vectors. Consume **only committed ffd/battle/start.py** from that same checkpoint
and pin six original source functions. No moving sibling tree, AI/Fusion/win/
action intake, new expected output or vector promotion.

Original decompile SHA-256:
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
Committed start.py SHA-256:
**4e9348443bd6583dc781572abf911aedc341d453691a6f0cf3d3e0e58b26f1de**.
AppearBtlCharacter source78756–78948 SHA-256:
**e126f8205512af1196f5c68447a2b7b251c764e0b465f50e177e022325ccd1ac**.
[Source/spec manifest](battle-appearance-source-manifest.json) also pins
SetChrWaitAnim, SetChrStatusNoDisp, SetChrStatusDisp, SetMove and SetAnimeID.

Measured inventories stay **battle2,405 passing /0 failed /1,632 pending** and
**field920 /0 /3,085**,17 lossless transports. **All150 whole actions remain pending.**
New vector families: none. Nine existing isolated ARM initiative comparisons
still pass without promoting whole actions. Five new grouped native appearance
contracts are separate source/ownership evidence, not new unique ARM vectors.
No manually combined total is added.

**249 frozen hash checks pass:244 implementation /5 prior review documents**
(audit checks, not unique files). Allthree transport manifests are unchanged.
[Complete current pins](battle-appearance-fixtures.json) retain every field/
battle/effect/retail/ARM/source hash plus new source/spec/executable/view hashes.
The eight battle/effect fixture hashes remain exactly those in the
[previous checkpoint](battle-background-0.1.67.md#frozen-authority-and-separate-opus-review).
Action SHA remains **f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228**.

Observed FFOracle **b962eb16829c730d346c5604513eac674957430d /0.16.2**, clean,
and FFSmith **75412626fc4f715e4b668ff6e5d566b621e70df4**, clean. Newer sibling
state is excluded from gameplay intake. The prior0.16.2 review remains hashed
review evidence; no new ported asset/FFSmith approximation. Its effect-variant
parser/UI/weapon-effects/save follow-ups remain separate. No new Opus blocker.
Opening executable SHA-256:
**0a651bce243517ed4cb592214ebe3d2bda7839a7cdfa747b2ca4746f89a56b2a**.

## Validation and reproduction

Release build and **all53 CTest targets pass**, zero failures, **205.12 seconds**.
Retail **327 core /302 field /62 walking /792 collision /553 actor**, zero failures.
Live lifecycle68/0. Five focused grouped contracts cover complete BC stack-cell/
alias/queue/wrapping preservation; ordinary/Confused/stopped/initiative/back-row/
edition/side placement; static/animated enemies; pose/display/facing/clocks;
missing owners, timed-status retention, once-only retries and larger/empty waits.
Existing render/background/initiative/enemy/player/init checks pass. Both actual
opening960x736 views inspected. Working and staged diff checks pass.

The initial native stack test wrongly expected depth-1's queue byte to survive
the overlapping cell clear. Reading it after clearing, as original source
requires, fixed the native test expectation. No FFOracle fixture changed; the
final focused/full runs use that correct alias behavior.

*Original placement and ambush pose (capture kept locally, not in Git).*

*Retained actual Map300 stage (capture kept locally, not in Git).*

Evidence: [Release/CTest/retail](battle-appearance-build.log),
[focused contracts](battle-appearance-contract-tests.log),
[live lifecycle](battle-appearance-lifecycle.log), [hash audit](battle-appearance-hash-check.log),
[battle inventory](battle-appearance-battle-inventory.log),
[field inventory](battle-appearance-field-inventory.log),
[battle stop](battle-appearance-preview-stop.txt), [field stop](battle-appearance-field-preview-stop.txt).

Run from FFSeraph using existing frozen snapshots. Capture output in matching
`build/battle-appearance-*.log` files before the audit; contract-tests.log combines
the appearance/background/initiative/render/enemy/player/init executables:

```powershell
python -B tools/export_battle_appearance_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_appearance_tests.exe
./build/Release/seraph_battle_background_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_initiative_tests.exe build/oracle/action_oracle_vectors.fov
./build/Release/seraph_battle_render_tests.exe tests/fixtures/battle_background_source.txt ../Android/proper_obb
./build/Release/seraph_battle_enemy_tests.exe tests/fixtures/battle_enemy_position_source.txt ../Android/proper_obb
./build/Release/seraph_battle_player_model_tests.exe tests/fixtures/battle_player_appearance_source.txt ../Android/proper_obb
./build/Release/seraph_battle_init_tests.exe build/oracle/command_oracle_vectors.fov tests/fixtures/battle_init_source.txt ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-appearance-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-appearance-field-preview.png --battle-view 0 --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_appearance.py
git -c core.safecrlf=false diff --check
git -c core.safecrlf=false diff --cached --check
```

Changed implementation: src/battle_appearance.cpp/.h, battle_models.h,
field_story.cpp/.h, battle_render.cpp, main.cpp/narration_preview.cpp; CMake
version/target; focused/live/render tests; source exporter/auditor; current
handoff/README/progress/changelog/conformance/reconciliation/battle/narration
docs; manifests, this report, captured logs/views/stops and GitHub Desktop comment.
Exact list: `git show --stat <checkpoint>`.

Next recommended: **CheckEnemyPosition and initial SetStartATB**, in original
order using existing actor/scheduler contracts. BGM/tail/reveal/Exec/formation
main/commands/actions/combat/field return follow. Ordinary native implementation,
no new Opus question. Alternatives remain effect-variant parser correction or
original battle UI; the user chooses before another milestone.
