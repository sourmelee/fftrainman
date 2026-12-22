# FFSeraph 0.1.70 - complete InitBtl on the real opening encounter

2026-10-07. Starting HEAD **13c25c2e34f863daa64d0aa8a1fb42a6ada8c36f**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-startup-0.1.70.md`. Final chat records
the exact ending HEAD. No push. FFOracle and FFSmith were read-only throughout.

## Live start, implementation and exact ending boundary

Start **4274 / Map300 / generation9 / game4 before ReserveBGM**, source62864.
The actual formation150 InitBtl now executes its remaining tail and **returns1
at4274**. The host advances once. End **4275 / Map300 / generation9 / game4 before
the next BattleScene caller begins**, source62647; the next unimplemented
state1 fade-in mutation is62667. Current/requested scene states remain **0/1**:
the next caller has not adopted the request or reset its state counters.

Last field source remains **4238 / common257 / block11 / payload406 / opcode0x50**,
packet `5001000001000101000201000301000401000501000600`, operands
**[150,0,0,2,31,18,2]**. No new field PC, synthetic scene/encounter, skipped
instruction or early formation main body. Interactive confirmation timing can
change displayed ticks; these exact frames use the reproducible scheduled keys.

Original tail order is implemented directly:

1. Shared SoundCtrl ReserveBGM31,false: mode0, byte1c clear, restart/playback
   explicitly unknown until the sound platform supplies playback state. Preserve
   the field map track, SE reservation and fade. This does not play audio.
2. Clear6e08, request state1 at6dec, clear6e00..6e07, set6dfc to
   `(startFlags & 7)==0`. Forced start26 leaves phase0; current6de8 stays0.
3. Restore allocation-list category after its original category5 scope. Scene
   initialization and InitBtl have separate balanced scopes; native tag1/depth0
   survives. Tags are metadata; actual C++ resource ownership is retained.
4. Execute the standalone animation manager. The actual used list is empty.
5. Execute the shared object manager in used-list order **31 then30**. Resolve
   native actor/model owners, cache stationary position+offset/facing before
   movement, advance enabled embedded animations and increment execution work.
   Each actual embedded phase and object counter changes **0 to1**. Enemy source
   template controllers are not standalone allocations and stay at phase0.
6. Return1 and end caller state0. The caller's ReserveSoft0,0 is recorded; its
   preceding frame increment is cleared again by InitBtl, as original.

Stage cursors preserve preceding sound/scalar/tag work if a later manager is
unsupported. Whole-list preflight avoids partial native object ticks on retry.
Nonempty standalone animation ownership, unbound/duplicate object owners,
nonfinite state and moving objects remain explicit manager boundaries. This
proves the stationary neutral transform/clock path reached here; general cached
color/rotation/scale changes and movement are not claimed.

## Source correction and proven owners

Earlier milestones misnamed object byte18 as visibility. Player/enemy setup
writes object18..19 as0x100; byte18 grants automatic release, byte19 is active.
Original release, object manager and sprite-manager functions establish this
distinction. Embedded animation byte1e separately controls drawing. Native
autoRelease=false/active=true/model.visible=true now represents the actual
setup. There is no fabricated later reveal store. Historical hidden-object
wording is explicitly superseded in current docs, without rewriting old reports.

Original BattleSceneDraw state0 fills white and does not call BattleDraw. The
labelled stationary art inspection separately reads the real installed owners;
painting does not execute game ticks. Its actors remain5,0 in sprite priority
order, with texture19/14 and actual cached positions/facing. B shows the captured
Map300 raster. The saved stop report records initializer result and manager work.

Proven retained state:

| Owner/state | Actual value |
| --- | --- |
| Sol | member0/actor0/object31; level3 HP71 MP21 SPD12; texture14 image13/palette0/animation0 |
| Enemy | enemy48/actor5/object30; level2 HP43 MP5 SPD11; texture19 image532 to fldchr20_0/animation2 |
| Position/facing | Sol400,80,0/flip1; enemy156,140,0/flip0; current equals home, no movement |
| Manager work | standalone used0; object used31,30/free30; phases1,1/counters1,1; enemy template phase0 |
| Initial timing | base12; Sol0/1440; enemy1568/1568; enemy row0; wait5/flags6 |
| Initiative | start26/sneak attack; phase0; escape59; ambush debt1; time90; RNG0 |
| Background/script | native texture12 btlbg0_0/650x398; script1000 record108010/hook0=-1; main108018/op09 deferred; refs1/top=-1 |
| Scene owners | original menus/widgets/script/effect pools/models/image owners persist; only actors0 and5 present |
| Persistent provenance | same21 New Game members;640 items/512 magic/645 monsters; wallets300/0; item418 stock0 |
| Field provenance | same Map300 root/33 events, actors/banks and captured raster; generation9; saved player1,2/layer0/direction0; caller variable60=5 |

Repeated retained calls and painting preserve complete BC, field actors, event
roots, member images, image/animation addresses, pool order, lifecycle and RNG.
No old event script may survive the eventual battle-return reload; that path is
still pending.

## Frozen authority and unchanged inventories

Gameplay remains FFOracle **0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96**.
Reuse the previously frozen committed start.py SHA
**4e9348443bd6583dc781572abf911aedc341d453691a6f0cf3d3e0e58b26f1de**.
Original decompile SHA
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
[Seventeen startup/source slices](battle-startup-source-manifest.json) and
[complete inputs/pins](battle-startup-fixtures.json) record the authority.
No new vector family is imported, no expected output changes and no pending
family is promoted by source/native checks. Whole-InitBtl ARM verification is
not claimed. The complete initializer claim is limited to this real formation.

| Frozen fixture | SHA-256 |
| --- | --- |
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Measured battle inventory **2443 passing /0 failures /1594 pending**;
field **920 /0 /3085 across17 lossless transports**. All150 whole actions remain
pending. Prior38 isolated ARM timing records, nine isolated init-status records
and existing source/resource contracts still pass. Five new grouped category/
BGM/tail/manager/resume contracts are separate source/native evidence.

Observed FFOracle **b962eb16829c730d346c5604513eac674957430d /0.16.2**, clean;
excluded from gameplay intake. FFSmith **75412626fc4f715e4b668ff6e5d566b621e70df4**,
clean; neither sibling was edited, staged, committed or pushed.

## Validation, changed files and reproduction

Release and **all55 CTest targets pass**, zero failures, **203.55 seconds**.
Retail **327 core /302 field /62 walking /792 collision /553 actor**, zero
failures; lifecycle68/0. **275 frozen hash checks:270 implementation/5 prior
review docs**; allthree transport manifests unchanged. Both960x736 final preview
images inspected. Working/staged diff checks pass. No manually combined unique
gameplay total is inferred. The initial full run found two drawing regressions
still expecting the old exception/frame; updating those native boundary
assertions and rebuilding made the full rerun green. No FFOracle expectations
changed. Read-only source review found no blocking defect in this live path.

Opening executable SHA-256: **345650afb2512dadfb70f96fb41fae608f068b36d393ae82a1c9e97e278718a8**.

Implementation changes: battle_startup.h/.cpp; battle_init.h/.cpp;
battle_enemy.h; battle_models.h; battle_render.cpp; field_runtime.h/.cpp;
field_battle.h; field_story.h/.cpp; narration_preview.cpp/main.cpp; CMakeLists.
Focused/new regressions: battle_startup_tests.cpp, existing player/enemy/render/
map-lifecycle tests and complete-opening drawing/presentation tests. Evidence:
export_battle_startup_source.py/verify_battle_startup.py, source/fixture manifests,
logs/stop reports/images and this report. Current HANDOFF/README/PROGRESS/
CHANGELOG, conformance/reconciliation, narration and relevant battle ownership
docs are reconciled; historical checkpoint sections remain historical.

*Stationary actual battle assets (capture kept locally, not in Git).*

*Retained actual Map300 stage (capture kept locally, not in Git).*

Evidence: [Release/CTest/retail](battle-startup-build.log),
[focused contracts](battle-startup-contract-tests.log),
[live lifecycle](battle-startup-lifecycle.log), [hash audit](battle-startup-hash-check.log),
[battle inventory](battle-startup-battle-inventory.log),
[field inventory](battle-startup-field-inventory.log),
[battle stop](battle-startup-preview-stop.txt), [field stop](battle-startup-field-preview-stop.txt).

Run from FFSeraph using the already frozen snapshots:

```powershell
python -B tools/export_battle_startup_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_startup_tests.exe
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
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-startup-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-startup-field-preview.png --battle-view 0 --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_startup.py
git -c core.safecrlf=false diff --check
git -c core.safecrlf=false diff --cached --check
```

Capture output in matching build/battle-startup-*.log before running the auditor.
contract-tests.log combines the nine focused executables; copy each stop file
immediately after its snapshot run. [GitHub Desktop comment](commit-0.1.70.txt).

Next recommended milestone is **the original ten-frame state1 fade-in, caller
state adoption/drawing order, then BattleMain phase0 and formation monitoring**.
This is ordinary native implementation using existing contracts, with no new
Opus research question. Battle UI or the already identified effect-variant
parser correction are reasonable alternatives; user chooses before the next
milestone. Audio, commands/combat and field return remain pending.
