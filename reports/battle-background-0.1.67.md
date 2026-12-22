# FFSeraph 0.1.67 — native background on the actual opening encounter

2026-10-06. Starting HEAD **dd659087a07e0052c0899504185f54f6f5ca30d2**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-background-0.1.67.md`. The final chat
records it as well. No push. Concurrent FFOracle and FFSmith work is preserved;
neither sibling is edited or staged.

## Live advancement and exact retained boundary

Start: **frame4274 / Map300 / generation9 / game4 before native battle
background load**, source62835–62838. End: same frame/map/generation/game,
**before AppearBtlCharacter**, source62861. The original pending formation150
request continues through background loading, field-element reset and the actual
formation initialization-hook gate, in original order. There is no synthetic
scene, skipped instruction, new tick or early main-body execution.

Last field request remains **4238 / common257 / block11 / payload406 / opcode0x50**,
packet `5001000001000101000201000301000401000501000600`, operands
**[150,0,0,2,31,18,2]**. Encounter flags10, forced start26, background0/palette0,
BGM31, Auto-off and return3/Map300 survive. The current call boundary is an
initializer function, not a new field opcode or script PC. Interactive key timing
can change displayed ticks without changing this provenance.

## Native ownership and script gate

After initiative/debt, the original calls ReadResourceImageForICP with
`btlbg0_0.dat`, texture12. FieldResources now disposes texture12 and its palette
work **before** invoking the existing image adapter, then retains the exact
background payload/key. Actual converted `btlbg0_0.png` is **650x398**. Missing
requested palettes have no fallback. Failed or empty loads leave no valid owner
and cannot execute the following phases. All unrelated texture/palette slots,
character/enemy payloads, chip keys and field owners survive. Scene range35–511
preserves background12; an explicit range including12 releases its payload/key.
Existing texture/reference abstraction is reused; Android allocation categories,
filtering and GL pixel parity are not claimed.

The next phase clears exactly **BC+154..15f**, twelve bytes for the field element,
power and remaining turns. Other BC bytes remain unchanged. Formation script IDs
above0 inspect bank0's signed BE16 **hook0 at the record**, rather than the later
main body. Negative hook values mean absent; nonnegative targets are relative to
the record and retain an explicit native-frame-execution boundary.

Actual `bsc.dat` script1000 has **record108010 / hooks(-1,-1,-1,-1)**. Therefore
the original initializes **zero script frames**. Its main body at108018/op09
remains deferred. BC+81c0=-1, sequence+8130=-1, waits/flags/variables and script
reference count1 survive. No unsupported hook is acknowledged as executed.
Once-only order is initiative → caller debt → background12 → field-element reset
→ absent initialization hook. Retry preserves that order and native owner/pixel
addresses.

The opening renderer now reads the installed native background and its palette.
UI preparation copies that existing owner without a second file load; a stale
UI pixel snapshot cannot replace it. B switches to the captured real field scene.
Both actual battle objects remain hidden and stationary inspection remains
labelled. Appearance, CheckEnemyPosition, SetStartATB, BGM reservation, initializer
tail, formation main monitor, combat and field return remain explicit pending work.
No event script may survive the future battle-return reload.

## Story, actor and resource state proven

The same21 persistent member owners, actual640 item/512 magic/645 monster
definitions, battle script/menu owners, field event root and33 Map300 events
survive. Sol actor0/member0, level3/HP71/MP21/hand20/type2, owns object31,
texture14/image13/animation0. Enemy48 actor5, level2/HP43/MP5/SPD11/hand20/type2,
owns object30, texture19/model532→fldchr20_0/animation2, center156,140. Counts1/1,
only actors0/5 present; both objects invisible, both animation clocks0.
Pool allocation order31,30/free30 and separate1024/256/512 pools remain intact.

Initiative remains **escape_frames59 / enemy_turns1 / time unit90 / start flags26**,
phase0/escape_count0, **zero battle RNG draws**. No actor/member image mutation
or presentation-induced state change. Field actor125/member0 remains hidden at
tile1,2/pixel48,80/layer0/direction0; NPC0/1/2 retain13,24 /13,1 /14,24. Bank0
variables13=1,10/11/12=1/2/0,60=5; wallets300/0, item418 stock0, field
current40004/next40100. Retry preserves all previous scene/menu/script/actor/
member/image/pool/lifecycle owners and words.

## Frozen authority and separate Opus review

Gameplay remains pinned to **FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**, its battle-core handoff/canonical
models, the already imported ARM fixtures and original source. **No new vector
family or expected output** is consumed or changed. Measured inventories stay
**battle2,405 passing /0 failures /1,632 pending** and **field920 /0 /3,085**,
with17 lossless field transports. **All150 whole actions remain pending.**
Nine existing isolated ARM initiative comparisons still pass without promoting
their whole-action records. Three new grouped native background contracts and
all source projections are separate evidence, not new unique ARM vectors.

Original decompile SHA-256:
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
The [new source manifest](battle-background-source-manifest.json) pins InitBtl,
DisposeImage and ReadResourceImageForICP. The [complete fixture audit](battle-background-fixtures.json)
retains every existing battle/effect/field/retail/ARM pin, source slice, executable
and screenshot hash. **242 hash verifications pass:237 implementation checks
and5 separate review files**. These are audit checks, not a unique-file count.
Allthree transport manifests remain unchanged.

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

Separately reviewed committed **FFOracle0.16.2 /
b962eb16829c730d346c5604513eac674957430d**, clean when observed. Five committed
version/document files are frozen separately; no new gameplay model or vector
expectations replace the0.13.0 milestone inputs. Its docs report447 unittest
cases; upstream tests were not run here and no447-pass result is claimed.
New engine notes are DEC/DATA evidence, explicitly not ARM/vector verified.

[Opus review](fforacle-review-0.16.2.md) identifies a concrete latent native bug:
section23 effect variants are36-byte records while FFSeraph currently parses
4-byte entries. The current variant-free opening does not encounter that path;
the fix is a separate selectable milestone. Other actionable work is original
battle UI atlas/windows, actor/weapon effect graphics and the original save
contract. Current player/party model selection already agrees with the notes.
No FFSmith approximation, ported asset set or AI/Fusion/win fixture is imported.
Observed FFSmith **75412626fc4f715e4b668ff6e5d566b621e70df4**, clean. Both siblings
are read-only. No new semantic question for Opus is needed.

Opening executable SHA-256:
**957d2fe6287f1b0fe464515cb757582e4fc569428bef17692141253ab62de963**.

## Validation and reproduction

Release build and **all52 CTest targets pass**, zero failures, **203.30 seconds**.
Retail regressions: **327 core /302 field /62 walking /792 collision /553 actor**,
zero failures. Live lifecycle remains68/0. Three new grouped resource/reset/hook/
retail contracts cover exact disposal/load order,511 unrelated slots, same-key
reload, empty/throwing loads, range disposal, full-BC twelve-byte reset, signed
hook/disabled-ID branches and actual background/script data. Live tests prove
ordering, retained ownership and repeatability; render tests prove native-owner
usage even with corrupted UI snapshots. Existing isolated ARM initiative,
render/enemy/player/init contracts remain green. No manual unique total added.

Both actual-opening960x736 previews are visually inspected. Version/footer and
saved diagnostics show the appearance boundary. The first focused compilation
exposed a test lambda's premature reference to its owner variable; an explicit
pointer assigned after construction fixed it before the green focused/full runs.
Working and staged diff checks pass.

*Native battle background and retained actors (capture kept locally, not in Git).*

*Retained real opening stage (capture kept locally, not in Git).*

Saved evidence: [build/CTest/retail](battle-background-build.log),
[focused checks](battle-background-contract-tests.log),
[live lifecycle](battle-background-lifecycle.log),
[hash audit](battle-background-hash-check.log),
[battle inventory](battle-background-battle-inventory.log),
[field inventory](battle-background-field-inventory.log),
[battle stop](battle-background-preview-stop.txt),
[field stop](battle-background-field-preview-stop.txt).

Run from FFSeraph with the existing frozen snapshots; capture output in matching
`build/battle-background-*.log` files before invoking the audit:

```powershell
python -B tools/export_battle_background_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_background_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_initiative_tests.exe build/oracle/action_oracle_vectors.fov
./build/Release/seraph_battle_render_tests.exe tests/fixtures/battle_background_source.txt ../Android/proper_obb
./build/Release/seraph_battle_enemy_tests.exe tests/fixtures/battle_enemy_position_source.txt ../Android/proper_obb
./build/Release/seraph_battle_player_model_tests.exe tests/fixtures/battle_player_appearance_source.txt ../Android/proper_obb
./build/Release/seraph_battle_init_tests.exe build/oracle/command_oracle_vectors.fov tests/fixtures/battle_init_source.txt ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-background-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-background-field-preview.png --battle-view 0 --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_background.py
git -c core.safecrlf=false diff --check
git -c core.safecrlf=false diff --cached --check
```

Changed implementation files: CMakeLists.txt; src/battle_init.cpp/.h,
field_resources.cpp/.h, field_story.cpp, battle_render.cpp/.h, main.cpp and
narration_preview.cpp; tests/battle_background_tests.cpp, battle_render_tests.cpp
and field_map_lifecycle_tests.cpp. Evidence tooling: export_battle_background_source.py
and verify_battle_background.py. Current handoff/README/progress/changelog/
conformance/reconciliation/battle/narration docs, source/review manifests, full
audit, this report, captured logs/views/stops and GitHub Desktop comment are
updated. Exact complete list: `git show --stat <checkpoint>`.

Next recommended milestone is **live AppearBtlCharacter**, followed by enemy
position/ATB/remaining initializer in original order. Alternatives are the
effect-variant parser correction or original battle UI. These are ordinary
native implementation tasks using existing authority; no genuine Opus blocker.
The user chooses before another milestone begins.
