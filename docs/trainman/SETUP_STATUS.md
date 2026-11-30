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

## Upload blocker

The baseline tracks 248 PNG reports. Visual inspection of
`reports/story-render-logo.png` confirmed a rendered Final Fantasy Dimensions logo.
Exact history import would transfer inherited game imagery. Removing files in a new
commit cannot remove them from ancestry; excluding those blobs requires rewritten
history and changes the pinned commit identity. The user has been asked to resolve
this conflict with the no-copyrighted-assets instruction. No GitHub history upload
has been performed. The private remote remains empty pending that decision.

## Validation

- MSVC 19.44, CMake Windows x64 Release configure/build: passed.
- CTest synthetic foundation contracts: 1/1 passed.
- Python offline comparator tests: 3/3 passed (identity, observable mismatch detection,
  invalid/empty/duplicate/context mismatch rejection).
- Git whitespace check: passed.
- SDL2 probe: source prepared; optional dependency/build not verified.
- Mobile imports, original JVM execution, emulator/handset comparisons and native MFi
  playback: not run. Mobile files are deferred as instructed.

Inherited targets were deliberately excluded from the default foundation build;
their large Android regression suite was not run and proves no Mobile behavior.
