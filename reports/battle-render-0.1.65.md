# FFSeraph 0.1.65 — battle rendering preparation on the actual opening

2026-10-06. Starting HEAD **4f83d52bb8e8bf171114f6b323326269582f8b35**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-render-0.1.65.md`. The final chat also
records it. No push. FFOracle and FFSmith remain untouched and never staged.

## Starting and ending live boundary

Both are **frame4274 / Map300 / generation9 / game4 before InitBtlStatus**,
original source62831. The user explicitly chose rendering preparation before
initiative implementation. This milestone makes the actual retained assets
reviewable; it does not execute the pending call or any later initializer phase.

Last serviced field request is frame4238 / common257 / block11 / payload406 /
opcode0x50, bytes `5001000001000101000201000301000401000501000600`, resolved
operands **[150,0,0,2,31,18,2]**. Both Windows snapshot modes run the actual
New Game corridor to this same boundary, without creating a destination fixture.
Interactive input changes ticks, as in the user's earlier3277; the encounter
provenance is unchanged. No new field opcode or FFOracle vector family is ported.

## Visible result and ownership

Opening Preview.cmd now shows **Battle art preview (gameplay paused)** when the
real encounter stops after actor creation. It displays the requested grassland
background and loaded Sol/enemy48 sprites. **B** switches to the captured real
field scene. R restarts; Esc closes. The footer explains that appearance and
combat remain pending. No live battle command menu or fake combat bars are added.

*Native battle art view (capture kept locally, not in Git).*

*Same retained field view (capture kept locally, not in Git).*

UI-owned preparation decodes exact **btlbg0_0.png**,650x398, once. It does not
install shared texture12, mutate BattleClass or call InitBtl's background load
out of order. Requested missing palettes never fall back. The original image
load still occurs after InitBtlStatus in the initializer. Preparation errors
retain the gameplay stop and show their specific rendering diagnostic.

The actual controllers retain **enemy48/actor5/object30/texture19**, model532→
fldchr20_0/palette0/btlanm_sp entry2, and **Sol/actor0/member0/object31/texture14**,
image13/palette0/btlanm_sp entry0. Parsed parents and independent image lists
are the existing native owners, not copied/fabricated replacement actors.

The current three drawing commands are:

| Draw order | Native owner | Source rectangle | Destination rectangle | Flip |
|---|---|---|---|---|
| 1 | UI background, requested texture12 key | 0,0,650,398 | -7,-7,654,398 | 0 |
| 2 | enemy actor5, texture19, priority1 | 1,151,48,48 | 132,116,48,48 | 1 |
| 3 | Sol actor0, texture14, priority2 | 1,151,48,48 | 376,56,48,48 | 0 |

Normal scene-visibility mode respects hidden native objects and draws only the
background. The labelled inspection mode projects stationary base anchors
**Sol(400,80), enemy(156,140)**. It does not install those positions into actors
or objects. Sol's actual base remains(0,80); original AppearBtlCharacter has not
run. Enemy's center is already the real initialized value. Script1000 could
later alter this layout and has not been executed or guessed around.

## Original source and native presentation scope

The frozen battle-core contract delegates MtxAnm/texture/menu presentation to
FFSeraph. The new headless drawing seam ports source rectangle/color geometry
and samples existing parsed animation/clock ownership:

- DrawBtlBg: width+4; centered integer origins truncating toward zero;
  phase1 clamped zoom; timer-based128..255 alpha; supplied shake offsets.
  No phase/timer/shake producer is executed by drawing.
- MtxAnmCtrl/MtxAnmData drawing: source X/Y, local part order/offsets,
  controller sequence/float phase, part flips/color and actor facing. Invalid
  sequence/sprite guards draw nothing; rotations and invalid bindings are explicit.
  Drawing does not require the controller Exec flag or advance its phase.
- MtxSpriteManager: visit the same object-pool insertion order and stable-sort
  ascending priority with strict-less-than comparison. Present actors bind by
  their original portable object handles. Start flag4 projects x→490-x and flips
  horizontal facing; this actual request does not set it.
- Flat CPU raster: clipping, pixel-center nearest sampling, palette multiply/
  add, part tint and alpha compositing on the640x384 logical canvas. The Windows
  adapter uniformly enlarges1.5x. Unsupported palette blends/rotations/transforms
  remain explicit. Active effect/particle/standalone-animation drawing stops.

App::setScreenRatio sets the shared XY scale to(1,1) for this640x384 viewport.
The previous sharedSizes marker is an association with this scale, not a size
list pointer. Neutral preparation is now connected; arbitrary original object/
controller transform graphs remain later work.

Converted PNGs lack original ICP logical-size/filter metadata. Measured PNG
pixel extents are used explicitly for desktop presentation when metadata is
absent. Original Android filtering, half-texel sampling and exact GL pixels are
not claimed. Neither whole BattleDraw nor whole InitBtl is ARM-verified here.
Effects, status icons, menus, screen layers, motion, appearance and audio remain
separate integration work. This is a stationary art preview, not a playable battle.

## Story, party and resource state preserved

The same real formation150/background0/palette0/BGM31/start flags26/encounter
flags10/Auto-off/script1000 survive. Player/enemy counts are1/1, only actors0/5
present. Sol retains HP71/MP21 and real hands20/0; enemy48 retains level2/HP43/
MP5/fixedSPD11/hands20/0. Neither original scene object is visible. Enemy has no
automatic timed status or setup RNG draw. Both controller clocks stay at phase0.

The object pool still owns31 then30, with30 free; separate animation/effect/
particle pools remain full1024/256/512. All21 member owners, actual640 item/
512 magic/645 monster tables, native scene/menu owners and reference-counted
bsc.dat remain unchanged. The captured Map300 raster survives old shared
texture release; released field payloads are still genuinely absent.

Map300 retains33 local events/one current root, existing field actors, shadow
and animation metadata. The same controlled actor125/member0 is hidden at
tile1,2/pixel48,80/layer0/direction0; NPC0/1/2 remain at13,24 /13,1 /14,24.
Bank0 variables13=1,10/11/12=1/2/0,60=5; wallets300/0; item418 stock0; current
field mode40004/next40100/return3/map300. The existing lifecycle regression
proves this retained provenance. Repeated battle/field drawing and retry do not
change BattleClass, all persistent member images, field actors, native controller
parents/bindings/calls/phases, object positions, pools, RNG or lifecycle count.

## Validation and evidence classification

Release build and **all50 CTest targets pass**, zero failures, **194.37 seconds**.
Retail regressions: **327 core /302 field /62 walking /792 collision /553 actor**,
zero failures. Existing relevant ARM suites remain green through full CTest.
The real map lifecycle regression remains68/0.

New evidence is **48 source-derived background cases**, zero failures, and
**three grouped native raster/controller/live contracts**, zero failures.
Tests cover clipping/stretch/flip/alpha/palette, controller sampling/offsets/
guards, actual background keys and native controller ownership, hidden normal
rendering, inspection draw order, repeated views and retained no-mutation retry.
These do not increase a unique ARM gameplay vector count. An initial new-test
inventory guard rejected an incorrect expected96 count; the exporter actually
has48 records. The guard was corrected to the measured48 and the full suite rerun.

Existing focused evidence is preserved:288 source enemy projections/two grouped
contracts;256 source appearance projections/three grouped contracts;six complete
InitBtl prefix source/timing comparisons/21 stores;30 complete ARM player ability
cases/two grouped contracts. Original expected fixture outputs stay unchanged.

Frozen native inventories stay **battle2,405 /0 /1,632** and **field920 /0 /3,085**
across17 lossless transports. All150 whole-action cases remain pending. No AI,
Fusion or win intake. Allthree transport manifests remain exactly unchanged.
**231 frozen hashes** pass: previous220 plus nine function slices, one background
asset and one new source projection. Working/staged diff checks are green.

Both native960x736 snapshots were generated and visually inspected. Both stop
at4274/Map300 before InitBtlStatus; the battle image shows original sprite art
and requested background, and the other shows the original captured field stage.
View-switch behavior is exercised through both rendering modes and snapshot
options; manual keyboard interaction is not claimed as a separate test.

## Frozen authority and exact hashes

Gameplay remains pinned to **FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. No new vector file is consumed.
Observed excluded sibling HEAD **13bdfe22995306303c211ccb1668dfe1193cd4b9** is clean.
FFSmith remains clean at **84ad817e88f707a06bf815e0eef85563752f7d9b**.
Both are read-only and untouched.

The six gameplay/two effect JSON pins remain:

| Fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Pinned source SHA-256:
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
New btlbg0_0.png SHA-256:
**11ecafaab3da0703bb223e4a3323885e34f43d1e20a7353474b7dafd16dac745**.
New48-case source projection SHA-256:
**b95696886c51a9e52129bd4133d36c86e25861979998639b67239e62b00faab5**.
Opening executable SHA-256:
**0c6ad656c105950f92f445526a7261a219b0f0081f32d153880e062d949d26fd**.
The complete prior field/ARM/asset pins, new nine source function ranges/hashes,
preview hashes and measured inventories are in [fixture audit](battle-render-fixtures.json)
and [new source manifest](battle-render-source-manifest.json).

## Reproduction

Run from FFSeraph in PowerShell, using the existing frozen snapshots:

```powershell
python -B tools/export_battle_render_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_render_tests.exe tests/fixtures/battle_background_source.txt ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-render-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-render-field-preview.png --battle-view 0 --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_render.py
git -c core.safecrlf=false diff --check
git -c core.safecrlf=false diff --cached --check
```

The audit requires freshly captured `build/battle-render-{build,contract-tests,
lifecycle,battle-inventory,field-inventory,preview,field-preview}.log` files.
The focused log additionally runs the existing enemy/player/init test commands
with their frozen fixtures and actual assets. Do not redirect evidence to old
historical report filenames or a moving FFOracle sibling fixture directory.

## Files changed and next step

Implementation: CMakeLists.txt; src/battle_render.h/.cpp; image_assets.cpp;
narration_preview.cpp; main.cpp. Focused evidence: tests/battle_render_tests.cpp;
tests/fixtures/battle_background_source.txt; tools/export_battle_render_source.py;
tools/verify_battle_render.py. Current documentation: HANDOFF.md, CHANGELOG.md,
README.md, docs/PROGRESS.md, CONFORMANCE.md, FFORACLE_RECONCILIATION.md,
FIELD_RUNTIME_RECONCILIATION.md, NARRATION.md, BATTLE_RENDER.md,
BATTLE_PRESENTATION.md, BATTLE_SCENE.md, BATTLE_PLAYER_MODELS.md,
BATTLE_ENEMY_SETUP.md. New reproducible report, logs, two PNGs, two stop reports,
source/fixture manifests and commit-0.1.65.txt live under reports/. Historical
reports remain unchanged. No pending fixture expected output was modified.

Next unsupported gameplay remains **InitBtlStatus**, before initiative/escape
setup. This is ordinary native implementation against the already frozen
FFOracle contract, not a new Opus research question. Thereafter preserve
original background/script1000/appearance/ATB/BGM ordering. Battles, results
and field return are not complete; eventual init_reload must rebuild every
event script. The user wants to choose the next milestone before work starts.
