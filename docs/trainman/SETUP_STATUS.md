# Setup status — 2026-11-30

## Verified remote state before import

Repository: https://github.com/sourmelee/fftrainman

Created independently through the authenticated GitHub browser session, with Private
visibility and no initialization. The authenticated GitHub CLI subsequently confirmed
`private: true`, `fork: false`, default branch name `main`, and owner admin/push access.
Git CLI access returned no refs: the remote was empty before any import.

Both source pins were confirmed accessible through GitHub:

- FFSeraph: `1bd8a167f6db156dbc6bfe638437e4542802e084`
- FFOracle: `b913dbefd22cb44987d5195b772adb431a9007ab`

## Local preparation

An isolated FFTrainman repository fetched only the FFSeraph pinned commit and its
ancestors from the existing local object store. No source refs, worktrees, files or
settings were changed. No tags or other branches were created in FFTrainman.
The original foundation ZIP was not available in the workspace or Downloads search;
its sandbox link in the prior chat is not a local attachment. No bootstrap was run.
The recreated foundation follows the recovered finalized decisions.

## Completed history import

The baseline tracks 248 PNG reports. Visual inspection of
`reports/story-render-logo.png` confirmed a rendered Final Fantasy Dimensions logo.
The initial upload was held for the inherited-image decision. After the user reported
completion, authenticated remote inspection confirmed that `main` points to foundation
commit `dbcd44883dd79234f816f40d874c3ac4b4deff9f`, whose sole parent is the exact
FFSeraph pin. The imported baseline therefore retains its historical images.
No additional game imagery or retail payloads may be committed.

Post-import checks confirmed private visibility, independent repository status
(`fork: false`), admin/push access, exactly one branch (`main`) and no tags.
M0 is complete. The user subsequently supplied the existing Mobile directory;
see MOBILE_INVENTORY.md for original JVM smoke results and remaining recovery gaps.

## Validation

- MSVC 19.44, CMake Windows x64 Release configure/build: passed.
- CTest synthetic foundation contracts: 1/1 passed.
- Python offline comparator tests: 3/3 passed (identity, observable mismatch detection,
  invalid/empty/duplicate/context mismatch rejection).
- Git whitespace check: passed.
- SDL2 probe: source prepared; optional dependency/build not verified.
- Original JVM execution: subsequently run using supplied files; five local title
  screens confirmed and the Online initialization error documented in MOBILE_INVENTORY.md.
- Native Mobile imports, emulator/handset comparisons and native MFi playback: not run.

Inherited targets were deliberately excluded from the default foundation build;
their large Android regression suite was not run and proves no Mobile behavior.

## First native Mobile contract

The C++ DoJa RNG routine now has direct original-bytecode comparison evidence:
100 sequences, 4,470 calls, zero return-value or draw-count differences. The narrow
seeded JVM scope and limitations are recorded in RNG_VERIFICATION.md. Subsequent
foundation validation passes 2/2 CTest contracts and 6/6 Python adapter tests.
No native chapter, original title renderer or acoustic fidelity is claimed.

## Native container inspection

The application now accepts an explicit local JAR/JAM/SP-directory inspection request.
The bounded C++17 reader validates 30 JAR entries, 21 class headers and 169 readable
scratchpad resources against the pinned research/parser references. The Online sound
archive is isolated as damaged, with no raw fallback or automatic repair. See
IMPORTER.md for input limits, aggregate evidence and reproducible commands.
All game content stays local; resource decoding and launcher integration remain pending.

## Audio coverage and structural decoding

Four OBBs have the same leftover MFi bank: 111 unique blobs, all present among the
132 unique recovered Mobile blobs. The Android set lacks 21 recovered variants,
also absent by track-event-stream comparison. The user's completeness condition
is not met, so no Android audio restoration is enabled. The native sound-bank and
MFi layout reader passes 1,020 melody checks including duplicate sources, with
empty-slot preservation; all four CTest groups and 25 Python tests pass. See AUDIO.md.
Loop-aware sequencing, instruments and synthesis are still pending.

## First-pass MFi event decoding

Native event decoding now matches a pinned independent parser on 132 unique recovered
MFi files, 528 tracks and 61,914 events. Notes, effective deltas, raw ticks, command
fields, opaque-body checksums and consumed track lengths agree. This is M-ASSET
evidence; the original DoJa Soundlib has not been executed. Loop commands and
machine-dependent bodies are preserved, not executed. See MFI_EVENTS.md.
All five CTest groups and 33 Python tests pass, including the new synthetic event
framing, truncation, budget and large raw-tick cases.

## Bounded dispatch and gates

Bounded native loop dispatch matches the independent scheduler on 132 recovered
files (110,407 dispatches) and eight synthetic cases (65 dispatches). Forty-one
infinite files stop at an explicit preview limit. Finite, nested and crossing
loops, parser-delay snapshots and equal-tick ordering are covered. The separate
resolved-note gate primitive passes synthetic lifecycle, bounds and overflow tests.
No gate-to-MFi routing, elapsed-time mapping or sound synthesis is claimed.
Validation passes all seven CTest groups and 40 Python tests. The independent
comparison reports zero mismatches; infinite cases are compared as bounded prefixes.
