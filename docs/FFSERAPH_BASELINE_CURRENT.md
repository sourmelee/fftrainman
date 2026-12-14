# Current development

## Repository baseline

- FFSeraph main is **0.1.290**. The portable launcher defaults to its local
  import. The audited Android 1.1.9 and 1.2.0 extracts share native saves.
  [Android save compatibility](reports/android-save-compatibility-285.md)
  Use `git rev-parse HEAD` for the current commit.
- The converter consumes FFOracle **0.42.0** at
  `b913dbefd22cb44987d5195b772adb431a9007ab`. This is separate from the
  gameplay and presentation contract pins. FFOracle stays read-only.
  Adopted circle authority remains
  `a8b7fe7054478d259ec2dbe4f6a356b80e242215`.
  Corrected FillCircle contract labels and an explicit native GL color test;
  its existing graphics model was already correct. Camera authority remains
  `52b77fd52e7ba1e5c389b61d50e22796eefc70f8`.
  The camera projection, original ARM vectors and corrected opcode layout
  are adopted separately from older gameplay/presentation pins.
- No push. Existing worktrees and all 36 protected player/Debug save hashes
  are preserved.

The [equipment shop comparison](reports/equipment-shop-comparison-270.md)
adds retail ratings, current job sprites and adaptive stock/party layouts.
The desktop menu panels now expand into the [adaptive viewport](docs/PRESENTATION.md#ui-layout-and-scale).
The 0.1.271 checks passed for the frontend, saves and historical replays.
Local captures at 16:9, 4:3 and 5:4 are in `build/menu-screens-271`.

## Campaign checkpoint

The newest copied route continues past the two Mt. Gulg formations,
the Dark Knight reward and the story-bank-6 initializer. The ordinary
checkpoint is **World Map 1, story bank 6, tile (47,101), frame 1128973**.
Both asset sets load and render that save and reach the same persistent
fingerprint `4095738655293461177`. It is
`build/event-audit-287/party-memory-retry/map-1-route.ffsave`.
[Story bank 6 evidence](reports/field-party-memory-290.md)

Both story-bank-5 copies cleared Castle Falgabard, defeated Dundoth, won
the passage guard battle and completed the Empire’s energy-harvesting scene.
Both end at **Inside Mt. Gulg 1F, Map 806, (15,36), layer 0, frame 1065388**.
Exact restore fingerprint **4027635362102934078** and cross-asset ordinary
reload fingerprint **7026844599108904753** agree at their respective frames.

- Ordinary file for desktop play: `build/falgabard-282/{android,mobile}-audit-volcano-exit/map-806-route.ffsave`
- Exact headless session: `build/falgabard-282/{android,mobile}-audit-volcano-exit/map-806-route.session.ffsave`

The route uses successive copied saves and inherits 20× rewards.
[Castle Falgabard and Mt. Gulg evidence](reports/falgabard-passage-282.md)

### Earlier Graham recruitment

Both story-bank-5 copies defeated Hecatoncheir and completed Graham’s
recruitment. The ordinary save is in **Cave of Dread, Map 403,
(15,23), layer 0, frame 999817** with persistent fingerprint
**6835708929505575108**. Graham occupies the fifth party slot and
story flag 1:103 is set. Both survive cross-asset reload.

- Ordinary file for desktop play: `build/falgabard-route-279/{android,mobile}-gate-victory/continued.ffsave`
- Exact headless session: `build/falgabard-route-279/{android,mobile}-gate-victory/continued.session.ffsave`
- Original Curse Breath stop: `build/falgabard-route-279/{android,mobile}-save-point-battle/stopped-session.ffsave`

See the [Curse Breath and Graham route](reports/curse-breath-282.md).

### Earlier Cave of Dread entrance

The copied story-bank-5 route leaves Aulë, clears the Outcast encounters,
and enters **Cave of Dread, Map 403**. Both asset sets reach **(27,30),
layer 1, frame 986183**, and cross-load the ordinary save.

- Ordinary file for desktop play: `build/falgabard-route-279/{android,mobile}-cave-exit-281/map-403-route.ffsave`
- Exact headless session: `build/falgabard-route-279/{android,mobile}-cave-exit-281/map-403-route.session.ffsave`
- Original Formation 39 stop: `build/falgabard-route-279/{android,mobile}-cave403/stopped-session.ffsave`

See the [Outcast and Cave of Dread route](reports/outcast-cave-281.md).

### Earlier Kokkol audience

The party delivered Queen Cilque’s missive to Kokkol in **Aulë, Map 301,
story bank 5**. The Android and Mobile routes passed Kurgis, Umberwood,
and the northern Dark Knight scene. Both reached **(10,6), layer 0,
frame 965180**, persistent fingerprint **12756791404076123193**. Quest
flag 1:224 survives ordinary reload on either asset set.

- Ordinary file for desktop play: `build/dwarf-route-279/{android,mobile}-chief/map-301-talk.ffsave`
- Exact headless session: `build/dwarf-route-279/{android,mobile}-chief/map-301-talk.session.ffsave`

See the [Kokkol and Umberwood route](reports/kokkol-route-279.md).

### Earlier gryphon landing

The copied post-Styx route leaves the Underwater Temple, completes the
scripted ending of Formation 149, receives Queen Cilque's missive, and
lands on **world Map 1, story bank 5**. Both asset sets reach **(48,101),
layer 0, frame 949020**, with persistent fingerprint **2695123603336257718**.
Ordinary saves reload in both directions across Android and Mobile.

- Ordinary file for desktop play: `build/app-flags-279/{android,mobile}-gryphon/continued.ffsave`
- Exact headless session: `build/app-flags-279/{android,mobile}-gryphon/continued-session.ffsave`
- Reproduced 0.1.278 Map 1201 stop: `build/temple-return-278/{android,mobile}-burst/stopped-session.ffsave`

The [temple return and gryphon route](reports/temple-return-279.md) originally
closed the Map 1201 chapter-ending save page and saved after landing.
The [chapter save verification](reports/chapter-save-280.md) now covers
writing an ordinary save at the prompt and loading it with either asset set.

See the [Styx victory and reunion route](reports/styx-reunion-272.md) and
the [statue puzzle and Styx approach](reports/temple-styx-route-271.md).
The [previous route](reports/temple-temptation-269.md) retains the exact Map
1009 endpoint and Temptation stop evidence.

### Earlier Bubbly Water checkpoint

Normal inputs complete the Gypsy scene, Formation 88 and the Bubbly Water
award on Map 801. Android and Mobile produce identical endpoint state.

- Ordinary: `build/map-camera-254/faerie-battle/bubbly-water.ffsave`
- Exact bounded session: `build/map-camera-254/faerie-battle/bubbly-session.ffsave`
- Frame **891738**, position **(27,23), layer 0**.
- Persistent fingerprint **7949714096542159657**;
  exact runtime fingerprint **7270567208659901932**, RNG draws **205511**.
- Flag 1:229 is set; temporary battle flags clear. The award is represented
  by story state, with unchanged inventory bags. Formation rewards add
  120,000 gil under inherited 20× rates. Reloads duplicate neither award nor
  rewards and preserve members, bags, gil and bank state.

These are copied native-save continuations, not an uninterrupted
retail-difficulty playthrough. No flags, items or rewards were injected.
The exact session uses headless text layout 10, not the desktop GDI layout.
Use the ordinary file for interactive continuation. Local drivers/logs and
hashes are in [the milestone](reports/map-camera-milestone-254.md).

## Verification and limits

- The retail event inventory covers the local Android 1.2.0 import and six
  Mobile scratchpads. It records decoded event and battle entries, candidate
  dispatch gaps and observed headless blocks with their source offsets.
  [Inventory, campaign evidence and priority queue](reports/retail-event-inventory-288.md)

- The portable Android 1.2.0 import now uses the sample intervals retained
  in its original OBB. Existing imports restore those intervals beside
  their asset folder while preserving save and asset fingerprints.
  [Portable playback evidence](reports/portable-music-loops-287.md)

- The Inside Mt. Gulg stop `#761` replays from its exact pre-stop file.
  The same event clears reported stop `#760`. The route returns to
  controllable Map 808 at frame 1109275.
  [Map 808 effect and replay proof](reports/map808-effect-286.md)

- The installed portable launcher loaded File 23 at Inside Mt. Gulg 4F
  from its local 1.2.0 import. Twenty-four native saves restored and
  rendered on 1.2.0. A new 1.2.0 file reloaded on both asset versions.
  [Cross-version save evidence](reports/android-save-compatibility-285.md)

- With the portable folder selection absent, the 0.1.283 package fell back
  to the imported data. The 0.1.284 package matched the original numbered
  files to the checkout's extracted Android data on first launch. The
  installed launcher’s Play button passed that folder to the native game.
  Load Game opened the original File 22 at Mt. Gulg: Station 5, paused at
  frame 1040666. All 78 files in the portable and Release save directories
  retained their SHA-256 hashes.

- The portable save set expects game data `6dc8a8b544445e17`. The previously
  selected imported base was `14c8a8c6dd5661df`, with a different system
  message table and audio. All 23 native files restored and rendered in
  the save probe. Slot 22 reproduced frame 1040666 on Mt. Gulg: Station 5
  (Map 812) with runtime fingerprint `12629324128096478967` and 244678 RNG
  draws on either asset set. The Windows save-menu regression covers
  fixed-width load, continued exact recording and unknown-layout rejection.
  Original file hashes match across both local save directories.
  [Portable save setup](launcher/README.md)

- The portable build at `e8f32982d1de650de89aef5d6e2abe223555e20a`
  compiles the Release game and packages the pinned Oracle converter.
  An in-place build retained all 38 portable save hashes. The packaged
  GUI found six scratchpads, checked a copied save and launched the native
  frontend test. Ten launcher unit tests and the Release title frontend
  CTest passed. [Windows launcher workflow](launcher/README.md)

- Checkpoint comparison reconstructed a bounded Hornet battle bookmark and
  displayed its live party vitals alongside the field bookmark. The Windows
  test preserved the active runtime and both source files. The two archival
  pre- and post-Styx comparisons matched, including one party slot change,
  16 equipment changes, and two story flags.

- The manual issue report matches the last presented field frame pixel for
  pixel after opening Debug Tools. The retail Hornet battle test retains its
  screenshot and current wait without changing the game state or recording.
  The capture contract covers input rotation and PNG failure recovery.

- Retry Bookmarks reopened the saved Hornet battle paused at its verified
  fingerprint after the test advanced the live fight. The Windows test also
  checked cancellation and duplicate names, then opened the Android field
  bookmark with Mobile assets and matched its persistent fingerprint.

- The Battle Inspector opens during retail Formation 4, hides enemy stats
  by default, and preserves the live battle fingerprint and suspend journal.
  The archived Styx fight on Android and Mobile reported a miss and a
  six-MP spend, then matched the original frame 938044 state and RNG.
  Recent Actions reports changes observed between ticks and uses the game's
  result flags for misses, reflection, and barriers.

- Stop History passes the capture, Windows frontend and historical
  checkpoint tests. A pinned native prefix survives rotation, and a
  pinned legacy prefix opens paused at its verified fingerprint.

- The Story Inspector shows the walk-on exit 14 tiles south of the
  post-Styx checkpoint on Android and Mobile. The read-only field contract
  and Windows title frontend tests pass. Opening and closing the inspector
  preserves the live field fingerprint and RNG.

- The 0.1.266 [battle observation](reports/capability-observation-266.md)
  runs 4,580 fixed-entry contexts with the shared-action probe.
  CTest groups now separate contract, retail, replay and frontend tests.

- 0.1.266 defers Mobile overlay decoding in Android mode. Measurements and
  rendering scope are in [desktop presentation performance](reports/presentation-performance-266.md).

- 0.1.265 writes a bounded `stop-NN-before.ffsave` after a stop in a native
  session. When the 12,000-input window is exceeded, map-entry recovery and
  diagnostics remain available.

- 0.1.264 shows the selected game data and verifies the overlay against that
  base. **Check save…** compares native-save game data fingerprints. A copy
  of Save 19 matches `6dc8a8b544445e17` and differs from the newer import
  (`14c8a8c6dd5661df`). FFSeraph restored and rendered the copied save on
  Map 507. Ten launcher tests and the archived checkpoint suite passed.
  The standalone converter and launcher were exercised from a fresh package.
  See [launcher setup](launcher/README.md).

- 0.1.263 adds configurable function-key actions and two-button controller
  shortcuts. See [desktop controls](reports/desktop-shortcuts-263.md).

- 0.1.262 separates artwork from the game-data directory. The copied
  portable saves identify the established Android and Mobile asset set.
  See [live artwork and save recovery](reports/live-artwork-262.md).

- 0.1.261 restores automatic asset discovery and a standalone Windows
  launcher. The converter runs as a separate executable and no JAR is
  needed for the startup artwork profile.
  See [the launcher correction](reports/standalone-launcher-261.md).

- 0.1.260 adds three launcher profiles and a validated FFOracle importer.
  A copied retail import produced **1,040 PNG replacements** with no
  conversion errors. The same native save restored and continued with
  equal fingerprints under Android and hybrid artwork.
  See [launcher profile verification](reports/launcher-profiles-260.md).

- 0.1.259 separates Options help text from the menu rows. Android and Mobile
  snapshots show the full panel. The Windows frontend and archived checkpoint
  suites passed. The [launcher audit](reports/launcher-hotfix-audit-259.md)
  records the proposed integration order.

- 0.1.258 desktop frame probe measured **29.98 Hz**, up from **21.27 Hz**
  with the prior Windows timer. Android's original frame counts and
  the ordinary walk are unchanged. See [field dash and pacing](reports/desktop-frame-pacing-258.md).

- Stop #748 passes from its copied ordinary recovery on both asset sets. The
  rift route reaches Map 900 at frame 867613 and runtime fingerprint
  `18315299318958023028`. This is a separate branch of play from the main
  campaign checkpoint above. See [the stop report](reports/field-effect-depth-257.md).
- Earlier palette milestone: **64 original ARM target profiles**, 32 original
  JVM fire frames and 36 JVM palette cases pass. All **326 Release CTest cases**
  passed across the full run and the focused rerun after correcting four older
  test expectations. See
  [palette evidence](reports/field-palette-selection-256.md).
- Earlier 0.1.255 rendering milestone: **10 distinct focused CTests passed**, including
  both native campfire story routes, and **31 FFOracle tests passed**. Original
  ARM comparisons cover 24 retail controller states / 32 colored circle fans.
  That full 325-test suite was not run at 0.1.255. See
  [campfire evidence](reports/campfire-illumination-255.md).
- Complete starting 0.1.252 baseline: **321/321 CTests passed**.
- Earlier 0.1.254 focused selection: **8/8 passed**; full 322 not run.
- Earlier FFOracle save/event selection: **59/59 passed**, including independent
  C++ native-save interoperability. Earlier 171-case selection and four
  enabled live ARM tests remain separately documented.
- Original regeneration: **256 camera profiles**, **128 weapon profiles**,
  **32 formation-order profiles**, with old evidence unchanged.
- Retail camera census: 101 newly supported packets in 91 bank/map contexts;
  552 packets total, no remaining dispatch-mask gap. Event completion and
  learned-ability admissions are separate; no ability admissions added.
- The exact quest and campfire endpoints now render the player and Alba with
  neutral palettes. Both archived fingerprints are unchanged. Original Mobile
  does not request Android's procedural 6/51 campfire light; both FFSeraph asset
  variants continue using the Android engine. Pixel-perfect whole-scene device
  parity and an interactive route are not claimed.

New suspend captures use `.ffsave` plus required `SUSP` data: native anchor
and at most 12,000 continuation inputs. This is bounded reconstruction,
not direct serialization of every runtime owner. Legacy readers/fixtures
remain, including `.ffs` for New Game sessions without a native anchor.

## Next work

1. Continue from Map 806 through the walk-on exit at (19,3) to Map 807.
2. Extend direct runtime snapshots with explicit owner schemas and
   restoration tests; retire older writers after equivalent coverage exists.

Original #670 snapshot, continuous normal-difficulty campaign proof, complete
direct runtime snapshots and interactive retail visual comparison remain
outstanding. No new genuine original-behavior RE blocker was found.
