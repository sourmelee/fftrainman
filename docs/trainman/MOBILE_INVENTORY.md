# Supplied Mobile recovery set — 2026-11-30

The user supplied the workspace Mobile directory for local inspection and execution.
The metadata-only [manifest](mobile-input-manifest.json) records SHA-256 identities.
No retail payload, decompile, screenshot, save or raw game trace is committed.

## Inventory

- JAR: 223,475 bytes; ZIP CRC check passes; 21 class files, class-file major 46.
- JAM: 351 bytes, decoded as CP932; declares version 1.7.0, application FFL,
  parameters `008 0`, 240x320 drawing area and 800,000-byte scratchpad.
  Declared JAR size matches. Descriptor timestamp: 2011-08-08 17:00:59
  (no timezone supplied). These declarations do not establish release authenticity
  or that this is the latest recoverable build.
- Six scratchpads: each 800,064 bytes including the 64-byte dump header.
- Chapter1 and ChapterOnline have app-data version 6; the others have version 8.
- No separately named Chapter2 scratchpad is present. Filenames alone do not
  establish which episodes are contained or whether a differently named dump
  supplies that content. Full episode coverage and earlier-build differences remain open.

## Original JVM execution

External FFOracle checkout exactly at `b913dbefd22cb44987d5195b772adb431a9007ab`,
with no tracked changes. Its Python client is imported read-only with bytecode cache
writes disabled. Its Java build directory is redirected to ignored FFTrainman local
storage; no FFOracle build files or source edits are required.
Java/Javac 23.0.1; oracle compiled for Java 11. Each fresh game instance uses seed 1,
default `008 0` arguments, offline connector stubs, virtual clock and 200 frames.

| Scratchpad | In-memory header patch | Observed screen after 200 frames |
| --- | --- | --- |
| Chapter1 | byte 6: 6 → 8 | Title screen confirmed |
| Chapter3 | None | Title screen confirmed |
| Chapter4 | None | Title screen confirmed |
| Chapter5 | None | Title screen confirmed |
| ChapterGladiatorHall | None | Title screen confirmed |
| ChapterOnline | byte 6: 6 → 8; byte 11: 0 → 1 | Initialization error confirmed |

Version-6 resource upconversion is enabled in the harness. All six instances reached
frame 200 parked/alive; this is a liveness check, not a successful initialization
criterion. In-memory scratchpad parsing found the Online `snd.dat` starts as ZIP
but is not a valid complete ZIP, consistent with the pinned oracle's documented
incomplete-download finding. It is not repaired or treated as a playable chapter.
No exhaustive validation of every chapter resource has been performed.

Routine-only check: original Mobile Rand vs FFOracle JavaRandom model, four seeds,
eight bounds per seed (32 calls): zero result mismatches and zero draw-count
mismatches. This compares the original bytecode with FFOracle, not with FFTrainman.
It does not establish native Mobile gameplay parity or real handset behavior.

SHA-256 hashes of all eight source files match before and after execution.
Screens and detailed diagnostic report remain in ignored `local/mobile-oracle/`.
Five title-screen conclusions above are based on visual review of those local images.

## Reproduce locally

From the FFTrainman repository, using an installed Python and JDK:

```powershell
python -B tools/trainman/inventory_mobile.py ../Mobile local/mobile-inventory.json
python -B tools/trainman/mobile_oracle_smoke.py --oracle ../FFOracle --mobile ../Mobile --output local/mobile-oracle
```

The second command enforces the pinned clean FFOracle checkout and redirects generated
outputs outside both source directories. Each Java instance has a 45-second watchdog.
Zero exit confirms liveness and RNG agreement only; inspect screens for initialization.

Next: native differential adapter, explicit per-contract evidence, resource importer
validation, episode coverage mapping, and independent DoJa emulator/handset validation.

Subsequent native work established the seeded RNG adapter and a bounded container
reader. [IMPORTER.md](IMPORTER.md) records the six-dump resource comparison and
independent native rejection of the damaged Online sound archive.
