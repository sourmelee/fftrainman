# FFSeraph 0.1.19 integration report — 2026-09-26

This checkpoint establishes native FFOracle conformance infrastructure and begins
real opening event execution. **It does not complete the requested opening
field-to-battle-to-field integration.**

## Implementation and changed modules

- `src/battle_script.cpp`, `src/seraph.h`: corrected and extended VM contracts
  using unchanged upstream fixtures; explicit queue/end/RNG services and party
  slot count. No fallback battle formula or scheduler was introduced.
- `tools/import_oracle_vectors.py`, `tests/oracle_data.h`,
  `tests/oracle_tests.cpp`: reusable test-side transport and native conformance.
- `src/field_runtime.h`, `src/field_runtime.cpp`, `tests/field_tests.cpp`:
  original banks, reference subset, conditions/appearance/triggers, field
  arithmetic/flags, calls/returns, timer waits, root ordering, logical sound
  reservation and visibility. Unknown services hold their continuation.
- `src/main.cpp`: --trace-field-start; explicit empty party in the existing
  enemy-only battle fixture. `tests/core_tests.cpp`: edge-case corrections and
  search-boundary/slot-order checks; existing retail contracts preserved.
- `CMakeLists.txt`, `build.ps1`: conformance import, field test target and optional
  Python interpreter selection. Runtime remains native C++17 without Python.
- `tools/audit_field_binary.py`: original-library hash, bank tables and palette
  argument evidence. New reports preserve hashes, case counts and retail trace.
- README, HANDOFF, CHANGELOG, PROGRESS, ROADMAP and subsystem ledgers distinguish
  historical research from upstream-decoded and native-implemented behavior.

The existing battle preview, asset readers, animation axes, positions and cleanup
snapshot contracts were preserved. No FFOracle/FFSmith file or fixture was edited;
their existing uncommitted changes and FFSeraph's supplied PROJECT_RELATIONSHIPS.md
remain untouched. Work is uncommitted.

Final refresh found FFOracle had independently committed its identity changes as
`d0f752d`; its working tree is now clean. The original intake was `d3d006a` with
those changes uncommitted. All five fixture hashes remain identical, and reviewed
model changes are docstrings. FFSeraph and FFSmith HEADs did not change.

## Verification

| Suite | Passing checks/cases |
| --- | ---: |
| Existing native reconstruction suite, synthetic | 262 |
| Existing native reconstruction suite, retail | 63 |
| New field suite, synthetic | 65 |
| New field suite, retail | 11 |
| FFOracle BSC vectors, native C++ | 2,137 |
| Total executed checks/cases | 2,538 |

All three CTest targets pass. The full build with -Retail passes401 native
reconstruction checks in addition to the conformance test. The field CLI returns
the expected explicit-boundary exit2. The source-pinned field binary audit passes.

BSC families passing: if_cmp648, calc810, if_flag8, flag8, if_status384,
random_action211, rand_value36, select25 and flow7. The fixtures use their original
isolated queue/end stubs; passing them is not a claim of complete BSC or combat.
The other1,590 imported cases are labelled unimplemented: jobs480; battle794 plus
equipment24/loaders18; commands154; shops120. No expected output was changed.

## Retail path and furthest point

The new native trace reads scenario0 and field constants, mpkh0 plus map0/common
event data, and the default spawn layer0/tile1,1/direction0. It establishes page0
from the scenario record and generates range trigger0x1c for event1. File-order
dispatch executes map0/event0 blocks0->2->3->4: fresh flag109 chooses the music
branch, reserves BGM1 and clears the control entity125 visible bit.

The furthest new verified execution point is **map0/event1/block0, payload
offset303, opcode0x27**. The pending palette request remains intact. No party
mutation, common0x104 warp or formation150 encounter has run. The original
formation150/script1000 full-health and damaged-enemy checks still pass only
as their explicitly labelled enemy-only fixtures.

## Corrected assumptions and contradictions

- BSC ABS(INT_MIN) wraps; unknown CALC preserves its destination; unknown compare
  is false; unknown FLAG preserves its value. Random action weighting retains
  the original boundary bias. Actor selection follows slot order, including
  inactive matches, and cannot assume a five-slot party.
- The field uses six pages; FFSmith's eight-page capacity is headroom. Field
  work variables share verified contiguous storage with six page banks. Invalid
  pages/references cannot silently become page0/zero. Field comparison/calculation
  tables differ from BSC, including unknown field CALC writing zero.
- The original palette call retains integer mask7 at byte9. Decompilation lost
  the extra byte11 Boolean argument and misleadingly typed the mask as Boolean.
  ARM proves the raw mask flow and the wrapper's constant-true callee argument.
- FFOracle0.10.0 supersedes old actor/ATB/status/death research blockers. EVA is
  BTLACT+0x5c, MDEF+0x60; HP<=0 is not death by itself; revival/commit ordering
  and newest-frame priority must be preserved when ported. These are documented
  upstream recoveries, not newly completed native subsystems.
- Upstream introductory BSC minimum-priority wording and field unsigned-word
  wording are stale relative to later verified models and original ARM evidence.
  The referenced conformance_vectors.md is absent. The older jobs/derive.py is
  not the normative progression model. No fixture-result contradiction was found.
- The pasted brief said the FFOracle identity rename was not yet applied; actual
  working-tree documentation already uses it. Existing changes were preserved.

## Remaining work and recommended next task

Phase1 reconciliation and the phase2 reusable import are established; the BSC
fixture subset is green. Phase3 field integration is partial. Real party/side/
member state, complete native player actors, the full BSC VM/services, battle
kernel, and the visible battle/result/field round trip remain outstanding.

The immediate task is **field texture ownership plus palette/fade controllers
and completion triggers**, then narration and common-event execution. The current
palette request cannot be acknowledged safely without knowing the actual target
set and prior controller activity. This is a native implementation dependency;
it does not presently justify asking Opus to redo known battle research.

If original initialization proves genuinely ambiguous, the smallest research
question is: after scenario0 LoadMap and InitControlMember, exactly which palette
targets and controller states does SetPaletteChangeTarget(kind0,mask7) select?
Known packet/state/functions and the reason this controls wait completion are
recorded in FIELD_RUNTIME.md. Continue from that point rather than forcing the
wait to finish. Afterwards derive real actors and port the recovered battle
models against pending vectors. Correction 2026-09-28: ChrAction/EneAction,
Counter/Cover/Reflect/Runic/Backup/counter stance and Escape are now decoded and
vector-covered upstream; they remain largely unimplemented in FFSeraph. Current
priorities and the remaining effect research questions are in FFSERAPH_BASELINE_HANDOFF.md.

Field fades/narration are the immediate UI-related work; movement/collision/camera
follow with the native field loop. Battle menus and target selection follow real
actor/action integration. No new playable-prototype date is claimed.
