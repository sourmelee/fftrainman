# Original JVM oracle differential design

Read-only research source:
https://github.com/sourmelee/ffl-ffd-analysis/blob/b913dbefd22cb44987d5195b772adb431a9007ab/docs/development/jvm_oracle.md

The pinned documentation describes `ffd/mobile/jvm.py` and Java stubs under
`tools/jvm_oracle/src/`, JDK 11+, and JSON-lines stdin/stdout operations including
load/boot/step/quit, get/set/call, rng/state/screenshot/trace/sp/audio and glog.
Use the existing client through an external read-only checkout; do not copy private
game bytecode or guessed protocol requests into FFTrainman.

The harness replaces DoJa services and redirects clock/RNG. Its virtual frame advance
is documented as 66 ms. Graphics/font/audio completion policies and offline patches
are harness approximations. The pinned documentation also describes scratchpad version
conversion and a broken online chapter. Record enabled patches and validate stubs
against an actual DoJa emulator/handset separately. Original bytecode execution is
strong evidence for routines but not automatic proof of authentic audio or timing.

## Planned adapter

1. Record game build hashes, chapter, FFOracle revision, stub settings, offline patches,
   seed/scripted RNG and virtual clock. Load only explicitly supplied local inputs.
2. Reset worlds/pools between cases. Run identical synthetic inputs in original JVM
   and native engine. Compare returns, mutated state, exceptions, RNG draws, virtual
   time, display lists/frame digests and audio requests. Track branch coverage.
3. Keep DoJa and Android namespaces distinct. Report cross-edition deltas separately.
4. Persist local mismatch artifacts; commit only reviewed synthetic cases and metadata.
5. Promote only the tested contract with its harness limitations.

`tools/trainman/compare_observations.py` is an offline strict comparator for normalized
JSON observations, not a live adapter. Its format is FFTrainman-owned, not the oracle's
wire protocol. Both sides must carry identical context and case IDs; empty captures
are rejected. Passing synthetic comparison tests proves the comparator only.

## First live native adapter

`tools/trainman/verify_mobile_rng.py` now compares the native C++ RNG probe directly
with the supplied original game's Rand method, using the pinned FFOracle client.
It compares return values and cumulative draw counts after every call. It does not
use FFOracle's Python RNG model as the expected result. The contract-specific probe
uses integer case lines and JSON results, rather than pretending to implement the
broader normalized state/frame schema. See [RNG_VERIFICATION.md](RNG_VERIFICATION.md)
for evidence, limits and reproduction.
