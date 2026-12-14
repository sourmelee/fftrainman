# Changelog

## Unreleased

- Make the portable Windows executable the standard launch path. Build it
  with one PowerShell command, or refresh the game binary with `-GameOnly`.

- Label CTest contracts, retail runs, replays and Windows frontend tests.
  Make extracted retail data roots configurable.
- Add a read-only current observation mode to the battle capability census.
  Current preflight counts are reported separately from historical admissions.

## 0.1.290 - 2026-11-30

- Apply scripted Party Memory changes to the saved Recollect counters
  and refresh the eight original member equipment records.

## 0.1.289 - 2026-11-30

- Support field messages that retain the current dialogue page and append
  a new page using the original page-turn timing.

## 0.1.288 - 2026-11-30

- Inventory retail field events, battle scripts and formations from the
  active Android import and the installed Mobile chapter archives.
- Run the Mt. Gulg encounter’s mixed and scripted attacks through the shared
  battle-script services. Use the original 256-controller effect pool for
  nested battle effects.

## 0.1.287 - 2026-11-30

- Preserve retail music sample intervals when importing an Android OBB.
  Recover them for existing portable imports from the matching OBB.

## 0.1.286 - 2026-11-30

- Bind field animation effects to map tiles and mixed screen/tile
  coordinates. The Inside Mt. Gulg scene completes.

## 0.1.285 - 2026-11-30

- Load native saves across the audited Android 1.1.9 and 1.2.0 extracts.
  Retain exact verification for recorded session endpoints and legacy replays.
- Default to data imported beside the portable launcher. Use the game's
  compatibility check for the launcher's **Check save** action.

## 0.1.284 - 2026-11-30

- Automatically choose available game data that matches the numbered saves
  when their data fingerprints agree. Play uses the verified folder shown
  in the launcher. Explicit data selections remain available.
- Show the save list's specific data or file error when a slot is rejected.

## 0.1.283 - 2026-11-30

- Restore fixed-width native sessions in the Windows Load Game menu and retain
  their recorded layout when continuing or writing another exact checkpoint.
  Keep the original gameplay-data and endpoint checks.

## 0.1.282 - 2026-11-30

- Run Hecatoncheir’s Curse Breath through the existing shared battle-script
  services. Verify group damage, Curse, rendering and replay in the Cave of Dread.

## 0.1.281 - 2026-11-30

- Execute battle-script conditions that read the last hit and actor identity.
  The Outcast’s original revival and magic-finisher branches now run through
  victory and field return.

## 0.1.280 - 2026-11-30

- Enable native saving at the ship’s chapter-ending prompt once its
  persistent resume flag is set. Reloads continue into the next chapter
  without reopening the prompt.

## 0.1.279 - 2026-11-29

- Apply the original masked field application flags and honor the party-menu
  and script-button flag. Clear the Map 1201 stop and verify the campaign
  route through the gryphon landing on both asset sets.

## 0.1.278 - 2026-11-29

- Compare native game files, retry bookmarks, and captured native stop
  prefixes from Debug Tools. Show party, equipment, vitals, inventory,
  story data, and RNG changes. Verify exact endpoints before comparing.

## 0.1.277 - 2026-11-29

- Add a manual issue report in Debug Tools. Save the last presented gameplay
  pixels with recent inputs, current engine diagnostics and display settings.

## 0.1.276 - 2026-11-29

- Keep named retry bookmarks under Debug Tools. Choose between a safe field
  reload and a verified bounded session. Reopen either paused and require
  confirmation before replacing the current session.

## 0.1.275 - 2026-11-29

- Add the read-only Battle Inspector to Debug Tools. Show live waits,
  pending actions, combatant status and recent observed results. Hide enemy
  HP, MP and statuses until requested.

## 0.1.274 - 2026-11-29

- Browse completed stop captures from Debug Tools. Pin a bundle past history
  rotation, copy its diagnostic, or verify and open its exact prefix paused.
  Keep map-entry recovery separate from exact continuation.

## 0.1.273 - 2026-11-29

- Add the read-only Story Inspector to Debug Tools. Show nearby visible
  interactions and possible exits, current waits, and a copyable diagnostic.

## 0.1.272 - 2026-11-29

- Support scripted level and job changes through the existing stat refresh
  and job-change logic. This clears both progression commands in the
  reunion after Styx.
- Defeat Styx on both Android and Mobile assets using ordinary menu and
  battle inputs.

## 0.1.271 - 2026-11-29

- Fill the adaptive viewport with party menu, shop, Help, and game file
  panels. Keep pixel-art sprites and typography proportional and align
  mouse selection with the expanded panels.
- Use the selected aspect ratio for the adaptive title, options, controls,
  and debug pages. Scale a panel down when the available viewport is smaller
  than its design size.

## 0.1.270 - 2026-11-29

- Compare shop equipment against each active party member using the
  original Attack and Defense rating rules. Include current job sprites,
  ownership counts, projected stat changes and two-handed tradeoffs.
- Keep the comparison open when choosing quantity, and use the same
  responsive stock layout for rendering and mouse selection.

## 0.1.269 - 2026-11-29

- Run the Underwater Temple guard's Temptation through the shared battle
  action runner, including its per-target rolls and Confuse application.
- Replay the Map 1004 stop to a guard victory and reach Map 1009 on
  Android and Mobile assets.

## 0.1.268 - 2026-11-29

- When a legacy asset folder contains two copies of a weapon texture key,
  use the compatible PNG if the retained swing animation's crop origins
  fall outside the DAT canvas. Keep the original texture key and lifetime.
- Verify the Underwater Temple guard encounter on both asset sets.

## 0.1.267 - 2026-11-29

- Play absolute-coordinate field effects that combine independent animation
  layers with solid rectangles. Field effect animations share the original
  eight-orientation transform with battle.
- Release held screen animations when the field gives way to battle.
- Verify the ordinary Rusalka continuation through Map 209 and Formation 133
  to Map 1001 on Android and Mobile assets.

## 0.1.266 - 2026-11-29

- Defer decoding the Mobile overlay when starting in Android artwork. The
  first switch prepares the overlay on a worker and publishes it as one set.
- Add advancing-scene paint and frame-time percentiles to the desktop
  benchmark. Exercise 6× integer cover in the rendering contracts.

## 0.1.265 - 2026-11-29

- Automatically keep a bounded native prefix and the attempted input when
  a native session stops. Preserve the existing map-entry recovery and
  legacy replay evidence paths.
- Verify the ordinary Bubbly Water return through Rusalka and into Map 209
  on both asset sets. Preserve the field effect 6/53 stopper.

## 0.1.264 - 2026-11-28

- Bind the Mobile artwork overlay to the selected, verified Android base.
  Preserve Android play for folders that match older saves and show the reason
  when an overlay cannot be used. Add a read-only native save compatibility
  check and a launcher control to return to imported game data.
- Pin the FFOracle 0.42.0 converter catalog. Expose opt-in palette review
  drafts and use verified retained Mobile textures in OBB-only imports.

## 0.1.263 - 2026-11-28

- Remap desktop function-key actions in Controls and assign two-button
  controller shortcuts. Migrate both earlier version 2 Controls layouts
  to named bindings while retaining Dash.

## 0.1.262 - 2026-11-28

- Switch artwork with F1 during play. Presentation uses a validated PNG
  overlay while the game retains its original data and texture owners.
- Allow Play to use an existing extracted game-data directory so saves
  can load with their original data fingerprints.

## 0.1.261 - 2026-11-28

### Changed

- Package the Windows launcher and the pinned FFOracle converter as
  separate executables. Discover OBB and Mobile scratchpad files beside
  the launcher or in a chosen folder. Select artwork before starting the game.

## 0.1.260 - 2026-11-28

### Added

- Add a desktop launcher with Android, direct Mobile, and Android with
  Mobile artwork profiles. Import from an original Android OBB, selected
  Mobile scratchpads and an optional JAR using FFOracle's approved recipes.
- Validate PNG output and keep the active profile available during a
  rebuild. Remember the selected sources for repeat imports.

## 0.1.259 - 2026-11-28

### Fixed

- Give the title-screen Options help text its own space below Back and
  keep the instructions inside the panel at desktop window sizes.

## 0.1.258 - 2026-11-28

### Fixed

- Pace the Windows campaign window with a 30 Hz frame clock. Field and
  battle keep their existing frame counts, including during replay.

### Added

- Hold Shift or left bumper to dash in controllable field areas. Release
  resumes ordinary walking when the current tile finishes. Config exposes
  separate bindings and imports existing controls preferences.

## 0.1.257 - 2026-11-23

### Fixed

- Apply the flat camera's depth clipping to field effects. The renderer now
  accepts visible nonzero depth, composes depth through child effects, and
  keeps the existing draw order. This fixes stop #748 during the Map 300 rift.

### Verification

- Reproduced the old error from a copied recovery save and continued the
  same interaction to controllable Map 900 on both asset sets. Verified the
  old suspended effect frame, both depth planes, and parent/child transforms.
  See [the stop report](reports/field-effect-depth-257.md).

## 0.1.256 - 2026-11-21

### Fixed

- Select field character palette targets by native enabled bit 0x800, rather
  than visibility bit 0x400. Hidden enabled actors now receive palette resets.
  This restores Alba at the Mazewood campfire and the player after Bubbly Water.
- Preserve the original endpoint fingerprints when replaying the archived
  0.1.255 campfire and 0.1.254 quest sessions; no save-format change is needed.

### Verification

- Freeze 64 original ARM group/named palette-target profiles. Both campfire
  routes check all four character palettes, rendering, restoration and cleanup.
- Original Mobile scene inspection finds no Android 6/51 light request;
  32 original JVM fire frames and 36 palette cases match FFOracle.
- Verified all 326 Release CTest cases across the full run and a focused rerun.
  Four older tests needed their palette eligibility assertions corrected to
  follow the original enabled bit. Their actor state checks were preserved.

## 0.1.255 - 2026-11-21

### Fixed

- Preserve the original FillCircle color argument order in field and shared
  battle rendering: first color at the center, second at the rim. The Mazewood
  campfire's retail 6/51 light now fades outward instead of forming bright rings.
  No map-specific light, asset change, palette change or gameplay change.
- Correct the earlier torch test's reversed falloff expectation using original
  ARM GL arrays. Keep historical fixtures intact and retain the existing logo path.

### Verification

- Reproduce Map 103, story bank 3, event 1 through normal controls from an
  archived native save. Check Diana's line, Gramps's approach and completed
  entrance, cleanup, expanded views and deterministic `.ffsave` restoration
  on both supported asset variants. Pre-fix gameplay fingerprints remain exact.
- Verify 24 original retail controller states / 32 circle fans and pass 10
  focused CTests plus 31 relevant FFOracle tests. Full 325-test suite not run.
- Preserve before/after native frames. Alba's pre-existing silhouette remains
  unresolved; no complete screenshot or original Mobile JVM parity is claimed.

## 0.1.254 - 2026-11-21

### Fixed

- Implement the original field map-flag camera-clamp owner: selector 5
  updates flag 0x100, camera bounds and the live map-reference query.
  Preserve archived unsupported-boundary validation before adopting it.
- Check 256 original ARM profiles and the retail opcode corpus: 101 packets
  in 91 bank/map contexts gain dispatch support, with no remaining selector
  gap in the 552-packet corpus. This is not a count of completed events.
- Resume the exact Gypsy stop, defeat Formation 88 and complete the Bubbly
  Water scene on both asset sets. Verify matching state and reward-safe reload.

### Added

- A native-session probe that restores matching headless checkpoints,
  checks rendering for state changes, and captures the next failed input's
  successful prefix in a fresh `.ffsave` output directory.

### Verification

- Eight focused current-version CTests and 59 relevant FFOracle tests pass.
  The complete starting 0.1.252 baseline also passes all 321 CTests.
  The full current 322-test suite has not been run.
- The exact cutscene endpoint renders the player black; ordinary reload
  restores normal appearance. Gameplay completion does not close that issue.

## 0.1.253 - 2026-11-20

### Added

- Store new bounded suspended sessions in native `.ffsave` containers using
  a required, versioned `SUSP` continuation. Ordinary saves remain unchanged.
  Ordinary loading refuses to discard a session; the frontend stages and
  verifies its endpoint before publishing it. Keep legacy suspend readers.
- Expose session purpose to summaries and the canonical dump. FFOracle 0.39.0
  independently inspects and losslessly preserves these files, and refuses
  edits that would invalidate their anchor or continuation.
- Verify active-battle suspend, cancellation, corruption rejection, continued
  determinism and historical checkpoints. Reproduce the original weapon
  comparison fingerprints against the current engine.
- Continue the five-member copied route through Faerie Forest to the Gypsy
  scene on Map 801. Preserve its map-flag implementation gap as a bounded
  native session, before the failed input.

## 0.1.252 - 2026-11-20

### Added

- Run formation battle-script initialization through the live VM before
  character appearance. Each present actor starts its own mode-0 frame,
  with first-frame execution in original slot order and retry ownership.
- Cover all three distinct formation records with initialization hooks,
  including appearance changes, Toad and the solo-Sarah no-death branch.
  Verify original ARM call ordering over 32 synthetic profiles.
- Continue the copied Rusalka route through the frog scene, party restoration,
  sewer entrance and Formations 71/72 to Map 702. Android and Mobile
  produce matching persistent Map 701 state and cold-load/render it.
- Further ordinary-input verification passes Formation 74 and reaches
  Eduardo's Map 705 joining scene. Five-member party state and the 3 JP
  award survive cold load on both asset sets with matching state and RNG.

## 0.1.251 - 2026-11-20

### Fixed

- Read weapon healing and drain flags from the original 16-bit item field
  at `+0x26`. Previously the item price at `+0x14` could cause ordinary weapons,
  including Mythril Sword, to heal or drain and could disable Blood Lance's drain.
- Preserve historical price-derived behavior during old checkpoint validation,
  with an explicit profile transition for continued play. New native save loads
  use corrected item flags. Suspend format 2 records its runtime epoch and
  continues to read format 1.

### Verification

- Added 128 original ARM weapon/physical-attack image pairs, all 231 retail
  weapons, and Iron/Mythril/Blood Lance HP-transfer and number-display checks.
- Reproduced the reported recovery from a copy of Save 1 through an ordinary
  field encounter. The correction removes it. Save 19's encounter reaches the
  same final fingerprint before and after the correction.

## 0.1.250 - 2026-11-19

### Fixed

- Route Eye Gouge through its retail battle script and shared physical-damage
  and conditional Blind payloads; retain archived Spell 409 stop validation.

## 0.1.249 - 2026-11-19

### Fixed

- Preserve archived Asmodai scripted-action, player-model and field-cleanup
  stop validation when upgrading replay checkpoints.
- Synchronize the research harness version display with the checkpoint runtime.
- Draw all eight native field-sprite orientations in flat and perspective
  rendering, fixing the quarter-turn stop after Asmodai.
- Draw all eight native battle-effect animation orientations, fixing the
  quarter-turn rendering boundary encountered during the Asmodai battle.
- Repair field member appearance after merge: item offset28, member offset31
  with target32-33, timer offset34, and live party ownership through
  `FieldBanks::partyReferences`. Matching members do not bypass later conditions.

### Added

- Allow saving at the scripted chapter-ending save scene after Asmodai.
- Route the retail Caustic Spittle script through shared damage, status and
  presentation owners, with original ARM payload profiles.
- Route the retail Missing script through shared per-target MP formula,
  status and presentation owners.
- Route the retail Decisive Shot script through the shared formula and
  damage-phase owners for its target and self attacks.
- Route the retail Doubleshot script through the shared physical-action owners
  for its six scripted attacks.
- Start standalone scripted party Attack, magic and item actions through the
  existing action scheduler and live status-display cleanup owner.
- Finalize retained field-effect endpoint objects during field-scene cleanup,
  while preserving explicit boundaries for objects without field ownership.
- Support the battle-script player-model operation using the live model and
  wait-animation owners, including appearance override removal.
- Route the retail Upheaval action script through the shared battle-script
  owners, including its formation-specific formula and damage branches.
- Route the related Stunner and Silence status-action scripts through the same
  per-target battle-script owners, including their formation-specific branches.
- Route the retail Blindga action script through the shared battle-script
  owners, including its per-target Flash payload and formation-specific paths.
- Battle actor rendering now composes native XY presentation scale after
  flip and Z rotation, preserves identity, and retains explicit Z-scale,
  zero-scale and nonfinite-scale boundaries.
- Verify Map 1000 story-bank3 Event25 against retail `mpkh3.dat`/`mpk3_*`
  archives and add independent flag, variable, and timer appearance tests.
  Item and timer appearance predicates remain unsupported boundaries.
- Field walking durations now support native special-speed indices 128-255
  and preserve native zero-duration values; sentinel durations remain tied to
  live cached game state.
- Save, Load and Replay State slots display the localized field location.
  Native saves record the current banner's map-name ID as optional metadata.
- The world-map minimap draws in the upper right with a camera-relative
  terrain view and the original event and player marker rules.
- Display options offer experimental Android field perspective, off by
  default. Compatible field frames use the original camera, zoom and fog
  geometry, and unsupported effect frames use the flat renderer.

## Unreleased — Windows full-set repair (no gameplay change)

- Frontend tests no longer crash at exit: `presentationCache` (GDI+ objects)
  is released before `GdiplusShutdown`. Fixes title/system/ability/job/row menu
  frontends and `presentation_matrix_battle`.
- `ffseraph_narration` prints an exception code and module-relative stack on an
  unhandled crash; MSVC builds write `ffseraph_narration.map` to resolve it.
- Story test harnesses continue from the replay's upgraded journal (keeps the
  0.1.220 anchor-profile markers): 8 field/capture live stories.
- Exact-frame goldens shifted for the 0.1.220 anchors (outcomes verified
  identical): battle controls/player action/menu/end/counter-miss, random
  encounter.
- Stale expectations updated: Curse in the ailment family, op 0x17 owned,
  filtered screen surround, record-bounded animation loops, summon routes in
  the execution sweep.
- Windows full set: 315/315 pass (was 290/315 on 0.1.220).

## Unreleased — adaptive presentation, UI layout and gameplay zoom

- Presentation is split into simulation, scene, physical and UI coordinates
  (`src/presentation.h`, `src/presentation_layers.h`). Adaptive presentation is
  the default; Original presentation (Shift+F7) is the previous pipeline.
- Aspect presets Auto, 16:9, 4:3, 5:3 (Original) and custom; centred viewport,
  never stretched; windowed client-size presets and borderless full screen.
- Battle zoom: integer Auto Cover (default), Auto Fit, Manual 1–12×, opt-in
  Fractional 1.00–8.00×. The native 640×384 battle composition is scaled and
  cropped only at presentation; optional presentation-only "keep combatants
  visible" pan and a cropped-combatant hint.
- Field zoom (Auto, Manual, Fractional), independent of battle zoom; Expanded
  View renders the logical area of the viewport, including partial edge pixels.
- Independent UI scale (50–200 %, whole-pixel by default; Fractional UI opt-in),
  adaptive anchoring of every in-game UI family, safe margins, Original UI layout.
- Screen-wide effects (battle B layer, startup white, item-result fade, field
  DrawFade and flash, battle white/ending frames) cover the complete viewport
  in their original order; Original presentation also covers Expanded View.
  The field screen filter continues with its edge colour over expanded scenery.
- Options → Display page; F7 / Shift+F7 / `[` `]` `\` / Shift+`[` `]` hotkeys;
  `preview-display.cfg` version 2 with version 1 migration; snapshot flags and
  `--presentation-matrix`.
- Tests: `presentation_geometry_contracts` (portable),
  `presentation_render_contracts` (GDI+ synthetic),
  `presentation_matrix_field` and `presentation_matrix_battle` (real states,
  gameplay invariance). No checkpoint runtime/version bump: saves, Replay
  States and journals are unchanged.

## 0.1.227 — Map 2011 job and magic grants

- Field scripts can learn and forget jobs and personal or shared magic.
  The Map 2011 Summoner conversation now grants the job and Sylph.

## 0.1.226 — Watchbeast aftermath and field recovery

- Load and draw the animated field background when the Watchbeast aftermath
  moves the party from Map 2010 into Map 2011.
- Keep the original runtime error if painting a stopped scene also fails.
- Capture direct recovery before a fresh field map load, including sessions
  started from a native save. Resume it from the title or pause menu.

## 0.1.225 — Prologue chapter-end save

- Map 9 waits for **Next chapter** or **Save**. The original save notice
  opens the numbered save scene, and loading that save returns to the gate.
- Existing replay journals retain the earlier auto-advance along their
  recorded prefix.

## 0.1.224 — Bomb's Self-Destruct on Map 2014

- Bomb's retail Self-Destruct runs in the shared battle script interpreter,
  with lost-HP damage applied by the original caster-and-target HP mode.
  Formation 96 can complete victory and return to the field after the blast.
- Save loading accepts 0.1.223 checkpoints.

## 0.1.223 — Watchbeast status condition on Map 2010

- Battle-script status conditions use zero for an out-of-range actor slot
  or status field and ignore the associated clear. Watchbeast's formation
  153 can continue through its missing-actor branch.
- Save loading accepts 0.1.222 checkpoints.

## 0.1.222 — Timed ATB reset on Map 2010

- Timed status 16 clears the target's command, guard and temporary boosts,
  then restarts its ATB wait through the shared battle scheduler. The retail
  Chapter 1 route now continues beyond spell 390 in formation 153.
- Save loading accepts 0.1.221 checkpoints. See the
  [Map 2010 milestone](reports/map2010-atb-reset-milestone-222.md).

## 0.1.221 — 2026-11-12: battle member switching, script ACTION default target

Two stops Jack hit on Map 1803.

- Battle command menu: Left/Right passes the menu to the next waiting party
  member, as the original switch key does (`BattleMenuExec`, KeyTrigger 0x82,
  libjniproxy.so_new.c:66482; same tail as the move buttons / swipe in
  `BattleMenuMain`; FFOracle `ffd/battle/menu.py` `_pass_menu_on`, oracle-checked
  by `tools/btlmenu_oracle.py`). SE 1, `EndBattleMenu(0)`, pop the queue head
  and open its menu if it can act, the old member's wait pose if state bit 25,
  then `AddMenuQueue`. HIGH (decompile + FFOracle). Left/Right is the desktop
  binding for key 0x82 and only applies on the command list itself, not in
  item/spell grids or target selection (FFSeraph choice).
- BSC `ACTION` (`BSC_SetAction`, :101313) with no `TARGET` in the frame: the
  record's target byte (item +0x1f, magic +0x44, command +0x1c) picks a
  `BSC_SetTarget` mode — 2 → own side's group (party 1 / monster 5), 8 → the
  other side's group (party 5 / monster 1), otherwise one opponent (party 4 /
  monster 0); the pass mode/target stay as they were and +0x618 takes the
  existing pass target. Matches FFOracle `ffd/battle/action.py`
  `bsc_set_action`. HIGH. Killer Mantis (formation 180, script pc 5129,
  `ACTION 00 0001` = Attack, target byte 0x85) now attacks instead of stopping.
  The party-side BSC action paths keep their explicit-target stop.
- Archived checkpoints that stopped on either message keep replaying to it.
- Tests: `battle_menu_contracts` +1 group (switch order, queue rotation, KO
  head, no-flag / state-0 / empty-queue no-ops); `battle_action_request_contracts`
  +1 group (all four target-byte classes, magic, missing record, archived stop).
- Linux: those two, `battle_controls_contracts`, `bsc_target_contracts`,
  `battle_damage_live_story`, `battle_spells_live_story`, `debug_party_live_story`,
  `title_checkpoint_contracts` pass. `battle_menu_live_story` /
  `battle_controls_live_story` fail with the same messages as the 0.1.220
  Windows run before these changes (pre-existing).

## 0.1.220 — 2026-11-12: original effect anchors adopted, monster random target (97 of 97)

Jack approved adopting the ARM anchor rule and updating exact-frame goldens
whose only change is anchor timing.

- Destination effect anchors (0.1.217 rule, `MtxEfcData::CalcAnchorPosition`
  reads MovePos `+0x1c/+0x20`, ARM HIGH) are the default again;
  `legacyEffectAnchors_` defaults to false. Moogle Dance completes; Debug-party
  sweep 97 of 97 (Moogle Dance 248 frames, Drain Samba 144).
- Journals recorded before 0.1.220 (except 0.1.217) replay their history with
  drawn-position anchors; when that history hit a differing frame the replay
  journal gets the old `battleEffectAnchorProfile` marker at its start and an
  adopt marker at the save point (same pattern as the other profiles).
- `SetAtkTargetBuf` mode 6 (`SetRandomTarget`, monster side; FFOracle
  `ffd/battle/auto.py`, ARM `tgtbuf`) is owned when mask bits 1–2 are clear:
  target buffer from the random-target path, mask stored at `+0x7e98`.
  Checkpoints whose archived stop is "Spell action target mode 6 requires its
  native owner" keep replaying to it (`retainTargetMode6`).
- Tests: `debug_party_story_tests` restores from the replay journal
  (`replay.checkpoint().journal`), not the source journal, so the profile
  markers survive. `battle_damage_story_tests` goldens updated for anchor
  timing only: RNG draws 5→6, script cursor 6854→108121, instructions 41→61,
  completed frames 5→7; HP 63/43 and positions unchanged.
- Linux: sweep 97/97, native saves, debug_party and battle_damage pass; slot-14
  and a resaved 0.1.220 copy replay. Windows full set launched 07:23 and not
  yet read (see HANDOFF); further golden updates may follow from it.

## 0.1.219 — 2026-11-12: random actor turns, party lineup (slot-14)

Built on main, which also carries the adaptive presentation work listed under
Unreleased above.

- Field actor queue commands `0x1a` / `0x1b`, random turns: a face in place
  whose direction comes from `CommandToMoveDir` cases 6 / 7 with one
  `GameClass::Rand` draw (2 or 3). Checked against 40 original ARM runs
  (every look × draw), including the original's quirk that `0x1b` facing down
  turns down again on a draw of 2.
- Field event op `0x17` SetPartyLineup: empty slots 0–7, `SetPartyMember` for
  slots 0–4 (chara s8, value), then `PartyMemberAway`.
- Archived stops at either keep replaying to their stop.
- Jack's slot-14 (Map 1701, "Actor queue command 27") now runs on through Map
  1700 for 5,200 ticks with no stop (op `0x17` was the next one).

## 0.1.218 — 2026-11-12: drawn-position anchors are the default again (96 of 97)

- The destination anchors of 0.1.217 are ARM-correct but change timing in
  almost every battle: the hit knockback of the first New Game battle already
  binds the target and anchors on it (old rule: the target slides about 19 px
  and walks back; original: 405 → 400). The exact-frame golden tests and the
  native-save continuation (which then reaches the unowned enemy "Spell action
  target mode 6") fail. Changing the timing baseline is Jack's call, so the
  drawn-position anchors are the default again.
- The 0.1.217 code stays: a journal recorded by 0.1.217 replays with the
  destination anchors it used, and continuing it appends a
  `battleEffectAnchorProfile` input that switches back at the save point.
- Moogle Dance (script 186) runs only with the destination anchors; otherwise
  it keeps its stop (96 of 97).
- Windows run of 0.1.217: 36 of 39 (`native_save_contracts`,
  `battle_damage_live_story`, `debug_party_live_story`); all three pass again
  here. See `reports/player-abilities-milestone-218.md`.

## 0.1.217 — 2026-11-11: effect anchors on the MovePos destination (97 of 97)

- Battle effect anchors on the base or target actor read the object's MovePos
  destination (`placement.home`, MtxObjCtrl `+0x1c` / `+0x20`), not its drawn
  position (`+0x28` / `+0x2c`). An ARM run of `MtxEfcData::CalcAnchorPosition`
  shows the read; the bound layers write the drawn position. A layer bound to
  the actor it is anchored on therefore no longer drifts: Moogle Dance used
  to leave its caster at x ≈ 36,700. 25 other abilities change their turn
  length with the same outcome: 22 shorter (dances, songs and arts by up to
  113 frames), 3 longer by 2 frames (effects started mid-walk now anchor on
  the destination).
- Story checkpoints recorded before 0.1.217 replay their history with the old
  anchors. If that history reached a frame where the two differ, the
  journal gets a `battleEffectAnchorProfile` input at its start and an adopt
  input at the save point, like the field-teleport profile.
- Shared action script 186 (Moogle Dance) is admitted: all 97 abilities that
  stopped in the Debug-party sweep now complete, with no HP or status outcome
  changed against 0.1.213. See `reports/player-abilities-milestone-217.md`.

## 0.1.216 — 2026-11-11: BSC row write (96 of 97)

- Battle scripts write actor parameter 50, the row, as `BSC_SetParamValue`
  does: `+0xa0 = value & 1`, then `SetPlayerBasePos` (the base x). Nothing
  walks the actor there; it moves at its next return home.
- Shared action scripts 169 (Battle Orders) and 176 (Misty Charge) are
  admitted. Both complete (96 of 97); only Moogle Dance still stops. See
  `reports/player-abilities-milestone-216.md`.
- The battle sweep (`tools/battle_execution_sweep.cpp`) records each actor's
  row and base x before and after the trial.

## 0.1.215 — 2026-11-11: animation records as SetAnimeData reads them (94 of 97)

- Animation records (`btlanm_sp.dat` and the other MtxAnm archives) are read
  as `MtxAnmCtrl::SetAnimeData` reads them: from the table offset, with no
  size. An empty entry (53 in btlanm bank 4) reads the record stored there,
  the next non-empty entry's; a loop index past an empty loop table reads on
  into the key table (btlanm 4/97). Both used to stop ("Truncated animation
  entry", "Animation record span exceeds subsection").
- Shared action script 62 (Argy) is admitted. Chakra and Argy complete (94 of
  97). See `reports/player-abilities-milestone-215.md`.

## 0.1.214 — 2026-11-11: STATUS_BITS, back-attack flag, payload 57 (92 of 97)

- Battle scripts: opcode `0x37` STATUS_BITS (set or clear bits in a status
  field of the selected actor, as BattleScriptExec does inline).
- Shared action scripts read and write the bank-5 flags below 0x1000
  (`+0x7de8`; bit 2 is the back attack).
- ATK_CAST payloads that remove statuses (status mode 2) go through
  `generalMagicDamage`: payload 57 matches the original on all 42 ARM profiles
  (`script_payload_contracts` grows to 2184 images). A scratch run over all 113
  bank-1 payloads: 109 match, 323 / 328 / 388 / 502 keep their guard, no
  differences.
- Shared action scripts 57 (Unicorn), 100 (Final Thrust) and 196 (Midareyuki)
  are admitted. 3 more abilities complete (92 of 97). See
  `reports/player-abilities-milestone-214.md`.
- Correction to the 0.1.213 notes: `ACTION ability 1` (Attack) from a party
  actor already had its owner (0.1.189).

## 0.1.213 — 2026-11-11: party ACTION, Zantetsuken, 89 of 97

- Battle scripts: `ACTION magic` / `ACTION item` from a party actor
  (`BSC_SetAction`, side-0 branch) with an explicit target. `ACTION ability 1`
  (Attack) already had its owner (0.1.189); other ability ids and the default
  target selection keep their stops. See
  `docs/BATTLE_SCRIPT.md`.
- Shared action scripts 185 (Iai), 192 (Alabaster Veil) and 848 (Crystal Eye)
  are admitted. The last bank-1 record now ends at its section end, so script
  848 parses.
- Technique records of categories 16 and 19 are owned (records 213 and 233);
  `technique_magic_contracts` grows to 2304 original ARM images.
- `ChrActionExec` action 27, `EneActionZanntetuDead` (Odin, Iai): fade, three
  sliding strips for static monsters, sound 0x68. See
  `docs/BATTLE_ZANTETSUKEN.md`.
- 3 more abilities complete (89 of 97): Odin, Iai, Alabaster Veil. See
  `reports/player-abilities-milestone-213.md`.
- The user's formation-6 stop on Map 1 (script 848) replays 3000 ticks with no
  stop.
- New test `party_action_contracts`.

## 0.1.212 — 2026-11-11: summons, Chapter 1 title card, story ops

0.1.211 was never committed: it was the working tree between commits, which
was also built and played on Windows. Its save states (runtime "0.1.211")
replay as an older version.

- Add battle script opcodes `0xdc` / `0xdd` SHOW / HIDE and `0xfa` / `0xfc`
  EVENT_START_ON / _OFF (`0xfb`, the revive variant, keeps its stop).
- Battle effects bind btlanm bank 5: the summon images (`mon{id}_0`, or a
  character image above 0x200) under reference key 0x5000000 | id. Effect
  cells that run past their texture sample its edge (GL_CLAMP_TO_EDGE).
- 14 more abilities complete (86 of 97): Sylph, Chocobo, Ramuh, Titan, Shiva,
  Ifrit, Phoenix, Leviathan, Alexander, Diabolos, Bahamut, Dance of Veils,
  Dark Judgment, Gigaflare. 2142 original ATK_CAST payload images now match
  (payloads 9, 49, 51–56, 58–62, 135 and 203 added). See
  `reports/player-abilities-milestone-212.md`.
- Field: actor queue commands `0x0c` / `0x0d` (rise / descend one cell, 256
  original ARM runs), timed oblique changes of op `0x43` with their wait, op
  `0x09` EquipItem, and the chapter title cards (bank-7 entries of the
  localisation table, e.g. "Chapter 1 — Reckoning" on Map 1603).
- The archived stops at Map 1708 (actor command 13) and Map 1603 (title card
  7/13) replay and continue.
- New tests: `story_ops_211_contracts`, `field_actor_fly_contracts`,
  `summon_effect_canvas`; `script_payload_contracts` grows to 2142 profiles.

## 0.1.210 — 2026-11-11: end of the Prologue

- Add field event op `0x61` SetConnect and its wait (kind 0xa, ended by
  `connect_end`). The retail chapter-end menu (Next chapter / Save / Shop /
  To title screen) is not drawn: FFSeraph has no store and takes "Next
  chapter" at once. See `docs/FIELD_PAUSE_MODES.md`.
- Add field event op `0x2e`, the layer auto-scroll speed.
- Add field event op `0x71`, party side and item bag (bags 0 and 1).
- A bank-5 special outside 0, 2–8 reads 0, as `GetVariable` does.
- The 0.1.209 stop on Map 9 ("Unimplemented field opcode 97") replays through
  the map change to Map 1500 and runs on there.
- New test `chapter_gate_contracts`.

## 0.1.209 — 2026-11-11: technique spells, stun word, bottom-message wait

- Add battle script opcode `0x11` BOTTOM_MSG_WAIT (wait bit 0x200). The
  Watchbeast script on Map 1009 ("The Guardian is charging up!") continues
  past pc 6076; replayed from the archived 0.1.204 stop of the same fight.
- Add the technique spell family: direct casts of records in categories 4, 5,
  6, 8, 9, 10, 11 and 17 with no effect, HP modes 1–3 or MP mode 1, status
  mode 0–2 and any timed statuses. They run through a full port of
  `SetMagicDamage` (HP modes 1–4 with drain and undead reversal, MP damage and
  drain, status modes 1 / 2, all 18 timed kinds), which ATK_CAST payloads now
  share. 2048 original ARM images, RNG counts and service orders match.
- Add the stun word effect (`PlayStanEfc`: effect 0/2, texture2 cell x = 80,
  width = 72) and admit Aim: Legs (script 147), which needed it.
- The Watchbeast fight replays past Soul Despair (spell 385) and returns to
  Map 1009.
- 15 more abilities complete (72 of 97): Noxious Gas, Flash, War Cry, Roar,
  Lovely Lullaby, Restful Refrain, Dire Dirge, Cure Waltz, Drain Samba, Osmose
  Dance, Heal Waltz, Aim: Legs, Mighty Guard, Stunner, Image. See
  `reports/player-abilities-milestone-209.md` for the 25 that remain.
- New test `technique_magic_contracts`; `battle_effects_contracts` gains the
  stun word; `shared_magic_contracts` moves its unowned-category probe from
  category 8 to 12.

## 0.1.208 — 2026-11-10: back-attack effects, scripted cast payloads

- Fix "Mirrored battle effect canvas is not connected": in a back attack,
  effects are drawn inside the same mirrored scene matrix as the actors.
- ATK_CAST owns every payload record a player action script casts, through a
  generic `SetMagicDamage` for plain HP, status and timed records. 1554
  original ARM images match, including the payloads admitted in 0.1.207.
- Add ATTACK sub-operations 1 / 2 (ATK_MAGIC; 312 original ARM images) and
  value bank 1, the per-actor script words.
- Add the lowered factors (timed statuses 7, 9, 11): setter, interval pass
  and status palette, each against original ARM vectors. The status palette
  also owns the state / act events (state bits 26 and 3, act bit 2).
- The parent cast finishes its apply / return steps with the payload id that
  ATK_CAST leaves behind.
- 17 more abilities complete (57 of 97): Enrage, Last Resort, Lancet, Lotus
  Strike, Vacuum Wave, Runic Requiem, Wonder Step, Trance, Attack: Vitals,
  Steal Hearts, Capoeira, Grand Delta, Meltdown, Malediction, Shock, Charge,
  Pommel. See `reports/player-abilities-milestone-208.md` for the 40 that
  remain.
- New tests: `mirrored_effect_canvas`, `script_payload_contracts`,
  `script_magic_contracts`, `factor_down_contracts`,
  `factor_down_palette_contracts`.

## 0.1.207 — 2026-11-10: player abilities

- Add battle script opcode `0x50` MOVE (relative, home, forward and absolute
  actor moves). Enemy and player scripts that stopped at "Opcode 80" continue.
- Shared action scripts: wire SHAKE (`0x32` / `0x33`) and ACTOR_ORDER (`0xe6`),
  and admit 40 more audited bank-1 scripts (5 to 45).
- ATK_CAST accepts every payload a direct cast already owns, not only the plain
  HP family (status sword arts, Bash, Dropkick, Taunt, Dragon Soul ...).
- 40 of the 97 player abilities that stopped in the Debug-party sweep now
  complete; the other 57 are listed by boundary in
  `reports/player-abilities-milestone-207.md`.
- Add `shared_action_admission_contracts`. Archived save states that stopped
  at these boundaries keep their recorded stop.

## 0.1.206 — 2026-11-10: Tent and Cottage

- Tent and Cottage are usable from the Item screen where the original Save
  eligibility script allows saving: the item event runs, one item is consumed
  and the menu closes (FFOracle `formats/field_use.md` 3.1 / 3.3).
- Add event ops `0x10` SetMemberHp and `0x11` SetMemberMp, which the retail
  Tent script uses (status repair, +1000 HP, +100 MP; Cottage is FullHeal).
  81 FFOracle ARM vectors match.
- The desktop party menu records a new profile (`fieldMenuRest`), so earlier
  save states replay with their recorded behaviour.

## 0.1.205 — 2026-11-09: native RPG saves

- Add versioned native `*.ffsave` saves holding the persistent game state;
  loading follows the original init_load map entry without replaying inputs.
- Only the party menu (Save, Quick Save) writes native files; the title's Load
  Game reads them. F5 / pause Save State write `.ffs` save states; F6, pause
  Load State and the new title Load State read them, exactly as before.
- Replace `std::mt19937` with an identical-sequence MT19937 whose state can be
  saved portably; add `native_save_contracts` (format, continuation, cycles,
  legacy conversion and timing). Spec: docs/NATIVE_SAVES.md.

## 0.1.158 — 2026-11-06: five-position Row menu

- Add front/back row controls, picking, swaps and gaps for the five playable
  party positions; refresh the field leader and keep each member's row.
- Keep the original internal party table and shared low-level setters. Do
  not run the event wrapper's healing during formation changes.
- Record the new menu profile separately so historical checkpoints replay
  exactly. Cover44 original cases,1,024 model contexts and seven live replay
  specimens, with isolated save/reload and unchanged whole-battle outcomes.
- Keep live story progression paused at Lux. Job and Ability remain separate.

## 0.1.157 — 2026-11-05: generic battle item results

- Complete both victory handoffs to the shared result scene: grant drops once,
  preserve the original wait/fade, display item results and return to the field.
- Consume existing original result/scene and verified text contracts directly;
  retain stack caps, key-item handling, slot order and inactive-bag isolation.
- Verify the complete archived Android stop before safe-prefix recovery. The
  captured formation1 fight returns field control with one Potion and no extra RNG.
- Cover639 retail item records in76,680 result-boundary contexts, four deterministic
  checkpoints and265 covered Release checks; whole-battle admissions unchanged.
- Keep player saves/historical evidence intact and story progression on hold.

## 0.1.156 — 2026-11-05: Config, Quick Save and Save

- Add seven Config controls backed by original gameplay values and real audio
  category gains; retain existing host master/mute and soundtrack behavior.
- Connect original-gated Save to protected checkpoint slots. Add dedicated
  Quick Save, confirmation, title continuation and recoverable write/load failures.
- Consume the original map-load default needed by the save-eligibility common;
  preserve the VM query's side effects and keep rasterization read-only.
- Verify512 original scalar/selection cases, independent full journals, four
  replay/tamper specimens and262 Release tests. Retain unchanged battle outcomes,
  all3,046 baseline hashes and four current real saves.
- Keep story progression on hold; retain the captured item-reward boundary for
  the next generic battle-result batch.

## 0.1.155 — 2026-11-05: actor movement frequency and playable Lux

- Implement the shared0x20–0x24 frequency family at the original command level;
  named original calls resolve the prior frequency/alpha table-label error.
- Pass317 retail property subsequences in3,170 contexts; automatically complete
  231 prescribed literal queues, with86 classified remaining boundaries.
- Verify archived timing/checksums before an explicit zero-time replay profile
  transition; retain exact old evidence and deterministic upgraded journals.
- Finish Lux's arrival309 frames/eight dialogue records later, at15181/map500
  with player control. Verify walking and existing menu entry after arrival.
- Pass260 Release tests, retain identical whole-battle outcomes, and preserve
  all3,023 baseline hashes/four current real saves. Oracle/Smith stay read-only.

## 0.1.154 — 2026-11-05: generic flash setup and wait

- Integrate field0x2b color/signed-duration stores and unconditional shared wait;
  reuse the existing flash controller, completion trigger and drawing path.
- Pass207 retail sites in1,863 contexts and2,463 model/vector cases, including
  exhaustive signed durations, full queues, nested/parallel roots and rendering.
- Resume Lux249 frames through three dialogue records to the generic actor-alpha
  queue boundary at14872/map500/actor11/owner10/index2/command0x20.
- Pass259 Release tests and retain identical whole-battle census outcomes.
  Preserve3,005 historical hashes and explicitly retain one live Mobile Slot1
  update; no player slot is written or restored by the milestone.

## 0.1.153 — 2026-11-05: generic dialogue/display controls

- Implement shared0x30/0x31 mode/reset ownership, deferred message closure and
  separately scoped speaker/money gates from immutable Oracle contracts.
- Pass481 retail control sites in2,886 isolated contexts; retain20 original
  opcode cases plus204 lifecycle/text projections and event-loop checks.
- Validate the complete old failure and advance Lux788 frames through13 dialogue
  records to the generic0x2b flash boundary at14623/map500/event10/block95.
- Pass258 Release tests, retain identical whole-battle census outcomes and
  preserve2,990 historical hashes/four real saves. See the153 milestone report.

## Story evidence — 2026-11-05 (runtime remains0.1.152)

- Resume the Castle Lux route through the world map to Lux's arrival scene;
  preserve the exact0x31 dialogue-reset boundary and independent full journals.
- Record the tenth reached map, eight naturally exercised NPC records, a
  complete metadata-only control-family census and pinned Oracle authority.
- Keep runtime, admission, real saves and historical artifacts intact. Recommend
  the generic0x30/0x31 dialogue/display controls as the next story capability.

## 0.1.152 — 2026-11-04: generic NPC automatic movement

- Integrate shared actor pass masks, NPC selection, current-parameter waits,
  event-active movement and passive hits through existing field owners.
- Add4,024 original conformance observations and a complete retail NPC census:
  264 isolated passes/108 wrap gaps across372 records; preserve geometry guards.
- Verify the complete historical failure before resuming Castle Lux through the
  gate dialogue to restored field control at13579. Preserve real player saves.
- Pass all257 Release tests; retain identical battle-census outcomes and all
  prior artifacts. No broad presentation/menu pin changes or new RE blocker.

## NPC contract review — 2026-11-04 (runtime remains0.1.151)

- Reconcile existing collision/actor evidence with immutable Oracle wander
  authority and scope the next generic flat NPC/GetPassFlags implementation.
- Settle face timing and automatic command ordering with reproducible original
  binary captures; record selector/current-parameter/replay integration seams.
- Preserve runtime, admissions, story position, prior artifacts and real saves.
  Step #2 is not implemented; eight focused Release tests pass.

## Story evidence — 2026-11-04 (runtime remains 0.1.151)

- Resume ordinary Castle Lux walking after the targeting milestone and archive
  the next automatic NPC movement boundary, including complete failed-state
  replay, tamper rejection, independent journals and read-only render metadata.
- Set generic NPC wandering as the next field/story integration priority.

## 0.1.151 — 2026-11-04: generic BSC target ownership

- Bind one original target-selector owner across live BSC frames: modes0–12,
  last attacker, preset, self, previous and copied-action targets, with original
  filters, cursor fallback and RNG. Share nine saved target lists without
  altering existing revival/strike/Jump/admission predicates.
- Add 1,008 immutable-Oracle model target cases, native VM save/restore checks,
  full-corpus before/after measurement and separate milestone validation.
- Keep prior adapter/failure evidence and compatible0.1.150 saves reproducible.
  Commit the earlier coverage review; record the user's instruction to commit
  every completed milestone locally. Never push.

## Unreleased — 2026-10-30: coverage strategy review (runtime unchanged)

- Add a committed-Oracle subsystem adoption audit, whole magic/command/BSC
  entry-boundary census, reproducible isolated native probes and capability
  ranking. Preserve the distinction between entry coverage and full conformance.
- Recommend generic targeting/saved-target ownership, then Castle Lux story
  progression. Replace spell-by-spell planning in current handoff/roadmap notes.
  No runtime, admission, expected-output or pin changes.

## Unreleased — 2026-10-29: display controls and pixel text

- Fix expanded-view slowdown: explicitly optimize MSVC Release runtime/preview
  targets even when cached Release flags are empty, and avoid general palette
  arithmetic for unmodified map tiles. Add repeatable snapshot paint benchmarks.

- Add independent F8 expanded map views, F9 debug-panel visibility and F11
  borderless full screen, with shared display preferences outside save files.
- Fit the fixed view across the whole client area when debug panels are hidden;
  preserve aspect ratio, whole device-pixel scales and black borders.
- Render extra field/world-map scenery without advancing gameplay, changing
  camera owners or reframing scripted scenes. Keep overlays centered and battles
  at 640×384. Quantize the desktop world view's internal zoom to integer scales.
- Embed openly licensed PixelMplus12 for sharp dialogue and in-game menus; keep
  desktop diagnostics unchanged. Match dialogue boxes to the original 600-pixel
  line layout and clip their contents to the interior. Preserve save replay widths.


## 0.1.150 — 2026-10-30: Castle Lux entry and map names

- Continue the real Castle Lux entry through ShowMapName, with native ID/flag
  stores, key/step dismissal and the original localized banner geometry.
- Verify the complete original failure and fresh ordinary walking route, active
  banner saves, arrival fade, dismissal and controllable field movement.
- Pass 255 Release CTests and 640 original ARM cases; replay five distinct complete
  journals from 12 outputs and inspect five exact-frame captures. Preserve all four
  saves, older frozen evidence, display controls and other unsupported boundaries.

## Review — 2026-10-30: command 47 dependencies

- Inventory all 840 distinct battle-script records, command/passive bindings and
  spell-script bindings from exact retail assets and committed reference decoders.
- Keep command 47 unsupported: no natural entry point was found. Identify its
  separate zero-power/status-1, byte-630 and F5/F6 contracts; verify the first
  existing guard and the 30-frame borrowed-actor effect in an isolated probe.
- Preserve runtime 0.1.149, all four saves and earlier frozen evidence. Two
  focused native-contract tests pass; no new full-suite or live-command claim.
- [Review](docs/COMMAND47_REVIEW.md).

## 0.1.149 — 2026-10-29: Memorandom command memory

- Keep the original cleared memory after a Memorandom pick; retain ordinary
  command memory and native untouched bytes. Pin only this newer correction.
- Verify the complete archived failure, fresh real menu selection, next menu,
  subsequent ordinary command, results and field return with a separate lab profile.
- Pass all 253 Release CTests, 768 original ARM comparisons, 17 complete journals
  and 1,626 rendered battle frames. Preserve all four saves, older frozen evidence,
  display controls, both Jump milestones and other unsupported boundaries.

## 0.1.148 — 2026-10-29: ordinary Dragoon Jump

- Execute original commands 22/23 and scripts 822/823, including airborne ATB
  charge, 200% physical landing, real effects, standing return and no MP cost.
- Add a separately recorded Dragoon lab loadout and real Spear equipment route.
  Verify the complete original transfer failure before safe continuation.
- Pass all 251 Release CTests, 768 original ARM comparisons, 20 distinct complete
  replays from 26 saved files and 976 rendered battle frames. Preserve all four
  saves, older frozen evidence, the display-controls commit and other boundaries.

## 0.1.93 — 2026-10-20: background music and saved soundtrack options

- Move music reads/decoding to a cancellable worker with 96-MiB LRU PCM cache,
  allocated-capacity accounting and alternate-track prefetch. Retain current
  playback while loading; cancel superseded work and preserve voice lifetimes.
- Add F3 Original/Chiptune, volume and mute settings with atomic persistence.
  Keep Original for missing variants 27/43; snapshots ignore saved preferences.
- Verify worker races/limits, four exact PCM comparisons, real Windows switching
  and both actual story routes with both soundtracks. Same gameplay stop retained.
- Release/all 96 CTest targets pass, zero failures, 142.97 seconds. Original
  expectations, authority pins, source/asset hashes and inventories unchanged.
- [Validation](reports/audio-options-0.1.93.md), [controls](docs/AUDIO.md).

## 0.1.92 — 2026-10-20: original music and sound effects

- Play original Ogg music and two independent effect channels through pinned
  stb_vorbis and Windows XAudio2. Honor existing reservations, loop tables,
  signed fade clocks and deferred stops; retain PCM until voices are released.
- Add 50% default volume, M mute, +/- volume, pause/restart cleanup and visible
  output status. Keep headless/snapshot audio off by default and errors separate.
- Verify 261 original Ogg files, 512 ARM fade records, real Windows output and
  audio/silent agreement for both original story routes at their existing stop.
- Release/all 94 CTest targets pass, zero failures, 141.05 seconds. Authority
  pins, original expectations and registered conformance inventories unchanged.
- [Validation](reports/audio-0.1.92.md), [controls and scope](docs/AUDIO.md).

## 0.1.91 — 2026-10-20: persistent member/item references

- Connect field target 4 to real persistent member status, equipment, job,
  ability and active party owners; target 7 to loaded item records. Preserve
  signed reads/diagnostics, existing stock semantics and unsupported unsafe aliases.
- Both live New Game routes complete common 281's equipment loop and stop at
  common 267/block 32/payload 7882, GetSceneEffectActive, in frames 7852/8212.
  Party, healed members, battle result/RNG and the pending view/fade survive.
- Verify 768 original ARM records, 51 frozen member records, 51 frozen item
  records and all 92 Release CTest targets (zero failures, 145.52 seconds).
  Original expected outputs, authority pins and registered inventories unchanged.
- [Validation](reports/member-references-0.1.91.md), [scope](docs/FIELD_MEMBER_REFERENCES.md).

## 0.1.90 — 2026-10-20: native map zoom and the next member reference

- Execute real opcode 0x72 against existing field zoom state, preserving signed
  clamp/interpolation behavior, instant/negative durations, optional waits and
  non-consuming completion trigger 0x21. Run the producer only in current 3D
  field mode, after palette execution; game-level Help pauses it.
- Add a PC flat-view inverse zoom adapter while preserving unscaled inspection
  pixels and documenting remaining perspective/oblique/fog/GL seams.
- Both real routes continue through common 261 and retain common 281/block 2 /
  payload 18943/0x3d member-equipment reference at the same frames 7852/8212.
- Validate 512 original ARM records, native ownership/gating/raster groups and
  300 unchanged five-word producer projections over 4,129 frames. Full producer
  conformance remains pending; original expectations and registered counts stay unchanged.
- [Validation](reports/map-zoom-0.1.90.md), [scope](docs/FIELD_MAP_ZOOM.md).

## 0.1.89 — 2026-10-20: Help completion and real Map 1 continuation

- Execute actual opcode 0x76 with original localized Help catalog and native
  dialog/page/column ownership, seven-frame pause lead-in, MenuFunc timing and
  existing non-consuming menu-end trigger. Generic acknowledgment remains refused.
- Draw real Help text in the PC preview with keyboard/wheel scroll and original
  body spacing. Preserve Android widget/font, privacy-link and config-return seams.
- Both live routes complete Help, resume the retained Map 301 root and enter
  real Map 1, stopping at 7852/8212 before common 261/block 18/map zoom 0x72.
- Compare 512 original ARM records and 13 unchanged Help operand projections;
  extend both story regressions with frozen-field/member/RNG/menu checks and
  exact retained packet provenance. Release/all 90 CTest targets pass.
- No newer FFOracle intake, expected-output edits or conformance promotion.
  [Validation](reports/help-dialog-0.1.89.md), [scope](docs/FIELD_HELP.md).

## 0.1.88 — 2026-10-19: Counter battle flags and actual field return

Connect the four original bank-5 byte flags to native battle-script snapshots
and exact byte stores. Preserve nonzero reads, canonical rewrites, getter/setter
alias differences, actor-independent access and resumed-script refresh.
The real Counter route clears its pending victory-presentation flag at 4951,
then completes battle ending and field return with HP 40/MP 21, result 0x100
and RNG 230. The actual reload rebuilds events; story FullHeal, party joins
and Map 301 transition continue to ShowHelpDialog at frame 7617.
Add four focused groups to the existing native script suite and extend the real
Counter regression through destination ownership. Frozen vectors remain unchanged.
See reports/battle-byte-flags-0.1.88.md.

## 0.1.87 — 2026-10-19: Counter miss display and Map 301 motor

Connect original PlayMissEfc to the live damage owner, including localized
56x16 rendering, borrowed actor/global-texture ownership, 30-tick completion
and explicit missing-input/pool boundaries. A real New Game regression now
reproduces automatic Counter's miss and continues to the next BSC flag operand.
Implement the disabled tile-plane chip-zero fallback without bypassing actor
movement. The established story reaches frame 7977 / Map 301 / event 1 / block 2 /
payload 232 at ShowHelpDialog, preserving the first battle return and party joins.
Add 120 ARM cell comparisons, 96 full motor chains and focused native contracts;
keep all frozen FFOracle expectations and conformance inventories unchanged.
See reports/runtime-continuation-0.1.87.md.

## 0.1.86 — 2026-10-16: party joins and the real Map 301 transition

Implement opcode 0x18 against current party/member/control owners, preserving
slot fallback, force/duplicate rules, retained values, condition repair and
post-mutation appearance refresh before PC advance. The actual story adds Diana
and Glaive at frame 7870, then enters Map 301. Retain frame 7937 in the actor
motor at the original disabled-layer fallback, after common 280 returns.
Import 200 unchanged frozen field_party records separately; 113 complete records
pass and 87 remain pending. Add ten grouped native tests and extend the same
New Game/battle/return regression. See reports/party-join-0.1.86.md.

## 0.1.85 — 2026-10-14: FullHeal and post-battle story continuation

Implement original opcode 0x13 against persistent current-party members, including
signed character selection, first-match/null behavior, status preservation and
original HP/MP caps. The actual opening heals Sol from 10 to 71 HP at frame 5306
and continues through the post-battle scene. Retain frame 7870 / Map 300 /
event 6 / block 112 / payload 5900, before party addition 0x18 (18030006010101).
Add eight grouped native tests and 50 frozen member/selector projections without
promoting the full field_op family. See reports/full-heal-0.1.85.md.

## 0.1.84 — 2026-10-14: first live field/battle/field cycle

Release the old field scene at battle departure, including event roots and chip
cache ownership. Complete same-frame BattleSceneEnd/FieldSceneInit at5302 with
real menus, model finalizers and primitive buffers. Execute the actual pending
Map300 reload at5305, preserving actors/party/map overrides and rebuilding all
event records. Fresh story execution retains5306/event6/block5/payload5146 at
FullHeal (13ff). Preserve HP10/MP21/result0x200; do not heal or force victory.
Add focused teardown/reload tests; keep all frozen vector expectations/inventories
unchanged. See docs/BATTLE_RETURN.md and reports/field-return-0.1.84.md.

## 0.1.83 — 2026-10-13: newer FFOracle presentation evidence

Pin FFOracle0.19.0's600 ARM presentation vectors unchanged;200 movement records
now pass against shared native MovePos/object execution,400 remain pending.
Correct fused movement interpolation and bound actor animation time; preserve
raw facing so8/9 draw unmirrored. Keep unsupported actor quarter-turns explicit.
The live opening retains its5302/Map300 battle-ending boundary; field return
remains next. Field/battle-core contracts and prior fixtures are unchanged.
Equipment/Mobile/tooling intake remains outside this first-cycle milestone.
See reports/battle-presentation-0.1.83.md and docs/BATTLE_PRESENTATION_INTAKE.md.

## 0.1.82 — 2026-10-13: scripted battle ending and party writeback

Execute the live phase6 fade through original screen/wait timing, then EndBattle:
save actual party HP/MP/status, release actor templates and images12..511,
preserve global assets/results and request field mode3. Retain after palette
sync before same-frame scene teardown/field initialization; field return remains
unfinished. Add source-derived manager teardown contracts without substituting
a new scene. Draw the original ending fade and preserve its opaque stop screen.
Frozen vectors and expected outputs are unchanged; no family promotion.
See reports/battle-end-0.1.82.md and docs/BATTLE_END.md.

## 0.1.81 — 2026-10-12: selected player attack and scripted ending boundary

Execute native ChrActionStart through Fusion eligibility, forward movement,
nested action/pass/Backup protocol, damage application, home and ATB restart.
Connect original two-hand equipment query. Real selected Attack completes4564,
enemy HP43→29. Continue to5285/Map300, where formation150's actual F0 requests
phase6; retain before BattleScaduleEnd with HP10/23. No forced victory or reload.
Focused contracts/live regression and unchanged frozen authority are recorded in
reports/battle-player-action-0.1.81.md. Whole-action vectors remain pending.

## 0.1.80 — 2026-10-12: live command and target controls

Build localized command widgets on the real opening, accept desktop keyboard
selection and target cancellation, and submit confirmed targets through original
SetCommand/charge/queue and EndBattleMenu release. Preserve scene/party/resource
owners. Advance4484→4531/Map300 to Sol's actual action10/step0; second enemy hit
leaves HP55/43. Add focused scalar/ownership and live-story regressions, visible
command/target panels and accurate stop diagnostics. Frozen fixtures unchanged;
no new family promotion. See reports/battle-controls-0.1.80.md.

## 0.1.79 — 2026-10-10: counter and first player-menu startup

Execute original CheckCounter, preserve passive/hook/RNG/cleanup ordering, and
continue the live opening to Sol's real readiness queue. Start his command menu,
honor its startup delay and prepare original enabled commands1/2/3/4. Retain4484
before command-widget construction. All first-hit effects release; HP63/43.
Add focused counter/menu/scheduler and real-story tests. Frozen expectations
unchanged; no new ARM-family promotion. See reports/battle-menu-0.1.79.md.

## 0.1.78 — first real enemy action completes

Original damage commit, hurt/number presentation, HP application and action return
advance the live opening4369→4393/Map300. Sol71→63, both action stacks finish,
and original scripts continue to counter-response selection. Native sine words,
persistent number-image ownership and focused live/scalar/lifetime tests added.
Frozen fixtures unchanged; no whole-action promotion. See reports/battle-damage-0.1.78.md.


## 0.1.77 - 2026-10-09

- Execute the real enemy48 nested Attack1 and original physical pending hit against Sol; advance4357→4369 without skipping the suspended script.
- Play retail sword/impact effects using shared scene pools, borrowed actors, original clocks and temporary image reference lifetimes; connect read-only desktop drawing.
- Promote136 unchanged physical ARM vectors. Preserve all150 whole-action records as pending. Retain before damage application with Sol HP71 and pendingHP-8; action completion/player controls remain ahead.
- Add native action/effect/ownership/live-story tests and update current documentation. [Scope](docs/BATTLE_ATTACK.md), [validation](reports/battle-attack-0.1.77.md).

## Documentation assessment - 2026-10-08 (no version bump)

- Evaluate actual0.1.76/79fc95d progress, dated reconstruction milestones and
  complete known backlog; add dependency gates with broad low-confidence effort bands.
- Separate live story proof, scoped native conformance and available FFOracle/
  FFSmith research; retain exact4357 action boundary and frozen gameplay pins.
- Refresh current roadmap/progress/README/reconciliation pointers; preserve
  historical reports/estimates. No gameplay edits, new fixture intake or test rerun.


## 0.1.76 - 2026-10-08

- Execute actual enemy48 TARGET2 with original eligibility/taunt/equipment/weighted RNG, choosing Sol even while preserving the single-target draw.
- Load50 retail command gameplay bodies and queue actual Attack1 through original target/modifier/pending-stack/sequence/status stores; yield savedPC6827. Retain frame4357 before active action dispatch; no damage or fabricated action completion.
- Pass Release/all66 CTest targets and6 focused source-derived groups; preserve all fixtures/expectations and pending whole-action classification. [Scope](docs/BATTLE_ACTION_REQUEST.md), [validation](reports/battle-request-0.1.76.md).

## 0.1.75 - 2026-10-08

- Complete original song-table calculation and inactive counter/status/end checks on the actual opening encounter. Advance original gauges and physical ready queues, then start enemy48's real mode4 turn on4355.
- Execute its HP-percent condition on4356 and retain precisely atPC6821/TARGET02 before target selection. Preserve original field/party/resource owners, saved script frame, zero RNG and unsupported active callees.
- Pass Release/all65 CTest targets, including two new six-group native contracts. Keep oracle inventory/expectations and all150 whole actions unchanged. [Scope](docs/BATTLE_TURN.md), [validation](reports/battle-turn-0.1.75.md).

## 0.1.74 - 2026-10-08

- Run the actual enemy48 initialization hook on4352 after its deferred4351 start, setting enemy5/Sol0 no-death flags and performing the real mode0 frame pop. Execute formation1000's ten native checks on4353, then retain before CalcBattleFieldParam.
- Preserve original hold/init ordering, packed frame/sequence/selected ownership, saved entry PCs and the busy action/script driver. Read selected turn count from the native actor; preserve real gauges, field/party/resource owners and zero RNG.
- Pass8 existing ARM script-start records unchanged. Keep whole actions/endaction/scheduler families pending; source/native checks remain separate. [Scope](docs/BATTLE_SCRIPT_RUNTIME.md), [validation](reports/battle-script-runtime-0.1.74.md).

## 0.1.73 - 2026-10-07

- Continue the actual formation150 startup through retail “Sneak attack!” message0x10a and its original60-frame timer, then real actor0/5 wait poses. Retain4351/Map300/phase2 before BattleScaduleMain. No synthetic scene, skipped script or combat.
- Implement full CheckActionWait, idle scheduler prefix/phases0/1, inactive phase2 ESCAPE and empty command-queue gates, with original wide stores/order and once-only continuation. Preserve actual field/member/resource owners, gauges, zero RNG and67 object executions; wait poses reset clocks to1 after the tail and facing0/0.
- Draw the plain original top-message geometry in the desktop presentation seam. Pass8 existing ARM actwait records unchanged, preserve all16 scadule and150 whole actions pending; source/native grouped checks remain separate. [Scope](docs/BATTLE_SCHEDULER_START.md), [validation](reports/battle-scheduler-start-0.1.73.md).

## 0.1.72 - 2026-10-07

- Execute original BattleMain neutral controls and five startup wait frames4285..4289 on the actual opening. Retain4290/Map300 before BattleScadule, wait0/flags0, phase0; no skipped scheduler or synthetic encounter.
- Preserve full reached tail order, status display, native object31→30 clocks/counters6, empty manager branches, screen effects, separate PaletteExec/Sync and once-per-frame enemy groups. Retained late-tail retries resume without repeating object updates; all field/persistent owners and zero RNG survive.
- Pass40 existing ARM shake/screen/background records unchanged; native source groups5 controls/5 tail/3 screen are separate evidence. No new vector family or whole-action promotion. [Scope](docs/BATTLE_MAIN.md), [validation](reports/battle-main-0.1.72.md).

## 0.1.71 - 2026-10-07

- Execute the original ten-frame BattleScene fade-in on the actual opening encounter, with cached actor tint, caller adoption/reset, outer palette synchronization and once-per-frame enemy grouping. Retain4285/Map300 immediately before BattleMain; wait5/flags6, turn gauges, clocks/counters1 and zero RNG remain intact.
- Draw background zoom/alpha and white fade in the labelled battle art seam; repainting stays read-only. Preserve the original sixth-group raw-word alias. Original battle controls/windows, combat and field return remain pending.
- Five new grouped source/native contracts remain separate from ARM totals. No new vectors, changed expectations or whole-action promotions. [Scope](docs/BATTLE_FADE.md), [validation](reports/battle-fade-0.1.71.md).

## 0.1.70 - 2026-10-07

- Complete the real formation150 InitBtl tail: BGM31 reservation, exact scalar stores, allocation-category restoration and standalone/object manager order. Return1 at4274; retain4275/Map300 before the next scene caller and original fade-in, current/requested0/1.
- Tick actual object31 then30 once; cache stationary positions/facing, preserve templates/persistent/field/resource ownership and zero RNG. Correct object byte18 to release ownership, separate from active/model draw flags. Original state0 scene draws white; labelled inspection remains separate.
- Five grouped source/category/BGM/tail/manager/resume checks stay separate from ARM totals. No new vectors or changed expectations; battle2,443/0/1,594, field920/0/3,085, all150 actions pending. [Scope](docs/BATTLE_STARTUP.md), [validation](reports/battle-startup-0.1.70.md).

## 0.1.69 - 2026-10-06

- Execute original CheckEnemyPosition and SetStartATB after appearance on the actual opening. Sol SPD12/base12 starts0/1440; enemy48 SPD11/front row starts1568/1568, no RNG. Retain4274/Map300 before ReserveBGM; no synthetic scene, extra tick, reveal or combat.
- Preserve asymmetric model-height overlap, indexed party averages/actor order, initiative flag precedence, signed arithmetic, counterattack skip and turn-status expiry. Resume exact unsupported effect/action stages without replaying counters or prior actors.
- Satisfy38 existing isolated ARM timing vectors unchanged; four grouped source/ownership/resume checks stay separate. Battle2,443/0/1,594; field920/0/3,085; all150 whole actions pending. Freeze three committed specs at35d1207 and five source slices. [Scope](docs/BATTLE_TIMING.md), [validation](reports/battle-timing-0.1.69.md).

## 0.1.68 - 2026-10-06

- Execute AppearBtlCharacter on the actual opening encounter in original party/enemy/status order. Pop stacks, select wait pose, retain home/current/facing/movement work and apply the minimum5-frame wait/flags6. Sol400,80/flip1 and enemy48 at156,140 now have their original placement; both live objects remain hidden until later scene reveal. Retain4274/Map300 before CheckEnemyPosition.
- Preserve zero RNG, actual member/model/image/background/field ownership and once-only retries. The labelled stationary preview reads actual placement/facing without ticking gameplay. Keep nonzero timed-status/wait-effect/palette callees explicit where unsupported.
- Consume committed start.py from frozen FFOracle0.13.0 and pin six source slices. Add grouped native appearance/resume checks, preserve every vector expectation and all150 pending whole actions. [Scope](docs/BATTLE_APPEARANCE.md), [validation](reports/battle-appearance-0.1.68.md).

## 0.1.67 - 2026-10-06

- Install the actual pending encounter's background into native texture12, clear the twelve field-element bytes and verify script1000's absent initialization hook. Retain4274/Map300 before AppearBtlCharacter; its main body and all later startup/combat remain pending.
- Preserve original dispose/load order, unrelated palette/image owners and retry identity. The stationary preview now reads the installed background and prepares no second file load. Add focused resource/failure/reset/hook checks without gameplay-vector promotion.
- Review FFOracle0.16.2 at committed b962eb1 separately from frozen gameplay35d1207. Record the latent36-byte effect-variant parser correction and useful battle UI/weapon-effect/save work. Preserve FFOracle/FFSmith and all fixture expectations. [Scope](docs/BATTLE_BACKGROUND.md), [validation](reports/battle-background-0.1.67.md), [Opus review](reports/fforacle-review-0.16.2.md).

## 0.1.66 - 2026-10-06

- Execute original InitBtlStatus and caller ambush debt on the real opening. Sol level3/enemy48 level2 with forced start26 produce59 escape frames and one enemy turn of debt, with no RNG. Retain4274/Map300 before native battle background load.
- Preserve original indexed scans/rolls/cancellation, signed32 arithmetic and persistent member ownership. Keep phase, objects, resources, field roots and read-only battle art intact; no appearance/combat is run early.
- Verify nine existing ARM init-driver records as isolated leaf evidence and focused branch/ownership checks. All150 whole actions remain pending, inventories and expected outputs unchanged. [Scope](docs/BATTLE_INITIATIVE.md), [validation](reports/battle-initiative-0.1.66.md).

## 0.1.65 - 2026-10-06

- Prepare battle rendering from the actual opening encounter: exact requested background0/palette0 and the existing Sol/enemy48 controllers. Show a labelled stationary art preview at the retained stop; B switches to the captured field scene.
- Port original background geometry/color, controller source rectangles/local offsets/flips/colors and stable draw priorities into a headless flat raster seam. Preserve hidden live object state, actual positions, animation clocks, texture12 lifecycle and the precise4274/Map300 before-InitBtlStatus boundary.
- Verify48 source background projections and three grouped rendering/live ownership contracts separately from unchanged gameplay inventories. All50 Release tests, retail regressions and231 frozen hash checks pass. No changed FFOracle expectations, new intake or sibling edits. [Scope](docs/BATTLE_RENDER.md), [validation](reports/battle-render-0.1.65.md).

## 0.1.64 - 2026-10-06

- Create the actual opening's formation150 enemy48 on actor5/object30 using the same scene pool and immutable monster definition. Load its real character image and battle animation, initialize/copy original controller ownership, apply float32 center positioning and equipment, and finish enemy count1. Retain4274/Map300 before InitBtlStatus; appearance and playable combat remain pending.
- Preserve reserve/model-override flags, fixed-speed RNG behavior, independent copied binding lists, exact monster palette lookup and explicit automatic-status/alternate/static-metadata boundaries. Keep Sol and all field/persistent owners intact on retry.
- Verify288 source enemy branch/position projections and focused retail/ownership contracts separately from unchanged native inventories. Frozen FFOracle35d1207 expectations and all150 pending actions stay unchanged. [Scope](docs/BATTLE_ENEMY_SETUP.md), [validation](reports/battle-enemy-0.1.64.md).

## 0.1.63 - 2026-10-06

- Complete the actual opening's Sol player model, real character image/battle-animation ownership, neutral status palette, equipment tail and caller completion count. Preserve the same member/object/field scene. Retain frame4274/Map300 before SetBtlEnemyParam for actor5/enemy48; appearance and combat remain pending.
- Preserve original appearance branch priority, unchanged-model behavior, palette fallback, failed-image controller ownership and five-slot party traversal. Keep unsupported nonneutral palettes explicit.
- Verify256 source appearance projections and three grouped native ownership/palette/retail contracts separately from unchanged battle2,405/0/1,632 and field920/0/3,085. All150 whole actions remain pending; frozen FFOracle35d1207 authority and expected outputs stay unchanged. [Scope](docs/BATTLE_PLAYER_MODELS.md), [validation](reports/battle-player-0.1.63.md).

## 0.1.62 - 2026-10-06

- Execute the actual opening's InitBtl work/timing and party prefixes; allocate Sol's real battle object, refresh the same persistent member and install numeric stats/commands. Retain at4274/Map300 before SetBtlPlayerModel; no model, palette, equipment tail, completed player count, enemy creation or combat is acknowledged.
- Implement original command selection and Memorandom caching/draw order, including duplicate seals, category replacement and the command-count quirk. Thirty existing ARM command cases and thirty selectable-list cases pass unchanged: battle2,405/0/1,632; all150 whole actions pending, field920/0/3,085 unchanged.
- Verify six complete source/timing images, focused ownership/edge cases and the retained real opening. Preserve frozen FFOracle35d1207 authority and all existing expected outputs. [Scope](docs/BATTLE_INIT.md), [validation](reports/battle-init-0.1.62.md).

## 0.1.61 - 2026-10-06

- Complete real BattleSceneInit ownership in original order: shared texture release, effect allocators, command/script/scalar work, persistent command-memory resets, actual battle script buffer and native menu/widget owners. Keep the existing actor prefix and all live encounter/member provenance.
- Retain the actual field stage as a captured image after releasing shared texture payloads; do not replace the old field scene. Stop at frame 4274 / Map 300 before the first BattleScene frame / InitBtl. Party/enemy creation and playable battle remain pending.
- Verify 32 complete numeric source images and five grouped ownership contracts separately from unchanged battle/field vector counts. Keep all 150 action vectors pending and FFOracle/FFSmith untouched. [Scope](docs/BATTLE_SCENE.md), [validation](reports/battle-scene-0.1.61.md).

## 0.1.60 - 2026-10-06

- Implement native partial BTLACT reset, member/player/enemy numeric transfer, hand setup, actor timer/stat queries and weapon selection from frozen FFOracle contracts.
- Pass 16 existing ARM records without changing expectations. Battle conformance is 2,345 passing, zero failures and 1,692 pending; all 150 action vectors remain pending. Keep 396 model/source cases separate from ARM conformance.
- Execute the real BattleSceneInit numeric actor/queue prefix once at Map 300 / frame 4274. Retain before InitEffectWork(0x23), with the original formation, members, field scene and return mode. Party/enemy actor creation, whole initialization and playable battle remain pending. [Scope](docs/BATTLE_ACTORS.md), [validation](reports/battle-actors-0.1.60.md).

## 0.1.59 - 2026-10-06

- Initialize the real New Game's21 persistent combat members from original character, scenario, localized name and boot-table owners. Preserve the original initialization/learned/final-refresh order; synchronize accepted field names with the same member records.
- Compute native job level/capacity/stats, innate/passive/command/spell lists and numeric equipment ownership. All174 existing ARM records pass unchanged:150 job-family records and24 complete equipment images. Battle2329/0/1708; all150 actions still pending, field920/0/3085 unchanged.
- Prove actual Sol/member0 level3/HP71/MP21/ATK12/Counter5 and preserve all21 member owners through the real opening to4274/Map300 before InitBtl. No battle actor, completed battle or field return is claimed. [Scope](docs/BATTLE_MEMBERS.md), [validation](reports/battle-members-0.1.59.md).

## 0.1.58 - 2026-10-06

- Correct the actor sort to the original Dimensions/FFL edition0 branch. Map200's tombstone actor now draws behind the nearer dark knight across their different layers; retain terrain overrides and all actor/map state.
- Draw mode0 captions and mode1 scrolling using original integer color/position formulas. The actual naming caption no longer freezes the window before battle. Preserve mode2 reveal and sentence timing/waits.
- Finish failed paints with a visible diagnostic instead of leaving a stale "running" footer. All43 Release CTest targets/retail checks and147 pinned hashes pass; the real opening still retains4274/Map300 before native battle initialization. Native inventories/expected outputs are unchanged. [Validation](reports/story-presentation-0.1.58.md).

## 0.1.57 - 2026-10-06

- Draw the actual opening's loaded maps, chips, far backgrounds, actors/shadows and title effects from existing runtime owners; remove the fixed blue preview backdrop. Respect serialized map ARGB, source animation guards, original 2D ordering/camera and type0 fade/flash composition.
- Explain the retained first-battle stop and save its diagnostic beside the executable. Interactive tick numbers depend on confirmation timing.
- Keep the real opening at4274/Map300 before BattleSceneInit/InitBtl with unchanged party, encounter and scene ownership. Three grouped presentation cases cover4276 read-only render calls; all42 Release CTest targets/retail checks and143 pinned hash checks pass. No new FFOracle vectors or gameplay pass-count promotion. [Validation](reports/story-render-0.1.57.md).

## 0.1.56 - 2026-10-06

- Compute complete native item/magic/monster images from frozen FFOracle body contracts; all18 ARM loader records pass unchanged. Load actual640/512/645 tables into the live New Game persistent owner, preserving member/command/RNG lifetimes and absent monster slots.
- Add Opening Preview.cmd with paths independent of the launch folder, updated window/status/help and verified first narration/first battle snapshots. Enter/Space advances the real story; map rendering/audio remain pending.
- All41 Release CTest targets and retail regressions pass;126 source/asset hashes match. Battle2155/0/1882, all150 actions pending; field920/0/3085 unchanged. Actual opening retains4274/Map300 before BattleSceneInit/InitBtl. Next is persistent member initialization/derivation, with no Opus blocker. [Validation](reports/battle-tables-0.1.56.md).

## 0.1.55 - 2026-10-06

- Add checked native BattleClass/BTLACT views, MEMBER_STATUS/table byte images, portable actor handles and shared GetRand/injected-stream semantics. Share the existing encounter owner and its actual Auto byte; preserve BSC and field behavior.
- Decode all894 routine states,24 equipment inputs and18 loader images from the frozen fixture:936 state records, with no gameplay pass-count change. Pin three model/layout sources from FFOracle35d1207;122 source/asset hash checks match.
- All40 Release CTest targets and retail regressions pass. Actual opening retains4274/Map300 before BattleSceneInit/InitBtl; no fabricated saved member, initialized battle actor, completed battle or return. Field920/0/3085, battle2137/0/1900/all150 actions remain unchanged. [Validation](reports/battle-state-0.1.55.md).

## 0.1.54 - 2026-10-05

- Execute the real opening's op50 with native encounter/drop/formation ownership, battle references and wait7/extra/root handling. Correct formation byte0 to Auto-off; preserve missing-record/stale owners and unspecified party parameters.
- Run actual encounter effect6/45 for32 ticks through the existing pools, release its controller/animations, retain texture references and request game mode4/return3/Map300. Reach4274 before BattleSceneInit/InitBtl with real Sol/party/map provenance; no completed battle/field return claimed.
- Import frozen field_handover180 losslessly.120 complete encounter/reference records pass;60 full pause records remain pending.60 pause scalar/helper projections and two grouped cases are separate. Field920/0/3085 across17 transports, all39 Release CTest targets/retail regressions pass; battle2137/0/1900/all150 actions unchanged. [Validation](reports/battle-handover-0.1.54.md).

## 0.1.53 - 2026-10-05

- Implement native party/player/map/wallet references, explicit other game providers and actual running-common immediate-caller lookup.
- Reach the real opening's first battle packet4238/Map300/common257/block11/payload406/opcode50. Resolve formation150/operands150,0,0,2,31,18,2 into a typed pending request; refuse generic acknowledgement before native battle ownership.
-66 complete frozen party-query records+3 grouped cases and all38 Release CTest targets/retail regressions pass. Field800/0/3025, battle2137/0/1900 remain unchanged. Pin eight committed battle contract/canonical docs for the next implementation; no battle entry/return claimed. [Validation](reports/first-battle-0.1.53.md).

## 0.1.52 - 2026-10-05

- Parse current persistent member names before dialogue/speaker layout and name-entry prompts, retaining original nested-word/ATOI behavior and explicit other providers.
- Actual message63 displays Sol4056; input4200 reaches4238/Map300/common257/block1/payload240/opcode03 before GetReferenceParty/player X.
-192 original ARM records+one grouped ownership case and all37 Release CTest targets/retail checks pass. Frozen hashes/expectations/field800/0/3025/battle2137/0/1900 remain unchanged. [Validation](reports/name-text-0.1.52.md).

## 0.1.51 - 2026-10-05

- Consume all200 frozen scene vectors with native pause/mode/counter/trigger behavior at the original prescribed-callee scope. Field800/0/3025; full field-frame/scheduler/dialog remain pending.
- Implement native name-entry0x6c, actual localized member names, parse/reset/backup order, menu wait20/mode0x30003, original NameInputFunc and MenuFunc delays. PC name entry uses a separate text presentation/editor seam.
- Live menu opens3826, confirms Sol4000, closes4005, queues pause-end4006 and resumes4007. Retain4056/Map300/event5/block21/payload4944/opcode0x00 before message63 <cha0> substitution.
-256 original name/menu ARM records plus one grouped case and10 operand projections pass. All36 Release CTest targets/retail regressions pass; pinned expectations/sibling work/battle inventory preserved. [Validation](reports/name-menu-0.1.51.md).

## 0.1.50 - 2026-10-05

- Implement original stationary actor jump30/32 and end markers31/33, signed32 parabola math, height/duration/animation and previous-jump queue rules. Preserve explicit moving/turning/collision boundaries.
- Advance actual Map300 through two jumps ending3449/3463; owner releases3465 and wait resumes3466. Inputs3600/3800 retain3817/event5/block16/payload4902/opcode0x6c, packet6c003c00140000, before name entry.
-256 original ARM cases plus one grouped boundary pass; all34 Release CTest targets/retail checks pass. Frozen fixtures/expectations/counts and sibling work preserved. [Validation](reports/actor-jump-0.1.50.md).

## 0.1.49 - 2026-10-05

- Implement ScriptShake0x2c, original shake motor/wait/trigger behavior and frame ordering; preserve phase/target masks and reset through the existing map lifecycle. Keep original presentation tables/shared RNG as explicit providers.
- Reconcile native fade flash-counter ownership. All300 complete frozen screen vectors pass; field inventory600/0/3,225.64 additional native ARM setup packets and one grouped case pass separately.
- Advance actual story through triangle shake, Map1 return3206 and Map300 return3372. Retain3436/event5/block9/payload4834/opcode0x68 before NPC0 jump commands30/31; no battle or Opus blocker.
- All33 Release CTest targets/retail checks pass; pinned hashes/expectations and sibling work preserved. [Validation](reports/screen-0.1.49.md).

## 0.1.48 - 2026-10-05

- Implement native0x24 collisionflag0x40 with unsigned target/nonzero boolean, first-match lookup, missing-target return and persistent actor ownership. Preserve other actor/image/controller/palette state.
- Continue real Map300 through NPC0's eight downward steps, completing2616 at13,24. Retain2618/event4/block6/payload4574/opcode0x2c before screen shake; frozen FFOracle covers it.
-64 original ARM packets+2 grouped checks pass; all32 Release CTest targets and retail regressions pass. Hashes/frozen35d1207/portable counts unchanged; no battle or sibling changes. [Validation](reports/actor-collision-0.1.48.md).

## 0.1.47 - 2026-10-05

- Implement native GetReferenceItem stock from actual New Game catalog and three persistent bags, with original zero initialization and scenario active-bag selection. Preserve inventory identity through bank copies and map transitions.
- Import frozen field_subref200 losslessly; full family pending. Ten native stock-return projections and one ownership case pass. Field inventory300/0/3,525; battle unchanged.
- Continue actual Map1 camera movement through completion2450; the real request2503 loads Map3002504, with four actors,65 shadows and two resource images. Retain2505/event3/block2/payload4431/opcode0x24 before player collision flag mutation.
- All31 Release CTest targets and existing retail checks pass; pin hashes and preserve sibling work. No battle or new Opus blocker. [Validation](reports/item-stock-0.1.47.md).

## 0.1.46 - 2026-10-05

- Implement map selectorbit8/raw0x1000/dc34 and native actor offset packets0x22/0x23. Camera tracking uses the original offset mirror and actor words13/14.
- Continue the real Map1 pass through actor19 offset/teleport/action setup. Retain2255/common280/block6/payload18693/opcode0x3d before item418 stock lookup; no2255 frame tail is claimed.
- Validate256 original ARM cases, including256 camera calls, ownership/boundary checks, all30 Release CTest targets and retail regressions. Preserve all frozen inputs and pending battle work.

## 0.1.45 - 2026-10-05

- Implement original actor speed commands0x25..0x29 and cardinal walking that preserves elevation. Correct the historical0.1.44 command0x25 label: speed increases, frequency is unchanged.
- Actor6 completes26 elevated right steps at1562. Real pending requests enter Map200 at1616 and Map1 at2254. Retain2255/Map1/event0/block3/payload44295/opcode0x64, packet6401401000.
- Validate320 original ARM records without stubs, exact live timings/ownership/retries, all28 Release CTest targets and retail regressions. Preserve frozen FFOracle inputs and all battle work.

## 0.1.44 - 2026-10-05

- Implement native message ownership, original page/typing/input/trigger timing and root waits. Run ReserveSE66 through the logical audio seam and show actual story message50.
- Confirmation1360 resumes the real event; Map101 is requested1395 and loaded1396 with player2,1/direction0 and wallets[300,0]. Retain1407/event7/block9/payload3108/opcode0x68 before actor6's0x25/right-walk queue.
- All300 complete frozen MoveMessage vectors pass natively; flow/dialog remain pending. Fifteen field families report300/0/3,325 with all expected outputs preserved.
- Validate128 native sound and64 fresh message ARM cases,72 operand projections, focused waits, all27 Release CTest targets and retail regressions. Preserve sibling work and battle/effect hashes.

## 0.1.43 - 2026-10-05

- Implement persistent scenario-side AddMoney with original signed32 wrap/clamp. The actual Map100 event awards300 gil once.
- Add actor pose0x40..0x44 and flag0x80..0x8d commands, preserving existing controller ownership and same-call action0 chains. NPC2 moves/poses/locks; retain1289/Map100/event1/block6/payload2528/opcode0x36 (ReserveSE66).
- Validate128 money and320 pose/queue ARM records,15 frozen AddMoney projections, all26 Release CTest targets and retail regressions.
- Import200 frozen field_op vectors losslessly:0/0/2,825 field pending. Preserve FFOracle0.13.0 and battle/effect hashes.

## 0.1.42 - 2026-10-05

- Implement DungeonReset from the pinned FFOracle model, deferred view changes, native minimap texture110 ownership and far-background signed scroll accumulation.
- Run the actual Map101 actor/frame path: actor8 completes fourteen steps at1028, story requests Map100 at1081, and the existing lifecycle enters it at1082. Retain1083/event1/block0/payload2490/opcode0x07 before AddMoney300.
- Validate184 isolated original ARM cases plus12 frozen DungeonReset projections, all24 CTest targets and retail regressions. Full field families remain pending.
- Import the frozen200 VM-op vectors losslessly; field inventory is0/0/2,625. Preserve battle/effect hashes and concurrent sibling work.

## 0.1.41 - 2026-10-01

- Connect0x69 owner waits, same-pass non-consuming completion triggers, synchronous record discard and parallel common execution. Preserve called-event ownership and root wait modes.
- Implement0x1f unsigned speed/clamp/player-duration semantics; preserve stationary elevation in the actor motor. Add192 original ARM cases and focused wait/scheduler checks.
- Live opening reaches833/Map101/event261/block13/payload2591/0x5e. Map101 was entered through the existing pending request; no destination frame tail or first battle is claimed.
- Freeze FFOracle0.13.0 at35d1207, reconcile native field coverage, and add screen/hit lossless intake. All2,425 field vectors remain pending; battle inputs unchanged.

## 0.1.40 — 2026-10-01

- Execute live0x68 with persistent32-word actor queues, original immediate first-command setup and existing animation ownership. Map101 actor8 now has14 upward commands owned by event10; retain0x69 at833/block7/payload3484.
- Freeze the delivered event contract at FFOracle5df8266; separately import1,825 field vectors losslessly as pending. Preserve all battle/effect fixture bytes.
- Validate128 original ARM setups/short actor ticks,2 local boundary cases,68 live lifecycle cases, all22 CTest targets and retail regressions. No whole-frame claim.

## 0.1.39 - 2026-10-01

- Connect live0x1b camera selection, zero-duration0x43 oblique and0x64's map
  option0x200 update to their original owners. Preserve player/control state,
  actors/resources and unrelated serialized map mirrors. Unsupported timed view
  changes and other defined map-flag selectors remain explicit boundaries.
- The opening now reaches833/Map101/event10/block6/payload3464/opcode0x68 after
  selecting actor8, setting angle70 and scheduling the existing fade. No actor
  command progression or destination frame tail is claimed.
- Release/20 CTest targets pass, including196 view cases (192 native ARM,4 local),
  68 lifecycle cases and302 retail field checks. Pinned conformance2,137/0/1,900
  is unchanged; all150 actions pending. No combined unique total is inferred.
- New Opus event-VM delivery was located but not imported mid-milestone. No
  FFOracle/FFSmith edits, battle work or new upstream fixture intake.

## 0.1.38 - 2026-09-30

- Native opcode0x20 resolves literal/work operands and performs original position
  clamping, recentering, elevation, origin and direction bookkeeping. It preserves
  action/appearance, images, animation and palette ownership. Missing actors and
  unavailable geometry retain explicit boundaries.
- The live opening now raises hidden actor6 to64 pixels and retains frame833,
  Map101 event10/block2/payload3437/opcode0x1b before camera target selection.
- Release/19 CTest targets pass:260 position cases (256 native ARM,4 local),
  68 lifecycle cases and302 retail field checks. Pinned conformance remains
  2,137/0/1,900 with150 actions pending. No combined unique count is inferred.
- Started clean from user commit1055c0d. No FFOracle/FFSmith edits, new upstream
  intake or battle implementation. Scheduler/reference/reload research remains
  with Opus; source-backed field implementation continues toward the first battle.

## 0.1.37 - 2026-09-30

- Script visibility now changes persistent actor flag0x400 and palette selection,
  preserving appearance/action state and animation/image ownership. Literal IDs,
  first-match lookup and missing-actor completion follow the original ARM code.
  The earlier control-only opening service now updates its real actor as well.
- After live Map101 entry at832, actor6 is hidden at833. The opening retains
  event10/block1/payload3427/opcode0x20 before changing elevation or running the
  destination frame tail. This next instruction is ordinary source-backed work.
- Release and18 CTest targets pass, with67 visibility cases (64 ARM,3 local),
  68 lifecycle cases and302 retail field checks. Pinned conformance remains
  2,137/0/1,900 with all150 actions pending. No combined unique count is inferred.
- Preserved the uncommitted0.1.36 milestone and its historical evidence; no
  FFOracle/FFSmith edits, fixture intake or battle changes. Commit text is supplied
  for the user's GitHub Desktop workflow.

## 0.1.36 - 2026-09-30

- The live opening now releases Map0 through ReleaseProcess, runs the required
  InitInit phases and existing MapSelect reset, and enters Map101 at832 using
  the original pending request. The scene and persistent registries remain owned.
- Destination player, eight actual character events, images/animations, shadows,
  far background and event roots are installed. Requested direction0 is retained.
  Frame833 executes boot flags10/11 then retains event10/block0/payload3423/opcode0x21.
- Release/17 CTest targets pass, including68 lifecycle cases and302 retail field
  checks. ARM InitPlayer has64 native replay cases; lifecycle call-order probes
  use explicit seams and do not claim whole-InitInit ARM parity. No aggregate
  unique-test count is inferred. Snapshot hashes and reproduction are recorded.
- FFOracle's eight existing inputs were pinned before implementation; six-file
  inventory2,137/0/1,900, all150 actions pending. No battle implementation or new
  fixture families. Started clean at user commitc3b9b77; no commits/upstream edits.

## 0.1.35 - 2026-09-29

- Added InitInit's character-image cleanup shared by resource and actor owners.
  It preserves actor state, chip textures and other palettes;16 original ARM cases
  and3 ownership checks pass. Full scene teardown remains pending; opening still832.
- Release/16 CTest targets pass:10,488 unique checks, zero failures. Upstream job
  additions raised pending inventory to1,856; BSC remains2,137/0 and all150 actions
  remain pending. Started from clean user commit9584468; no new commits/upstream edits.

## 0.1.34 - 2026-09-29

- Added original map-select local-bank reset, preserving globals, six persistent
  pages, work/page aliases and special metadata. 72 original ARM snapshots and1
  local check pass. Integration awaits InitInit/ReleaseProcess; the live opening
  remains at832 before destination initialization.
- Release/15 CTest targets pass:10,469 unique checks, zero failures. Tested battle
  inventory remains2,137/0/1,796, with all150 actions pending. Exact imported hashes
  saved separately; existing work and FFOracle preserved. No commits.

## 0.1.33 - 2026-09-29

- Native0x41 request scheduling in an explicit field host, ending event dispatch
  while allowing old-frame cleanup. The opening now stops at832 before InitInit;
  map101 loading/actor ownership remain unimplemented. 256 ARM records and5
  boundaries pass, with3 additional retail checks.
- Release/14 CTest targets pass:10,396 unique checks,302 retail field checks.
  Concurrent upstream additions increased imported pending cases to1,796;150
  action records also changed upstream and remain pending. Original intake reports
  preserved; no FFOracle edits, battle action implementation or commits.

## 0.1.32 - 2026-09-29

- Native0x34 music-fade scheduling/optional wait11 and0x37 logical stop reservation.
  Explicit sound state is required; no audio backend or sound-update clock added.
  416 original ARM records and4 local boundaries pass.
- Opening now reaches the retained map101 request at831/common0x104/block35/
  payload2362/opcode0x41, operands101,0,1,1,0. Map transition remains unimplemented.
- Release/13 CTest targets pass:10,132 unique checks,299 retail field checks.
  Battle inventory unchanged at2,137/0/1,740. Existing and upstream work preserved.

## 0.1.31 - 2026-09-29

- Added original English Prologue effect7/8 to the live player, with direct-image
  resource binding, crop and opacity drawing. Existing effect contracts unchanged.
- Title starts748 and resumes the script into another key wait749. Third explicit
  input800 reaches opcode0x34 at event1/block16/payload462. Repeatable `--key-tick`
  supplies those inputs for snapshots; unsupported instructions remain retained.
- Release/12 CTest targets pass:9,708 unique checks,295 retail field checks.
  Six sampled title frames exactly match the unchanged FFOracle renderer. Battle
  inventory stays2,137/0/1,740; no battle actions or upstream changes.

## 0.1.30 - 2026-09-29

- Native opcode0x67 keyboard wait and same-scene event-mode request. Ordered input
  alias writes, bounded trigger queue and variable-write/release behavior pass576
  original ARM records plus4 boundary checks.
- Opening now waits for input at697; explicit confirmation at700 reaches original
  logo removal at737 and the next effect request at748/event4/block3/payload1212.
  Narration preview supplies keyboard state and a second explicit snapshot input.
- Release and12 CTest targets pass:9,703 unique checks,290 retail field checks,
  zero failures. Battle inventory stays2,137/0/1,740. Existing work preserved;
  FFOracle and upstream expectations untouched. No battle action implementation.

## 0.1.29 - 2026-09-29

- Native effect layer evaluation/draw stream and field ownership lifecycle follow
  Opus's delivered contract. All350 unchanged upstream vectors plus6 explicit
  boundary checks pass; full binary32 key states and graphics calls are compared.
- Opening effect7/72 allocates on659 and resumes event3 on660. The narration
  preview draws its original three logo layers; the real script now stops at
  frame697/event1/block10/payload417/opcode0x67. Later removal remains unreachable
  through the script and is tested separately.
- Preserved motor/NPC work and1,740 pending battle cases. Release/11 CTest targets
  pass, with287 retail field checks and9,120 unique checks overall. Pixel comparison
  documents the one-level byte-versus-float blending difference; no GL parity claim.

## 0.1.28 - 2026-09-28

- Added native flat actor destinations and incremental motor, persistent float32
  animation clocks, direction changes and complete supported keyboard command setup.
  576 original ARM cases run without helper stubs;581 motor checks pass.
- Added `NPC Preview.cmd`: original room501 event2 image/animation, persistent
  appearance and collision, Space talk selection and H visibility toggle. Flags
  and initial appearance phase are explicit fixture inputs. Dialogue is not run.
- Release and10/10 CTest targets pass;62 walking checks include8 new NPC checks.
  Hidden-NPC initial pixels match the existing one-player scene; snapshots inspected.
- Preserved opening frame659/effect0x25 and all pending battle actions. FFOracle
  and expected upstream outputs remain unchanged; conformance2,137/0/1,740.

## 0.1.27 - 2026-09-28

- Added persistent64-slot field actors, original event initialization, shared image
  ownership, appearance/hide transitions and the three appearance command paths.
  Character roots can use the native event loop with an explicit actor registry;
  observed flag/variable mutations refresh appearance in the same script pass.
- Added512 original ARM reference records with the FFOracle NULL guard enabled,
  plus synthetic and retail room501 event2 integration checks. Animation controller
  execution and RNG remain explicit services; NPC rendering/motor integration is next.
- Imported all150 unchanged action vectors as pending. Native conformance remains
  2,137 passing, zero failures,1,740 pending. No battle action implementation.
- Preserved the real opening boundary at frame659/event3/block3/payload922/opcode0x25;
  Opus retains ownership of effect evaluation and lifetime research.

## 0.1.26 - 2026-09-28

- Stabilization: Release build, all8 CTest targets and inclusive retail suites pass:
  core327, field280, walking54, collision792; camera788, controller3,226,
  BSC2,137 and presentation11. Binary audits and walking snapshot/pixel regressions
  pass. Opening remains frame659/event3/block3/payload922/opcode0x25.
- Added native flat-map actor occupancy, appearing-event order, active/passive hit,
  counter reach, IsSelectedEvent and SelectedEvent/talk look changes. The768-world
  fixture covers5,376 original ARM calls with prescribed appearance/destination
  seams. NPC lifecycle/rendering/live event integration remain pending.
- Refreshed the handoff with two scoped opening effect execution/ownership research
  questions. Recorded FFOracle's completed action/reaction/Escape contract and150
  whole-action vectors as pending native intake; no battle action implementation
  or expected vector output was changed during stabilization.
- Connected the original keyboard-controller branch to the walking fixture:
  direction priority, step locking, blocked-turn/retain-action rules, normal-speed
  restoration and movement-complete signaling. Windows keys now supply original
  masks directly to the native controller.
- Preserved random-selection demand even for one candidate. The inspection scene
  records these Rand(1) draws and interaction requests; live game RNG, NPC/event
  services and analog controls remain unconnected.
- Added 3,216 original ARM reference cases for pass masks, selection, dispatcher
  ordering and flat command setup, with explicit external service seams. All
  3,226 controller checks and seven CTest targets pass. Eight additional retail
  walking checks bring other reconstruction coverage to661 checks.
- Camera and pixel comparison remain passing. The real opening still stops at
  effect0x25/frame659; no fabricated party, interaction, warp or menu is added.

## 0.1.25 - 2026-09-27

- Replaced the walking preview's provisional camera with original per-layer
  tracking, scroll factors, edge-clamp settings and outside-map chip rendering.
  Map501 follows Sol without clamping, as specified by its original metadata.
- Reconstructed isolated scroll history, fixed-point auto-scroll and map-shake
  ordering. These calculations are not yet connected to event-driven playback.
- Reused FFOracle's ARM harness to export 768 synthetic cases from the original
  camera routines, with zero stubbed calls. All 788 native camera checks pass;
  the executable has no emulation or Python dependency.
- All six CTest targets and 653 other reconstruction checks pass. The initial
  camera-adjusted scene matches all 245,760 pixels of the independent reference.
- Original keyboard path evidence confirms the fixture's six-tick normal speed.
  Full player control, NPCs, exits and menus remain pending; opening stop unchanged.

## 0.1.24 - 2026-09-27

- Added a native field walking preview and double-click launcher: original room501,
  Sol's source appearance/animation, ground/overhead layers and animated wall clock.
- Reconstructed flat cardinal stepping and directional map collision, with source
  speed/duration tables. Verified original0=Up/1=Down mapping against ARM data;
  preserved serialized numeric scroll factors separately from wrap flags.
- Shared the validated MtxAnm parser between field and battle archives. New window
  uses the flicker fix's completed-frame presentation.
- 44 new checks pass (30 synthetic,14 retail); all five CTest targets pass. Initial
  native scene is pixel-identical to FFOracle composition plus the original idle
  sprite. Raw ICP/PNG sheet equivalence and updated ARM audit pass.
- Preview keyboard/camera remain explicit PC choices. NPCs, events, exits, battles,
  audio and menus are inactive. Original opening still stops at effect0x25/frame659.

## 0.1.23 presentation repair - 2026-09-27

- Fixed direct-to-window repainting in both previews: compose offscreen and copy
  the completed frame, preventing intermediate clears/text/sprite drawing from
  being displayed. Reuse the buffer and release its resources on resize/close.
- Stop redundant narration timer repaints while paused or at a service boundary.
- Added 11 Windows presentation checks. Three real before/after snapshots are
  pixel-identical; all four CTest targets and existing retail checks pass.
  See docs/PREVIEW_FLICKER.md. Effect playback and field progress are unchanged.

## 0.1.23 - 2026-09-27

- Added typed opcode-0x25 requests and native effect archive/layer/track readers,
  original language replacement, loop/key selection and isolated actor-state logic.
- Corrected animation texture bindings to signed four-byte (group, entry) pairs.
  Opening effect 7/72 now resolves animation 7/3 and the original title-logo atlas
  3/38/0; packed ICP pixels match the Toolkit PNG exactly.
- Added native effect resource inspection and preview preparation. The event
  remains pending at frame 659: playback, live ownership and drawing are not yet
  integrated. Asset preparation cannot acknowledge or bypass the command.
- Added 31 synthetic and 7 retail checks: 607 reconstruction checks and 2,137 BSC
  cases pass (2,744 combined). Three CTest targets and updated binary audit pass.

## 0.1.22 - 2026-09-27

- Added native story text/name parsing for six language slots, bounded English
  word/newline layout, sixteen sentence slots and original reveal/hold/exit timing.
- Connected narration wait9 to shared completion trigger10 at the frame tail.
  Input is required for the opening's zero-duration hold; it is never auto-confirmed.
- Added ffseraph_narration, a Windows presentation of the original opening text
  driven by actual field events. It uses a PC font and solid inspection backdrop,
  not a reconstructed map or pixel-identical Android glyphs.
- Confirming at test frame533 continues to event3/block3/offset922, image effect
  0x25, at frame659. The image service remains an explicit stop.
- Corrected special variable5/4's name from mainMode to language: GameClass+0xc
  selects localization and maps Korean5 to English1 for event asset branches.
- Added31 synthetic and7 retail checks:569 reconstruction checks plus2,137 BSC
  cases pass (2,706 combined). Three CTest targets and updated ARM audit pass.

## 0.1.21 - 2026-09-27

- Added native ICP/INP/PNG image loading, character image sharing, chip ownership
  and fresh opening bootstrap from original map/scenario/character records.
  Both opening ICP images match independent Toolkit PNG pixels exactly.
- Connected actual resource state to palette waits; ARM verifies startup reset
  uses mask7, correcting another decompiler Boolean annotation.
- Ported field fade timing/completion, map references, control-motion status and
  encounter-effect configuration. An absent script button can be removed only
  with known slot state; allocated widgets still require UI ownership.
- The original opening and common0x105/110/118 reach narration53 at frame52,
  event1/block3/offset331. Added optional raw image directory to the trace CLI.
- Added57 synthetic and11 retail checks:531 reconstruction checks and2,137 BSC
  cases pass (2,668 combined). No rendered field, warp or playable battle yet.

## 0.1.20 - 2026-09-26

- Implemented native palette modes/colors, frame-tail timing, loops, pause/restart,
  delayed reset, texture lifecycle state and original target selection.
- Connected optional verified palette scene state to field wait13, shared
  completion triggers and synchronous/parallel event dispatch. Uninitialized
  production resource state remains an explicit boundary.
- Added59 synthetic and3 retail-packet fixture checks. Instant changes preserve
  prior activity; an unloaded selected controller can still govern the wait.
- 463 reconstruction checks and2,137 native BSC cases pass (2,600 combined).
  Real startup still stops at map0/event1/block0 pending image ownership; no new
  rendered scene, encounter or player roster is claimed.

## 0.1.19 - 2026-09-26

- Reconciled FFSeraph a459b10 against FFOracle0.10.0 d3d006a and FFSmith8cdd3da,
  preserving their existing working-tree edits and historical evidence.
- Added reproducible test-only import of five unchanged FFOracle vector files,
  SHA manifests and native coverage reporting. All2,137 BSC records pass;
  other1,590 records are explicitly not implemented.
- Corrected BSC arithmetic edge cases, comparison/flag defaults, status/flag
  conditions, random ranges/biased weighted choice, actor search, message waits
  and action/end-service boundaries. Removed guessed party-size fallback.
- Added native field banks with six-page aliasing, signed references and field
  arithmetic, appearance/trigger subset, call/return, timer waits, root dispatch,
  logical BGM reservation and control-actor visibility. No Host dependency.
- Added --trace-field-start: original map0/event0 takes blocks0->2->3->4, then
  event1/block0 stops at the palette-controller boundary, payload offset303.
  Party mutations, warps and formation150 are still not executed.
- Added reproducible ARM audit of field tables and the palette argument
  correction: preserve byte9 mask7; byte11's Boolean is ignored by the wrapper.
- 401 reconstruction checks pass (327 synthetic,74 retail), plus2,137 native
  conformance cases. Battle preview remains unchanged; no playable battle yet.

## 0.1.18 - 2026-09-20

- Added native map-index/chunk, map-prefix/default-spawn and complete field-event
  readers, plus --inspect-field-map with original command bytes and offsets.
- Verified map 0's New Game default tile (1,1), the candidate opening map chain,
  and map 300/event 5's formation-150 request through common event 0x101.
- Confirmed signed event IDs/counts against ARM64. Preserved original unsigned
  packet lengths and rejected invalid counts, truncated data and offset overflow.
- 321 checks pass. Saved native inspection reports and static route evidence;
  event conditions, scheduling and the first-battle party remain unexecuted.

## 0.1.17 - 2026-09-20

- Added bounded native scenario records and the original InitGameData party-seed
  assignment order. New --inspect-scenario-start command reports all16 records.
- Verified scenario0 leaders0/4, active party0 and raw map0/tile0,0; no field
  events or live battle roster are assumed. 279 checks pass.
- Recorded the player-state provenance chain and deferred external collaboration
  at the user's request. Removed the Git ignore rule excluding the test suite.

## 0.1.16 — 2026-09-20

- Corrected sprite source X/Y order against original ARM64 instructions; all17
  enemy48 frames fit the sheet. Earlier out-of-bounds labels were decoder errors.
- Read signed formation positions and enforce formation record boundaries.
- Recovered animated enemy center adjustment, 640x384 scene coordinates and
  steady background centering/stretch; removed arbitrary 3x actor placement.
- Added the enemy wait-appearance selector and neutral resting default; R resets
  to rest, and --sequence supports deterministic inspection of other animations.
- 262 checks pass; resting and two corrected walking poses visually inspected.
- Added progress/timetable assessment; no playable combat or full startup yet.

## 0.1.15 — 2026-09-20

- Added bounded native animation sequence, keyframe, loop, and part decoding.
- Reconstructed integer tick selection and loop limits from MtxAnmData::Draw.
- Preview plays sequence 13 with original local offsets and horizontal flip;
  arrows browse sequences, Space pauses, N steps. Timer speed remains provisional.
- Added deterministic --snapshot ... --tick N exports. Three key poses visually
  inspected; 242 checks pass. Interactive window controls not manually exercised.
- Original global placement, battle-selected animation IDs, and combat remain pending.

## 0.1.14 — 2026-09-20

- Added original enemy model metadata and native battle sprite frame decoding.
- Preview draws enemy 48 through the recovered character-backed model path;
  Left/Right browse original frames with explicit out-of-sheet boundaries.
- Verified actor screenshot and 227 passing checks. Pose selection, scale and
  placement are diagnostic; original animation playback remains pending.

## 0.1.13 — 2026-09-20

- Added Windows-native background preview window with original PNG decoding,
  aspect-preserving resize and diagnostic data from the native monster loader.
- Added headless PNG export using the same rendering routine; visually verified.
- All 221 logic checks remain passing. Actor sprites, animation and combat are
  not present; original background-to-encounter mapping remains unverified.

## 0.1.12 — 2026-09-20

- Added integrated initial-character snapshot and --inspect-initial-state mode.
- Connected allocated slots, innate upgrades, resolved magic, passive effects
  and partial numeric equipment stats under explicit initial-state assumptions.
- Preserved rejected slot inserts and per-character numeric boundaries. All 21
  original records assemble; 20 yield partial stats, one stops at passive 102.
- All 221 checks pass. Full equipment calculation and prologue party remain pending.

## 0.1.11 — 2026-09-20

- Reconstructed ability-slot insertion/replacement, negative continuation cells,
  and the original append-overlap behavior.
- Added explicit invalid-layout boundaries and a base-capacity inspection probe.
- All 211 checks pass; capacity/mastery progression and final party integration remain.

## 0.1.10 — 2026-09-20

- Reconstructed linked-spell knowledge with original category/ID restrictions,
  recursive short-circuiting and explicit malformed-cycle rejection.
- Expanded job loading and reconstructed innate ability refresh/upgrades.
- Inspection shows linked knowledge and innate abilities with explicit empty
  shared-state assumptions. All 196 checks pass; equipped-slot initialization remains.

## 0.1.9 — 2026-09-20

- Added original passive candidate traversal from explicit job, ability-slot,
  equipment and resolved magic-knowledge snapshots.
- Added native magic category loader; documented linked-spell knowledge as a
  required dependency rather than treating missing learned bits as false.
- All 181 checks pass; actual party-state integration remains pending.

## 0.1.8 — 2026-09-19

- Connected passive selection to recovered flag/modifier/command-mask effects
  with explicit shared/member learned context and atomic unsupported boundaries.
- Added original command category-mask loader and learned-rank merging rules.
- Added 14 checks; all 168 pass. Actual candidate gathering and party integration
  remain pending; CLI stat probes retain their existing limited scope.

## 0.1.7 — 2026-09-19

- Added native passive definition loader, original selected-list update logic,
  and isolated flat/percentage stat effects using a fixed base snapshot.
- Preserved command-rank replacement, stacking and incoming-effect decisions;
  unsupported eighth-stat targeting remains explicit.
- Full passive effects and candidate gathering remain pending. All 154 checks pass.

## 0.1.6 — 2026-09-19

- Added native original item records and signed direct equipment bonuses.
- Preserved slot order and per-item attribute clamping; inspection shows a
  separate direct-item probe without claiming final stats.
- Traced passive source ordering and dependencies. Added 13 checks; all 137 pass.

## 0.1.5 — 2026-09-19

- Added native 99-row level and 33-job growth readers with section bounds checks.
- Reconstructed the initial fixed-point base-stat path with character additions,
  integer behavior and original caps, for explicit zero-mastery snapshots.
- Inspection now shows pre-equipment stats; final equipment/passive effects and
  party initialization remain pending. All 124 checks pass.

## 0.1.4 — 2026-09-19

- Decoded the additional starting ability section into learned ability/magic
  lists and original bit masks; inspection now distinguishes these from slots.
- Preserved original zero/high-ID, duplicate, pair-count and member-count
  behavior, with explicit rejection of negative out-of-mask writes.
- Added 14 checks; all 110 pass. Slot refresh and stat calculation remain pending.
- Traced fixed-point player-stat dependencies and documented the incorrect
  attribute-label assumption in the earlier Toolkit notes without modifying it.

## 0.1.3 — 2026-09-19

- Added checked native starting-character loader and `--inspect-start-data`.
- Recovered jobs, raw levels, attributes, equipment and six signed ability slots;
  retained the additional ability section for later reconstruction.
- Cross-checked all 21 retail records with the Toolkit; 96 checks pass.
- Documented player initialization dependencies and saved-mode request semantics.
- Corrected the CLI version banner, which was stale in 0.1.2.

## 0.1.2 — 2026-09-19

- Reconstructed EndBattle party HP/MP writeback, conditional personal/shared
  recovery and persistent status normalization from source and ARM instructions.
- Added explicit snapshot API and 14 cleanup checks; all 85 checks pass.
- Documented remaining resource-release and mode-change dependencies. The CLI
  retains its honest cleanup boundary; actual party initialization is still absent.

## 0.1.1 — 2026-09-19

- Recovered enemy life stats directly from boot_data and original formation flags.
- Verified actor parameter dispatch and signed word reads against the Android
  binary; enabled parameters 2..10 and backward branches.
- Added original control-flag writes and F0 phase transition requests.
- Added an explicit damaged-state fixture and an isolated phase-6 end driver;
  script continuation, 15-count fade and timer/fade wait ordering reach the
  scene-4 cleanup boundary. Full scheduler and cleanup remain unimplemented.
- Added reproducible binary provenance/disassembly audit and independent Toolkit
  parser cross-check. 71 native checks pass, including retail threshold paths.
- Enabled MSVC exception unwinding explicitly for all targets.

## 0.1.0 — 2026-09-19

- Initial native x64 research harness: original formation/BSC loading, limited
  mode-100 interpreter, explicit unsupported boundaries, 34 passing checks.
