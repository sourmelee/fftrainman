# FFSeraph 0.1.71: original battle fade-in on the live opening

2026-10-07. Starting HEAD **69d64cc9db5fa1e3f45bb17eaee739f3030385db**, clean. Ending HEAD is the local checkpoint
containing this report; reproduce the exact hash with
`git log -1 --format=%H -- reports/battle-fade-0.1.71.md`. The final chat records
both hashes. No push; FFOracle and FFSmith were read-only throughout.

## Actual corridor and retained instruction

Start **frame4275 / Map300 / generation9 / game4**, before the next BattleScene
caller/source62647, current/requested0/1. Native InitBtl already returned1 at4274.
Execute ten original state1 frames4275..4284, then the caller at4285 adopts2 and
stops **immediately before BattleMain/source62697**. End current/requested2/2,
scene counter11, fade timer/substate/alpha6df0..6dfb zero; phase6dfc remains0.
No BattleMain callee or key-trigger check following it executes.

The field event has no new PC: its last request remains **4238 / common257 /
block11 / payload406 / opcode0x50**, packet
`5001000001000101000201000301000401000501000600`, operands **[150,0,0,2,31,18,2]**.
No synthetic scene, encounter, skipped instruction or early formation main.
These exact frames use the scheduled confirmations below; interactive timing
can change the displayed tick. All previous real Map101/100/200/1/300 transitions
and opening provenance remain covered by the same lifecycle regression.

## Native systems implemented

1. BattleScene caller: increment7dbc based on the old current state (except5),
   ReserveSoft0,0, adopt a different requested state, clear6df8u32/6df0u64.
2. State1: increment the fade timer; gray=floor(step*255/10) for1..9,255 at10;
   request2 at10 without same-frame adoption. Present actors with nonnull object
   get cached object+d4 color: side0 white, others RGB gray/alpha min(gray+128,255).
   Base color44, active/release/update/model visibility and manager clocks remain
   separate. Static draw reads cached color; animated parts multiply key/cached
   channels with integer division255.
3. Original outer-frame PaletteSync after completed MainFunc, including the
   returned initializer frame. State1 does not execute PaletteExec or field tail,
   BattleMain, waits, ATB, scripts, effect/particle/animation/object managers.
4. Original CalcEnemyGroup row check/reset/indexed group scan. Five pairs are
   reset; ordinary living enemy IDs group into those slots, excess distinct IDs
   are dropped, special state-bit16 actors append id223. Preserve the original
   sixth-pair8194/8198 alias (including upper hand-pointer word) when five ordinary
   groups plus specials are present. Missing/nonfinite row geometry is retained
   before partial writes. Actual enemy48 produces48/1 and four-1/0 pairs; its
   hand-item handle21 is preserved.
5. Desktop startup art draws original background zoom/alpha, cached actor tint
   and white screen overlay floor((10-step)*255/10). Original DrawEnemyParamWindow
   mutates groups; native gameplay prepares that exactly once after sync on each
   completed fade frame, independent of repaint. This is an explicit native
   frame policy, not a claim of arbitrary Android skipped-draw cadence parity.

The reached other effects, particles, standalone animations and screen layers
are empty. Full original battle windows/menu/status presentation is still
unported: default nonzero full-scene drawing rejects explicitly, while labelled
setup/startup inspection draws the installed real art. Source state0 stays
white. This milestone does not claim full BattleDraw, Android GL pixel parity,
whole ARM BattleScene or whole ARM InitBtl verification.

## Story, actor, party and resource state proven

| State/owner | Actual retained value |
| --- | --- |
| Sol | same member0/actor0/object31, level3 HP71 MP21 SPD12, image13/palette0/animation0/texture14 |
| Enemy | enemy48/actor5/object30, level2 HP43 MP5 SPD11, image532 to fldchr20_0/animation2/texture19 |
| Placement | Sol home/current/cached400,80,0/flip1; enemy156,140,0/flip0; no movement |
| Timing | Sol0/1440, enemy1568/1568/front row, base12, wait5/flags6, phase0, escape59/debt1, RNG0 |
| Managers | used objects31,30/free30; clocks and execution counts1,1, templates0; standalone/effect/particle pools unchanged |
| Color/groups | both cached colors white at final step; base colors preserved; enemy group48/1, four-1/0; cached hand handle21 |
| Background/script | installed texture12/btlbg0_0/650x398; script1000 record108010/hook0=-1; main108018/op09 deferred |
| Native scene | same original widgets, model/image owners and effect pools; only actors0/5 present; active and non-auto-release |
| Persistent state | same21 New Game member owners,640 items/512 magic/645 monsters; wallets300/0; item418 stock0 |
| Field state | same Map300 root/33 events, actors/banks, generation9 and captured stage; saved player1,2/layer0/direction0, caller variable60=5 |
| Sound | BGM31,false reserved; playback/restart unknown, no audio claim |

All ten real fade frames have read-only raster comparisons. Retained retry and
painting preserve complete BC, persistent member images, field actors/event root,
model/image addresses, used-list order, lifecycle work and RNG. The final caller
cannot repeat. No event script survives the eventual battle-return reload.

## Frozen FFOracle checkpoint, vector inventory and hashes

Implementation handoff remains **FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96** with
its pinned event-VM/battle-core contracts and canonical specs. No new vector file
or family was imported; all expected outputs and three lossless import manifests
are unchanged. Battle **2443 passing /0 failures /1594 pending**; field
**920 /0 /3085 over17 transports**. All150 whole actions remain pending.

Ten original caller/draw/group/color source slices are pinned in
[battle-fade-source-manifest.json](battle-fade-source-manifest.json). The full
decompile hash remains
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
Previously frozen committed start.py remains
**4e9348443bd6583dc781572abf911aedc341d453691a6f0cf3d3e0e58b26f1de**.
All field/spec/model/resource/ARM/source pins remain in
[battle-fade-fixtures.json](battle-fade-fixtures.json).

| Frozen fixture | SHA-256 |
| --- | --- |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |

Observed sibling FFOracle **b962eb16829c730d346c5604513eac674957430d/0.16.2** clean and
FFSmith **75412626fc4f715e4b668ff6e5d566b621e70df4** clean. Both are excluded from new gameplay
intake; neither was edited, staged, committed or pushed.

## Validation and limits

Release build and **all56 CTest targets passed**, zero failures, **212.06 seconds**.
Retail327 core/302 field/62 walking/792 collision/553 actor checks; lifecycle68/0.
Five new grouped source/caller/fade/group/color contracts stay separate from ARM
records. Previous38 isolated ARM timing and nine init-status records still pass
unchanged. Source/code review found no blocking defect in the reached path.
**285 frozen manifest hash references** verify:280 implementation/5 historical
review references. This is not a unique input or gameplay test count.
No combined unique gameplay count is inferred.

Capture tools extract the one completed CTest run rather than rerun its passing
contracts. The collector's Windows CRLF parser initially rejected a passed test
section; correcting the evidence parser allowed capture. No native test failed
and no code/expectation changed after the green Release run. Both final960x736
views and the frame4278 intermediate fade were visually inspected. Working and
staged `git diff --check` pass. Opening executable SHA-256: **42d0b4b122326f13b5fd6fbca868670f627f78db3bc81e6230383e9f478fda8a**.

Evidence: [build/retail](battle-fade-build.log), [focused contracts](battle-fade-contract-tests.log),
[live lifecycle](battle-fade-lifecycle.log), [hash audit](battle-fade-hash-check.log),
[battle inventory](battle-fade-battle-inventory.log), [field inventory](battle-fade-field-inventory.log),
[full story rendering](battle-fade-story-render.log), [captions/depth](battle-fade-story-presentation.log),
[final battle stop](battle-fade-preview-stop.txt), [final field stop](battle-fade-field-preview-stop.txt).
The render corridor records4287 read-only calls; captions retain755 slot draws/
193 mode0 and1122 opaque knight-pixel comparisons, separate observations.

*Mid-fade at4278 (capture kept locally, not in Git).*

*Final battle art at4285 (capture kept locally, not in Git).*

*Original retained Map300 at4285 (capture kept locally, not in Git).*

## Reproduction and next task

From FFSeraph in PowerShell:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-fade-build.log
./tools/capture_battle_fade_validation.ps1
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/export_battle_fade_source.py
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/verify_battle_fade.py
```

The collector uses actual retail files and confirmations at533,700,800,1360,2000,
2200,3000,3200,3600,3800,4000,4200. The final snapshots run to requested tick5000
and stop exactly4285; the intermediate request is4278. B selects the captured
field raster. The normal launcher uses the updated Release executable.

The next unsupported call is **BattleMain/source62697**, with its first callee
**MenuWidget::Update/source62935**. This is ordinary native implementation from
existing source/contracts, with no genuinely new Opus semantic question.
Recommended next milestone is input/menu and initial five-frame wait execution,
then formation monitoring. Original battle status-window/menu drawing first is
a reasonable alternative; let the user choose before another milestone.
Script1000, playable first turn, actions, audio and field return remain pending.

## Files changed

- [CHANGELOG.md](../CHANGELOG.md)
- [CMakeLists.txt](../CMakeLists.txt)
- [HANDOFF.md](../HANDOFF.md)
- [README.md](../README.md)
- [docs/BATTLE_FADE.md](../docs/BATTLE_FADE.md)
- [docs/BATTLE_RENDER.md](../docs/BATTLE_RENDER.md)
- [docs/BATTLE_STARTUP.md](../docs/BATTLE_STARTUP.md)
- [docs/CONFORMANCE.md](../docs/CONFORMANCE.md)
- [docs/FFORACLE_RECONCILIATION.md](../docs/FFORACLE_RECONCILIATION.md)
- [docs/NARRATION.md](../docs/NARRATION.md)
- [docs/PROGRESS.md](../docs/PROGRESS.md)
- [reports/battle-fade-0.1.71.md](../reports/battle-fade-0.1.71.md)
- [reports/battle-fade-battle-inventory.log](../reports/battle-fade-battle-inventory.log)
- [reports/battle-fade-build.log](../reports/battle-fade-build.log)
- [reports/battle-fade-contract-tests.log](../reports/battle-fade-contract-tests.log)
- [reports/battle-fade-fade-tests.log](../reports/battle-fade-fade-tests.log)
- [reports/battle-fade-field-inventory.log](../reports/battle-fade-field-inventory.log)
- [reports/battle-fade-field-preview-stop.txt](../reports/battle-fade-field-preview-stop.txt)
- [reports/battle-fade-field-preview.log](../reports/battle-fade-field-preview.log)
- [reports/battle-fade-field-preview.png](../reports/battle-fade-field-preview.png)
- [reports/battle-fade-fixtures.json](../reports/battle-fade-fixtures.json)
- [reports/battle-fade-hash-check.log](../reports/battle-fade-hash-check.log)
- [reports/battle-fade-lifecycle.log](../reports/battle-fade-lifecycle.log)
- [reports/battle-fade-mid-preview.log](../reports/battle-fade-mid-preview.log)
- [reports/battle-fade-mid-preview.png](../reports/battle-fade-mid-preview.png)
- [reports/battle-fade-preview-stop.txt](../reports/battle-fade-preview-stop.txt)
- [reports/battle-fade-preview.log](../reports/battle-fade-preview.log)
- [reports/battle-fade-preview.png](../reports/battle-fade-preview.png)
- [reports/battle-fade-source-manifest.json](../reports/battle-fade-source-manifest.json)
- [reports/battle-fade-story-presentation.log](../reports/battle-fade-story-presentation.log)
- [reports/battle-fade-story-render.log](../reports/battle-fade-story-render.log)
- [reports/commit-0.1.71.txt](../reports/commit-0.1.71.txt)
- [src/battle_fade.cpp](../src/battle_fade.cpp)
- [src/battle_fade.h](../src/battle_fade.h)
- [src/battle_models.h](../src/battle_models.h)
- [src/battle_render.cpp](../src/battle_render.cpp)
- [src/battle_render.h](../src/battle_render.h)
- [src/battle_startup.cpp](../src/battle_startup.cpp)
- [src/field_story.cpp](../src/field_story.cpp)
- [src/field_story.h](../src/field_story.h)
- [src/main.cpp](../src/main.cpp)
- [src/narration_preview.cpp](../src/narration_preview.cpp)
- [tests/battle_fade_tests.cpp](../tests/battle_fade_tests.cpp)
- [tests/battle_render_tests.cpp](../tests/battle_render_tests.cpp)
- [tests/field_map_lifecycle_tests.cpp](../tests/field_map_lifecycle_tests.cpp)
- [tests/field_story_presentation_tests.cpp](../tests/field_story_presentation_tests.cpp)
- [tests/field_story_render_tests.cpp](../tests/field_story_render_tests.cpp)
- [tools/capture_battle_fade_validation.ps1](../tools/capture_battle_fade_validation.ps1)
- [tools/export_battle_fade_source.py](../tools/export_battle_fade_source.py)
- [tools/verify_battle_fade.py](../tools/verify_battle_fade.py)
