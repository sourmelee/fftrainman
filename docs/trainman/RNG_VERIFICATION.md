# Native DoJa RNG contract: doja/rng/rand-v1

Evidence class: **M-VERIFIED**, limited to the seeded routine described below.
No other FFTrainman subsystem inherits this classification.
The reviewed aggregate [execution record](contracts/doja-rng-v1.json) records the
exact input identities, native probe digest, schedule digest and comparison counts.

## Implementation and authority

`foundation/include/trainman/mobile_rng.hpp` provides the Java 48-bit LCG stream
and Mobile Rand's transformation of unbounded nextInt bits. Zero bounds consume
no draw. Nonzero bounds consume one draw; the nonnegative 30-bit dividend is
reduced modulo the bound magnitude, including Java's minimum signed int.
Unsigned arithmetic and wider magnitude conversion avoid signed overflow and
implementation-dependent right shifts/conversions in C++17.

Research reference: pinned FFOracle `ffd/mobile/rng.py` and its `rand` symbol map.
Execution authority: original supplied JAR, SHA-256
`83bca60ee71ab558e5b700f1abf6971b2e2bd87675ac911bf31e40410a811eb7`,
method `j.g(I)I`, run through FFOracle revision
`b913dbefd22cb44987d5195b772adb431a9007ab`.

The expected results come directly from original-bytecode method calls, not the
Python model. FFOracle instruments the game's Random field with seeded/counting
Java Random; this is a harness assumption. Chapter3 is supplied only at load time;
there is no boot, game loop, offline header patch, resource upconversion, image or
audio capture in this contract. The source JAR and scratchpad hashes stay unchanged.

## Cases and comparisons

- 100 deterministic sequences and 4,470 original/native Rand calls.
- Return value and cumulative draw count compared after **every** call.
- Ten boundary-seed sequences plus 90 reproducible fuzz sequences (generator seed
  20261130). Cases include both signed-64 seed extremes, equivalent seeds separated
  by 2^48, signed-32 bound extremes, positive/negative bounds and interspersed zeros.
- Zero mismatching cases; seven malformed native probe inputs rejected.
- MSVC Windows x64 Release build; Java/Javac 23.0.1, oracle compiled for Java 11.
- Asset-free CTest regressions cover a known Java nextInt sequence, zero draw
  consumption, negative-bound equivalence, minimum bound, and 48-bit seed masking.
- Python adapter tests verify mismatch detection, invalid captures and case coverage.

This establishes sampled routine equivalence, not exhaustive proof over all seeds
and inputs. It does not establish wall-clock seeding on a handset, global gameplay
RNG consumption order, timing, other Random APIs or Android compatibility.
The Mobile 30-bit extraction differs from the inherited Android RNG described in
FFOracle; this routine stays in the DoJa namespace and is not substituted into
the inherited Android engine.

## Reproduce

Build the foundation, then from the FFTrainman repository:

```powershell
python -B tools/trainman/verify_mobile_rng.py --oracle ../FFOracle --mobile ../Mobile --probe build/foundation/Release/trainman_rng_probe.exe --output local/rng-differential
```

The runner enforces the pinned clean external FFOracle checkout, redirects Java
build outputs outside it, and applies a 45-second watchdog to original execution.
It compares both return sequences and draw sequences, rejects empty/missing or
malformed captures, and returns failure on a difference or changed input hash.
The ignored local report records input identities, probe hash, schedule hash,
coverage and mismatches; local observations contain only synthetic RNG cases.
Code and reviewed aggregate evidence may be committed; game payloads remain local.

Next verification targets: safe resource importer boundaries and additional narrow
Mobile arithmetic/state contracts, before connecting verified routines to gameplay.
