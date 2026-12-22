# FFSeraph 0.1.66 — initiative on the actual opening encounter

2026-10-06. Starting HEAD **06940e23c67c6a6e817351294368590d7e01d6aa**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-initiative-0.1.66.md`. The final chat
also records it. No push. FFOracle/FFSmith are read-only and never staged.

## Live advancement and retained boundary

Start: **frame4274 / Map300 / generation9 / game4 before InitBtlStatus**,
original source62831. End: same frame/map/generation/game, **before native
battle background load**, original source62835–62838. InitBtlStatus and caller
ambush debt now execute in order after enemy creation. This advances within the
same initializer frame; no synthetic destination, skipped call or extra tick.

Last field request remains4238/common257/block11/payload406/opcode0x50,
packet `5001000001000101000201000301000401000501000600`, operands
**[150,0,0,2,31,18,2]**. Original phase0, script1000, forced start26,
encounter flags10, background0/palette0/BGM31/Auto-off and return3/Map300 remain.
Interactive confirmations can change displayed ticks; provenance is unchanged.

Sol actor0/member0 is level3; enemy48/actor5 is level2. Original time unit90 and
ratio170 produce **escape_frames59** at BC+7e88. Forced low-four bits suppress
initiative rolls: **zero RNG draws**. The caller sees flags&6 and copies enemy
count1 to **enemy_turns1** at BC+7e80. Escape count+7e84 stays0. The later phase
store at62869 does not execute. Lifecycle order is enemiesComplete →
InitBtlStatus.complete → InitBtl.ambushDebt, once only.

Pending native background ownership is separate from the existing UI-owned
read-only grassland preview. Shared texture12 remains uninstalled. No field
effect reset, script1000 execution, appearance, CheckEnemyPosition, SetStartATB,
BGM reservation, initializer tail, battle tick, combat or field return is claimed.
No event script is allowed to survive the future battle-return reload.

## Native behavior and state proven

Present enemy5–12 and first five party slots contribute signed32 level sums,
including KO/Stone; holes are preserved. Averages truncate toward zero and floor
to1. Boss/class+a4 and low-four start bits suppress rolls. Other encounters use
the original256/256/100 divisors, threshold, preemptive/sneak/back boundaries,
indexed cancellation order and first-success break. Unrelated flag bits survive.
Cancellation reads persistent member+158/+15c through actor+8's portable handle
into the same roster. Missing member ownership stops explicitly at the original
dereference path; it is never interpreted as a zero modifier. Nonbinary presence
and party counts beyond five are native guards, not original recovery behavior.

The ratio clamps64..512 after signed32 shift/division. Level sums and time-unit
product wrap32 explicitly; no C++ signed-overflow dependency. InitBtlStatus can
change only+7de8/+7e88; caller debt only+7e80 when flags&6. Actors and members do
not change. Tests compare the entire BC image and complete actor/member images.

The live regression retains the same21 persistent member owners,640 item/512
magic/645 monster definitions, battle script/menu owners, existing field root
and33 Map300 events. Sol HP71/MP21/hand20/type2 owns object31, texture14/image13/
animation0. Enemy48 HP43/MP5/SPD11/hand20/type2 owns object30, texture19/image532→
fldchr20_0/animation2, center156,140. Counts1/1, only actors0/5 present; both
objects remain invisible and both clocks phase0. Pool order31,30/free30 and
separate1024/256/512 pools remain intact. No presentation mutation or RNG draw.

Field actor125/member0 remains hidden at tile1,2/pixel48,80/layer0/direction0;
NPC0/1/2 retain13,24 /13,1 /14,24. Bank0 variables13=1,10/11/12=1/2/0,60=5;
wallets300/0, item418 stock0, field current40004/next40100. Retry preserves all
field/scene/script/menu/model/image/pool/lifecycle owners and words.

Opening Preview.cmd runs the updated0.1.66 build. The footer says initiative
is ready and appearance/combat are pending. B still switches between stationary
battle art and the captured real opening stage; neither view executes appearance.
Stop details are saved after closing. Both views are generated from the actual
opening and visually inspected in this milestone.

## Frozen authority, vectors and evidence classification

FFOracle **0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96** is authority.
Use frozen battle-core handoff, canonical battle_resolution§8.10.2/§8.19,
committed escape.py and original source. The new intake is **only escape.py**
from that committed Git object into an ignored build snapshot. No moving dirty
tree, AI/Fusion/win intake or changed fixture expectation. Opus research is consumed.

Existing action fixture **f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228**
contains nine init-driver records (indices2,62,70,108,111,112,118,138,148).
These pass as **isolated InitBtlStatus scalar/RNG/complete actor/member evidence**.
Expected actor/member outputs are byte changes applied to original input images,
not new sparse images. Whole-action auxiliary hooks, frames, queues, screen and
presentation are not replayed. Thus **all150 whole actions remain pending**.
Two grouped native contracts cover roll thresholds, forced/boss cases, bit4,
cancellation order/strict comparisons, holes/statuses, missing owners, empty and
negative levels, zero/negative time, signed overflow, clamps and full-image
preservation. They are not additional unique ARM vectors.

Measured inventories remain **battle2,405/0/1,632** and **field920/0/3,085**
across17 lossless transports. New vector families imported: none. Allthree
transport manifests remain byte-equivalent to the previous checkpoint.
The initial new adapter used the wrong root name/assumed every record had a
driver, then treated byte changes as full images. Those adapter errors were
repaired without changing original expectations; final validation was rerun.

Pinned original decompile SHA-256:
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
Committed escape.py SHA-256:
**eed03c2703a934ed61c776132ceae231d1ec2f4aa24029d00232d2f6c160b6d1**.
InitBtlStatus source78543–78752 SHA-256:
**3b12e5d86caebff892a2eb02b8256916fcbb8c446e73ed417be53471b263d144**.
Caller source62755–62880 SHA-256:
**b2bd96890dd993e92ed2d4d1f0330fb6ff1b54a3e51d436aa9499269eada1cb2**.
The six gameplay/two effect and all17 field fixture hashes, existing asset/ARM
pins, executable/screenshot hashes, observed sibling HEAD/status and measured
inventories are recorded in [complete fixture audit](battle-initiative-fixtures.json).
Frozen inputs remain distinct from newer sibling state, which is excluded.

Observed FFOracle HEAD **b962eb16829c730d346c5604513eac674957430d**, clean,
and FFSmith HEAD **75412626fc4f715e4b668ff6e5d566b621e70df4**, clean.
Neither is consumed or modified. Opening executable SHA-256:
**147f2e7c0ceb9f7409a8c51e28d4d3c3207f752957acede7935ae034f6c419dd**.

| Frozen fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

## Validation and reproduction

Release build and **all51 CTest targets pass**, zero failures, **220.82 seconds**.
Retail checks: **327 core /302 field /62 walking /792 collision /553 actor**,
zero failures. Live map lifecycle remains68/0. Nine isolated ARM init-driver
comparisons/two grouped initiative checks and existing render/enemy/player/init
suites pass. No manually inferred unique-case total is added to gameplay counts.
**234 frozen hash verifications** pass: previous231 checks plus committed spec
and two source function slices. Allthree transport manifests are unchanged.
Working/staged diff checks are green. Both960x736 preview views are inspected.
The first full run's only failure was the new fixture adapter; all existing50
targets passed. Corrected final full Release/retail validation is the green run.

*Battle art after initiative setup (capture kept locally, not in Git).*

*Same retained Map300 stage (capture kept locally, not in Git).*

Saved evidence: [build/CTest/retail log](battle-initiative-build.log),
[focused checks](battle-initiative-contract-tests.log),
[live lifecycle trace](battle-initiative-lifecycle.log),
[hash audit](battle-initiative-hash-check.log),
[battle inventory](battle-initiative-battle-inventory.log),
[field inventory](battle-initiative-field-inventory.log),
[battle preview stop](battle-initiative-preview-stop.txt),
[field preview stop](battle-initiative-field-preview-stop.txt).

Run from FFSeraph with the existing frozen snapshots (capture outputs into the
matching build/battle-initiative-*.log files when running the audit):

```powershell
python -B tools/export_battle_initiative_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_initiative_tests.exe build/oracle/action_oracle_vectors.fov
./build/Release/seraph_battle_render_tests.exe tests/fixtures/battle_background_source.txt ../Android/proper_obb
./build/Release/seraph_battle_enemy_tests.exe tests/fixtures/battle_enemy_position_source.txt ../Android/proper_obb
./build/Release/seraph_battle_player_model_tests.exe tests/fixtures/battle_player_appearance_source.txt ../Android/proper_obb
./build/Release/seraph_battle_init_tests.exe build/oracle/command_oracle_vectors.fov tests/fixtures/battle_init_source.txt ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-initiative-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-initiative-field-preview.png --battle-view 0 --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_initiative.py
git -c core.safecrlf=false diff --check
git -c core.safecrlf=false diff --cached --check
```

Changed files: native initiative leaf/header and once-only host state; CMake
version/target; live/render/focused tests; preview labels/stop telemetry; frozen
spec/source manifests and audit/export tools; current handoff/progress/changelog/
README/conformance/reconciliation/scene/init/model/render/narration docs; this
report, captured logs/views/stops, full pins and GitHub Desktop comment. Final
exact list is available with `git show --stat <checkpoint>`.

Next recommended task: native background resource ownership, then actual
script1000/appearance in original order. Alternative: battle status panel work.
Both are ordinary implementation; **no new Opus semantic blocker**. Wait for
the user's next choice before another milestone.
