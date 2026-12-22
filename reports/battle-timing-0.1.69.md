# FFSeraph 0.1.69 - enemy rows and initial timing on the real encounter

2026-10-06. Starting HEAD **12c39690f59d3a2ca704b424d1e9b78a7d7feed6**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-timing-0.1.69.md`. Final chat records
it too. No push. FFOracle and FFSmith remain read-only, unstaged and uncommitted.

## Live start and exact retained end

Start **frame4274 / Map300 / generation9 / game4 before CheckEnemyPosition**,
source62862. End same frame/map/generation/game, **before ReserveBGM**,
source62864. Original order: appearance, CheckEnemyPosition, SetStartATB.
The already-requested formation150 encounter and field owners are continued.
No synthetic start, extra tick, skipped instruction or premature main script.

Last field source still **4238 / common257 / block11 / payload406 / opcode0x50**,
packet `5001000001000101000201000301000401000501000600`, operands
**[150,0,0,2,31,18,2]**. This is initializer advancement within the same request,
not a new field PC. Interactive key timing can change displayed ticks.

## Native implementation and proven state

CheckEnemyPosition uses native actor home coordinates and bound model boxes.
Original indexed living-enemy scan, strict truncated right-edge comparison,
float32 tops, one-pixel margin and asymmetric outer-height lower-edge rule are
preserved. Absent/Stone/KO and party rows are preserved. Missing model ownership
or invalid conversion remains an explicit native guard.

InitBaseTimer, InitATBWait and SetStartATB preserve raw indexed party SPD
averages (including holes/KO/Stone), signed32 arithmetic, original counterattack
skip, boost/status expiry order, delay-percent threshold and initiative flag
precedence. Existing battleMyTimer is reused and verified as an isolated ARM
leaf. Exact effect/action-stage and actor cursors retain unsupported callees
without replaying counter decrements, prior resets or RNG. Production does not
supply dummy ownership handlers. Fixtures record only the same ClsWaitEffect /
SetStartAction hooks isolated by FFOracle, with exact action0x10/true operands.
The live roster needs neither hook.

Actual Sol actor0/member0/object31 remains level3/HP71/MP21/hand20/type2,
SPD12/row0, home/current400,80/facing1/pose0; **gauge0 / threshold1440**.
Enemy48 actor5/object30 remains level2/HP43/MP5/hand20/type2, SPD11,
home/current156,140/facing0; **front row0 / gauge1568 / threshold1568**.
Base12, delay100/100, start26 verify the forced sneak attack; **zero battle RNG**.
Both stacks=-1, clocks0, hidden scene objects, wait5/flags6, phase0,
escape_count0/escape_frames59/debt1/time90 survive. No movement or manager Exec.

All21 member owners, boot640 items/512 magic/645 monsters, actual model/image/
animation/menu/script1000 owners and native background12 survive. Only actors
0/5 are present; counts1/1, used pool order31,30/free30 and1024/256/512 pools
stay intact. Script reference1, hook0=-1, zero init frames, main108018/op09
deferred. Retained Map300 root/33 events and field actors survive: control
member0/actor125 hidden at tile1,2/pixel48,80/layer0/direction0; NPC0/1/2 remain
13,24 /13,1 /14,24. Bank0 var13=1,10/11/12=1/2/0,60=5, wallet300/0,
item418 stock0, field40004/next40100 survive. Rendering and retained retries
preserve complete BC words, models/clocks/calls, owners/pixel addresses,
allocator order and lifecycle.

Updated Opening Preview.cmd launches0.1.69, still showing a labelled stationary
inspection. B shows the captured actual field. The footer reports original
timing ready; saved stop diagnostics include base, gauges/thresholds and RNG.
Native object reveal, BGM, initializer tail/manager Exec, formation main script,
scheduler, combat, audio and field return remain pending. No Android raster/GL
or whole-InitBtl/action verification is claimed. Future battle return rebuilds
events; no old event script survives reload.

## Frozen authority, vectors and hashes

**FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96** remains gameplay
authority, battle-core handoff and battle_resolution sections8.5/8.19.
Consume only committed scheduler.py/status.py/action.py from that pin.
[Source manifest](battle-timing-source-manifest.json) records all three spec
hashes and five original function slice hashes. No moving sibling intake,
new vector file/family, AI/Fusion/win intake or changed expected output.

Existing unchanged isolated ARM records promoted only after full native replay:
**startatb12, basetimer6, atbwait12, timer8**. Complete images, member/unrelated
ownership, target lists/last-attacker handles, return, RNG and ordered hooks
match. Battle inventory measured **2,443 passing /0 failed /1,594 pending**;
field **920 /0 /3,085**,17 lossless transports. **All150 whole actions pending**.
Four grouped new source/native row/initiative/expiry/resume contracts and nine
existing isolated initiative comparisons remain separate from unique totals.

The eight fixture SHA-256s are unchanged:

| Fixture | SHA-256 |
| --- | --- |
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Original decompile SHA-256:
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
All field/event/source/retail/ARM/model pins and new executable/view hashes
are in [complete current fixture report](battle-timing-fixtures.json).
Newer sibling observed HEAD/status is recorded there and excluded from intake.
The historical0.16.2 review remains separately hashed review evidence. Neither
sibling nor its current expectations are changed. No new Opus research question.
Opening executable SHA-256:
**fe6b6f5f9687f6da09af425ea5b3dbf1a1a22ec2d486a278b3a3a81648b5c13d**.

## Validation and reproduction

Release build, **all54 CTest targets pass**, zero failures, **211.70 seconds**.
Retail **327 core /302 field /62 walking /792 collision /553 actor**, zero
failures; lifecycle68/0. Focused38 ARM comparisons and four grouped native
checks pass. Existing appearance/background/initiative/render/enemy/player/init
checks pass. No manually combined unique total is added. The first lifecycle
run caught the prior test's last-phase assertion still expecting appearance;
it now asserts rows/timing completion and original order, plus exact live
gauges. No FFOracle expected output was changed.

**257 frozen hash checks:252 implementation /5 prior review documents**;
allthree transport manifests unchanged. Both960x736 opening views inspected.
Working/staged diff checks pass. The stop-report UI was rebuilt separately
after adding its timing diagnostic; screenshots validate that final executable.

*Stationary actual battle assets (capture kept locally, not in Git).*

*Retained real Map300 stage (capture kept locally, not in Git).*

Evidence: [Release/CTest/retail](battle-timing-build.log),
[final UI build](battle-timing-preview-build.log),
[focused contracts](battle-timing-contract-tests.log),
[live lifecycle](battle-timing-lifecycle.log), [hash audit](battle-timing-hash-check.log),
[battle inventory](battle-timing-battle-inventory.log),
[field inventory](battle-timing-field-inventory.log),
[battle stop](battle-timing-preview-stop.txt), [field stop](battle-timing-field-preview-stop.txt).

From FFSeraph, using the existing frozen snapshots:

```powershell
python -B tools/export_battle_timing_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_timing_tests.exe build/oracle/battle_oracle_vectors.fov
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
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-timing-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-timing-field-preview.png --battle-view 0 --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_timing.py
git -c core.safecrlf=false diff --check
git -c core.safecrlf=false diff --cached --check
```

Capture each output in matching build/battle-timing-*.log before running the
auditor. contract-tests.log combines the eight focused executables above.
After each preview, copy build/Release/opening-preview-last-stop.txt to its
matching build/battle-timing-*-stop.txt. Exporter reads committed Git objects;
it cannot import the dirty/current FFOracle tree.

Changed files: src/battle_timing.cpp/.h, field_story.cpp/.h, battle_models.h
comment, main.cpp/narration_preview.cpp; CMake version/target; new timing tests/
fixture adapter and existing oracle/live/render tests; source exporter/auditor;
current HANDOFF/README/PROGRESS/CHANGELOG/CONFORMANCE/reconciliation/battle/
narration docs; source/fixture reports, this report, logs/views/stops and
reports/commit-0.1.69.txt. Exact list: `git show --stat <checkpoint>`.

Next recommended: **ReserveBGM and remaining InitBtl tail/manager execution**,
then original phase0/reveal/formation monitor. Ordinary native implementation,
no new Opus question. Original battle UI or effect-variant parser correction
remain alternatives; user chooses before another milestone.
