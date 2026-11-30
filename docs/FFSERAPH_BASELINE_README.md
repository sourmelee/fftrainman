# FFSeraph

Native C++17 reconstruction of Final Fantasy Dimensions for Windows, using
FFOracle's original-game contracts and locally supplied retail assets.
Started 2026-09-19. Current version **0.1.290**.

See [current development](CURRENT.md) for the latest checkpoint, test status,
save-system scope and next blocker. Historical evidence stays in [handoff](HANDOFF.md).

## Play the campaign

Open **FFSeraphLauncher.exe** from the portable Windows package. A local
build puts it in `build/portable-launcher`. On first launch, place your
Android OBB and any Mobile scratchpads beside the executable or use
**Choose folder**. Select **Import found files**, then **Play**. The package
defaults to its local import. If you
already have extracted Android game data, select its folder instead.
Choose **New Game** or **Load Game** in the game.
[Portable build and setup instructions](launcher/README.md)

Press **F1** to switch between imported Mobile artwork and Android artwork.
If the game starts with Android artwork, the first switch prepares the
Mobile images in the background and applies them when ready.
The launcher shows the selected game data and whether its Mobile artwork has
been verified. **Check save…** compares a native save with the selected folder.
Use arrows to move or select, Enter/Space to interact or confirm, and Esc to
open the party menu on the field. F10 opens the desktop pause menu. Config
exposes keyboard and XInput bindings. Hold **Shift** or the controller's
**left bumper** while moving to dash. Release it to walk from the next tile.
The **Field dash (hold)** action has its own keyboard and controller bindings.
Config → Controls also remaps **F1–F12 actions** and assigns two-button
controller shortcuts to desktop actions.

**Save Game and Load Game** offer 30 numbered native game files (`.ffsave`)
with map names, party sprites, and play time. The chapter-ending prompts
after Asmodai and the pirate battle can also write these files. The party
menu offers Quick Save. The portable installation keeps saves in its own
`saves` folder. The audited Android 1.1.9 and 1.2.0 extracts can use each
other's native saves. Debug has a separate file.
[Retail save list](reports/retail-save-list-233.md)

**F4** opens Debug Tools. Use **Set Up Scenario** from an idle field to copy the
session for testing. A session started from a native game file, recovery, or
Debug Scenario can use **Write Suspend**, then **Load Suspend** from the title
screen. F5 and F6 open the separate Replay States (`.ffs`) screens. See
[Debug Scenarios](reports/debug-scenarios-232.md) and [disk suspend](reports/disk-suspend-234.md).

**F4 → Story Inspector** shows nearby visible exits and interactions, how to
activate them, and what the story is currently waiting for. Left and Right
page through the results. Copy Diagnostic copies technical details for a
report. The page hides destination names and story conditions.

**F4 → Stop History** browses completed captures. Use Left and Right to
choose a bundle, then open its exact pre-stop checkpoint paused, pin it, or
copy its diagnostic. Map-entry recovery is listed separately. Pinned bundles
are saved in `saves/debug-tools/pinned-stops`.

**F4 → Battle Inspector** is available during battle. It shows the current
wait, pending actions, party HP/MP and known status counters. Recent Actions
shows observed changes such as MP use, misses, and reflection. Enemy HP,
MP and statuses start hidden each time the page opens.

**F4 → Retry Bookmarks** keeps named checkpoints in
`saves/debug-tools/retry-bookmarks`. Choose **Bookmark Field Reload** at a
safe field point. Open it to start an exact recording, then choose
**Bookmark Exact Session** to keep a battle or dialogue in progress while
the recording is within its input limit. Both kinds open paused. The list
shows the saved location and frame. Enter accepts the suggested name, or
type your own before saving.

**F4 → Capture Issue Report** writes a local bundle under
`saves/debug-tools/issue-reports`. It includes the last presented game
image, up to 240 recent gameplay inputs, and the current event or battle
diagnostic. Use it when a scene looks wrong or stops responding to normal
play. [Capture details](docs/AUTOMATIC_CAPTURE.md#manual-issue-reports)

**F4 → Compare Checkpoints** shows changes between two native Game Files,
bookmarks, or captured native stop prefixes. Select Before or After and use
Left or Right to choose a source. Select Compare to see changes or Copy
Comparison for the full text. Exact sessions are verified before comparison.

New **Write Suspend** captures use `saves/debug-tools/suspend.ffsave`.
They contain a native field anchor and at most 12,000 subsequent inputs,
with a verified runtime endpoint. Old `.ffsuspend` files remain readable.
This consolidates existing suspend functionality into `.ffsave`; direct
snapshots of every live owner and retirement of legacy Replay States remain
pending. See [the save milestone](reports/save-consolidation-253.md).

**Automatic stop reports** are stored in
`reports/automatic-stops/stop-history.log` beside the game executable.
The same directory holds recent recovery files and stop bundles.
[Automatic capture](docs/AUTOMATIC_CAPTURE.md)
When a bounded native session encounters a stop, its bundle also keeps the
last completed state as `stop-NN-before.ffsave`.

## Verified campaign progress

- The copied Chapter 4 route completes the second Underwater Temple guard
  encounter and reaches Underwater Temple 3F (Map 1009) on both asset
  sets. The guard's Temptation action uses the shared battle-script runner.
  [Temptation and campaign evidence](reports/temple-temptation-269.md)
- The copied Chapter 4 route continues through the Underwater Temple.
  The Mobile artwork profile now draws the harp attack that stopped
  Formation 147. [Temple route and atlas evidence](reports/underwater-temple-atlas-268.md)
- The copied Chapter 4 route uses Bubbly Water at the Rusalka pier and enters
  Map 209 on both asset sets. Its screen animation now completes. The route
  wins Formation 133 on Map 1000 and reaches a saveable Map 1001.
  [Campaign continuation](reports/map209-screen-animation-267.md)
- Ordinary weapon attacks now read the original item flags. Mythril Sword
  no longer produces unintended HP recovery, and Blood Lance retains its drain.
  See the [weapon and development audit](reports/development-audit-2026-11-20.md).
- The copied Chapter 4 route completes the Rusalka night sequence and enters
  the sewers. Formation initialization runs through the live battle-script
  owner. The route passes Toad encounters and reaches Map 705, where Eduardo
  joins as the fifth member and the party receives 3 JP. Android and Mobile
  cold-load and render the resulting native save with matching state.
  These saves use 20× reward rates. See [handoff](HANDOFF.md) for provenance.
  [Sewer verification](reports/formation-init-milestone-252.md)
- The same five-member route crosses Faerie Forest, passes the Gypsy camera
  stop, defeats Formation 88 and receives Bubbly Water. Android and Mobile
  produce identical quest state; ordinary reloads preserve rewards without
  duplicating them. Version 0.1.256 corrected the cutscene-end sprite tint.
  [Camera and quest verification](reports/map-camera-milestone-254.md)
- The copied post-Styx route returns to the surface, clears the scripted
  pirate battle, and flies with Adrian to the next continent. The ordinary
  world-map checkpoint loads with either asset set.
  [Temple return and gryphon route](reports/temple-return-279.md)
- The Cave of Dread route defeats Hecatoncheir and completes Graham’s
  recruitment. Its ordinary checkpoint loads with either asset set.
  [Cave of Dread verification](reports/curse-breath-282.md)
- The Chapter 5 route clears Castle Falgabard and the hidden passage, then
  completes the lower Mt. Gulg story scene. Both asset sets load the
  resulting Map 806 checkpoint.
  [Castle Falgabard and Mt. Gulg verification](reports/falgabard-passage-282.md)
- A copied Asmodai continuation passes the chapter-ending save and reloads
  into story bank 4, reaching Map 300. The original stopped battle snapshot
  has not been replayed; see [handoff](HANDOFF.md) for evidence and limits.
- The ordinary copied Save 8 route reaches controllable Map 2517. The Map 3000
  entrance remains the next step to verify from that route.
  [Campaign route audit](reports/campaign-stopper-audit-235.md)
- The copied DroidDeck campaign on Map 2603 completes Final Backdraft and
  Formation 145, crosses into scenario 2, and reaches controllable Map 1.
  Both asset sets load the resulting native checkpoint.
  [Campaign recovery verification](reports/baugauven-position-milestone-243.md)
- The scenario 2 checkpoint now walks into Braska on both asset sets.
  The Android route continues through the Cave to Deist to Drake. Both asset
  sets pass the scripted party revival and reach the following Esuna cast.
  [Route verification](reports/scenario2-held-input-milestone-244.md)
  [Drake verification](reports/drake-event-revival-milestone-245.md)

## Selected milestones

**Adaptive presentation.**
16:9, 4:3, the original 5:3 and custom aspects at any window size or in
borderless full screen. Battles keep their native 640×384 composition and use
integer **Auto Cover** (fills the screen, crops), Auto Fit, Manual or opt-in
Fractional zoom. Fields render genuine extra scenery with an independent field
zoom. Menus, dialogue and the battle HUD use their own UI scale and adaptive
anchoring. Fades and flashes cover the whole viewport in their original order.
F7 aspect, `[` `]` zoom, `\` battle fit, Shift+`[` `]` UI scale, Options →
Display. Gameplay, saves and replays are unaffected. See
[presentation](docs/PRESENTATION.md).
For a 1280×720 display, **Manual 2× field zoom** fills the viewport with
integer pixels and crops 24 physical pixels at the top and bottom.

The world map has a minimap. **Options → Display** also offers experimental
field perspective for compatible maps. Flagged terrain blends the lower part
of grounded character sprites. See the [field presentation checklist](HANDOFF.md).

The Chapter 2 Mazewood campfire now uses the original warm light falloff.
The shared circle renderer had reversed its center and rim colors, producing
bright rings. The correction also applies to battle circle effects.
See [campfire verification](reports/campfire-illumination-255.md).
Field palette resets also include enabled characters while they are hidden,
as in the original engine. This fixes Alba's campfire silhouette and the black
player sprite after Bubbly Water. See [palette verification](reports/field-palette-selection-256.md).

**Audio.** Field and battle music use the original sample loop points in both
soundtracks, including portable Android OBB imports. F3 opens
Original/Chiptune options. M toggles mute and
plus/minus changes volume. See [audio controls](docs/AUDIO.md).

**Lux's reunion is playable.** Visit Diana's house and return to town to
reunite the party. The new relative actor commands complete the scene and
return control. The route reaches Castle Lux's next map-edit step.
See [the milestone](reports/lux-reunion-milestone-161.md).

**Job completes the ten-entry party menu.** Preview jobs, raise level caps,
and change jobs through the original Ability and Equip sequence.
See [Job controls](docs/FIELD_JOB.md) and
[the milestone](reports/job-menu-milestone-160.md).

**Ability is available in the party menu.** Set, remove, and sort learned
abilities. Equipment abilities refresh the member and open Equip when needed.
See [Ability controls](docs/FIELD_ABILITY.md) and
[the milestone](reports/ability-menu-milestone-159.md).

**Row is available in the party menu.** Change front/back rows and swap members
among the five positions. Rows stay with members and the field leader updates
with the order. See [Row controls](docs/FIELD_FORMATION.md) and
[the milestone](reports/row-menu-milestone-158.md).

**Config, Quick Save and Save work from the party menu, and the retained
item-reward battle stop is fixed.** The shared result screen grants drops once,
waits for confirmation and returns to the field. Its captured Android fight now
finishes with one Potion. All639 positive retail item ids pass76,680 result-entry
contexts; whole-battle admissions remain unchanged. See
[the item-result milestone](reports/item-result-milestone-157.md) and
[menu controls and save behavior](docs/MENU_SYSTEM.md).

Lux's arrival remains complete, with player control at15181/map500. This menu/
battle-recovery work does not advance the story.
The preceding [frequency milestone](reports/actor-frequency-milestone-155.md)
verifies317 retail subsequences and231 completed prescribed queues.

Development now uses **whole-corpus capability batches**, with retail abilities
as conformance specimens. The first review inventories all magic/command/BSC
records and recommends generic targeting before another story checkpoint.
See the [original coverage review](reports/coverage-strategy-first-milestone.md).

Opening Preview now supports **F8** expanded map rendering (debug/testing),
**F9** show/hide debug panels, and **F11** borderless full screen. The toggles
are independent and remembered between launches. Expanded maps reveal more
scenery at the same integer pixel scale; menus, dialogue and HUD stay in the
centered 640×384 area. Battles retain their normal framing. Walk/NPC Preview
also supports expanded maps; all previews support F9/F11.

World-map presentation now snaps its internal zoom to whole-number enlargement.
Dialogue and in-game menus use an embedded crisp pixel font, and dialogue boxes
match the original 600-pixel text width. Existing saves keep their original
replay layout and remain compatible. See [display controls](docs/INTEGER_SCALING.md).

**Castle Lux entry** now continues through the former map-name stop. The native
name banner appears, dismisses normally and leaves the player free to walk.
See [field map names](docs/FIELD_MAP_NAME.md).

**Memorandom** now keeps command memory cleared after a random pick when memory
is enabled. Ordinary commands still remember their choices normally. Both real
menu routes complete results and field return. See [Memorandom](docs/BATTLE_MEMORANDOM.md).

**Ordinary Dragoon Jump** now uses its original takeoff, airborne charge and
200% landing through commands 22/23, with no MP cost. A separate recorded lab
loadout preserves existing saves. See [Dragoon Jump](docs/BATTLE_DRAGOON_JUMP.md).

**Boost Jump** now runs its original takeoff, airborne charge and 230% landing,
including palettes, impact, shake, rewards and field return. See
[Boost Jump](docs/BATTLE_BOOST_JUMP.md).

**Smash and Piercing Blast** now run their original scripts, including the
175% weapon strike, strength-based direct attack, actor draw order, palettes,
results and field return. See [scripted strikes](docs/BATTLE_SCRIPTED_STRIKES.md).

**Thunder Slash and Gale Crescent** now run their original scripts, including
magic plus weapon damage, wind group damage, actor spin, results and field
return. See [scripted attacks](docs/BATTLE_SCRIPTED_ATTACKS.md).

**Mega Raise** now revives knocked-out allies through its original script,
restores half maximum HP and completes results/field return. See
[Mega Raise](docs/BATTLE_MEGA_RAISE.md).

**Full Cure** now heals and removes ailments together, preserving active
buffs and completing results/field return. See [Full Cure](docs/BATTLE_FULL_CURE.md).

**Support F-Abilities** now heal both battle sides, apply and expire mixed
buffs, remove ailments and dispel enemy buffs through real menu routes. See
[Support F-Abilities](docs/BATTLE_F_ABILITY_SUPPORT.md).

**Offensive F-Abilities** now connects nine retail spells to the existing HP,
Stop and shared/per-target effect owners. Each original stop resumes through
results and field return. See [F-Abilities](docs/BATTLE_BLUE_MAGIC.md).

**Tornado and White Wind** now use native remaining-HP and current-HP
calculations. Real Black/Blue menu input verifies exact HP markers, all-party
healing, items and field return. See [HP-based formulas](docs/BATTLE_HP_FORMULAS.md).

**Drain and Osmose** now transfer HP/MP through their original damage owners.
Real commands verify recovery, donor depletion, empty-resource costs and
results/field return. See [battle drains](docs/BATTLE_DRAIN_MAGIC.md).

**Blink, Reflect and Dispel** now run through original charge, bounce,
timer, palette and selective removal owners. Real casts verify both Blink
charges, reflected Cure, natural Reflect expiry and Dispel before victory
and field return. See [battle utilities](docs/BATTLE_UTILITIES.md).

**Enemy Mini and Frog** now switch original model banks, blink and restore
the monster appearance through real spells/cures. Gradual petrification now
has original progress, expiry, cures, grayscale and icon contracts. See
[enemy forms and petrification](docs/BATTLE_PETRIFICATION.md).

**Confuse and Berserk** now take over party/enemy turns through original
automatic commands, charge time, targeting, cures and natural expiry. The
archived friendly-attack stop also resumes safely. Original overhead icons,
enemy palette behavior and results/field return are verified. See
[automatic battle commands](docs/BATTLE_AUTO_COMMANDS.md).

**Stone, Mini and Frog recovery** now follows real battle input: Mallet,
Maiden's Kiss and Golden Needle restore party forms/turns; Remedy and Esuna
share the same cure owner. Original models, palettes and field return are
verified. See [battle shape scope](docs/BATTLE_SHAPES.md).

**Common battle cures** now include Echo Grass, Eye Drops, Antidote, Sacred
Candle and Remedy for supported ailments. Actual removal controls the cure;
Stone, transformations and other unowned states retain boundaries. See
[battle cure scope](docs/BATTLE_CURE_ITEMS.md).

**Battle recovery items** now run through real item selection, one-time stock
consumption, original effects and battle return. Potions, ethers, Phoenix Down,
Elixir and Megalixir share the native owner. See [battle consumables](docs/BATTLE_CONSUMABLES.md).

**Raise and Arise** now restore a fallen party member's HP, job model and turn
state. The revived Nacht attacks again and completes victory/results and field
return through real menu input. See [battle revival scope](docs/BATTLE_REVIVAL.md).

**Sleep, Paralysis and their cures** now have native recovery and command
cancellation owners. Sleep and Basuna complete through real menu input;
Esuna also clears these owned ailments. See [Sleep/Paralysis scope](docs/BATTLE_SLEEP_PARALYSIS.md).

**Silence, Poison and Esuna** now share bounded native ailment/cure execution.
Poison/Venom, Blind and Silence have basic application/clear owners, enemy
tints and original overhead markers. See [basic battle ailments](docs/BATTLE_BASIC_AILMENTS.md).

**Quake and Comet** now complete their original shared/nested effects and
return. Quake owns native target/background shake and cleanup, followed by
victory/results and field return. See [shared battle spell scope](docs/BATTLE_SHARED_MAGIC.md).

**Bio and Stop** now complete their native battle effects and timed expiry.
Sap, Stop and Doom timer/death owners and Doom countdown drawing have original
engine coverage; Last Resort's scripted route stays guarded. See
[battle control status scope](docs/BATTLE_CONTROL_STATUS.md).

**Regen** now completes its original casting, 32 healing ticks, healing numbers
and expiration. Periodic HP/MP updates have native numeric coverage. See
[Regen and periodic scope](docs/BATTLE_REGEN.md).

**Slow, Haste, Protect and Shell** now complete their native battle casting,
status effects and expiration. Existing battle HUD icons and ATB colors follow
the actual modifiers. See [timed battle spell scope](docs/BATTLE_STATUS_MAGIC.md).

**Holy, Firaga, Blizzaga and Thundaga** now own their original black-background
prelude and complete their per-target effects, damage and return. Five live routes
verify each spell plus all-target Firaga. See [high-tier battle scope](docs/BATTLE_HIGH_TIER_MAGIC.md).

Ten additional **White/Black HP spells** now cast, apply their original effects
and return to battle. Fire/Blizzard target palettes and all-target ordering are
owned; actual party injuries from Fire are repaired by Cura through normal UI
input. Later families stay guarded. See [battle HP spell scope](docs/BATTLE_HP_MAGIC.md).

The battle lab now surveys 211 learned player spells, 111 actual menu entries
and six live input routes. Goblin Punch now casts, damages its target and
returns to battle;561 new original ARM comparisons cover enemy requests and
the plain physical-backed HP family. Later player spell families retain explicit
boundaries. See [battle execution scope](docs/BATTLE_EXECUTION.md).

A separate **Slot 4 debug lab** contains level30 Sol and Nacht with compatible
mastered jobs, learned player abilities/spells and stocked inventory. Slots1–3
stay ordinary saves and are protected from debug overwrites. World Map and two
key records remain catalog-only until their services exist. See [debug party scope](docs/DEBUG_PARTY.md).

Field **Equipment** now supports all five slots, real inventory exchanges,
stat comparisons, Q/E member changes and the original three sort modes (S).
Choose Equipment in the party menu; Enter selects/equips and Esc backs out.
O runs Optimize and R runs Remove All from the slot screen. See [automatic Equipment](docs/FIELD_EQUIPMENT_AUTO.md).

Equipment shops show current job sprites, per-character comparisons and
owned/equipped counts while browsing and choosing a quantity. The ratings
use the retail Attack and Defense rules. The panel moves beside the stock
list when there is enough UI space. See [shop comparison](reports/equipment-shop-comparison-270.md).

With Adaptive UI layout, menu panels use the full game viewport, including
at 16:9, 4:3 and 5:4. Sprites and text keep their proportions as the panels
expand. See [presentation settings](docs/PRESENTATION.md#ui-layout-and-scale).

Field **Magic/Skills** now shows each member's actual commands and spells,
supports party targeting and casting with real MP costs, and returns to the field.
Q/E changes the caster; target selection offers one/all when allowed. Event-driven
spells remain unavailable. See [field Magic scope](docs/FIELD_MAGIC.md).

Field **Items** now shows the actual bag and supports healing, MP recovery,
status cures, revival and party restores with real inventory consumption and
target selection. Empty/unavailable choices remain navigable. Equipment entries
in Items show details; use Equipment for changes. See [field Items scope](docs/FIELD_ITEMS.md).

Stationary jump queues now accept bare, repeated and unterminated commands. The
Castle Lux jump completes, the remaining scene plays, and control returns to the
world map. Old stopped saves verify before resuming. See
[queued actor jumps](docs/QUEUED_ACTOR_JUMPS.md).

Walking Poison now applies its original periodic HP loss and sound against the
real party, preserves Poison/MP and allows continued walking. Old stopped saves
verify and resume. See [walking Poison](docs/WALKING_POISON.md).

Castle Lux's reported actor-coordinate stop now continues through the gate
conversation. The related event/header, coordinate, call-record and image queries
have1200 original ARM comparisons. Actor appearance and animation selection now
support direct parameters and copying from members, party slots or other actors.
Both guard poses change, and the scene continues through Aigis's naming prompt.
See [appearance ownership](docs/FIELD_ACTOR_APPEARANCE.md).
See [field-query scope and replay evidence](docs/FIELD_EVENT_REFERENCES.md).

Change now switches rows and returns to battle. Focus plays its original effect,
restores the palette and completes its turn; original script profiles verify the
three-stack cap. Item -> Equipment now applies actual hand swaps, refreshes stats
and returns to battle. The real starting sword can move to the left hand and
complete its attack. Diana's Cure, Libra and Poisona now support real selection,
targeting, casting, effects and command return; later spells remain guarded.
See [equipment scope](docs/BATTLE_EQUIPMENT.md) and
[battle command dependency inventory](docs/BATTLE_COMMAND_ACTIONS.md).

World-map walking now selects and initializes real random encounters. Static-monster
attack flashes, death/drop cleanup, disappearance, target fallback and poison now
run. All four enemies are defeated; original victory entry now closes menus,
reserves the fanfare and returns survivors home. Victory poses and original reward
preparation and EXP distribution now run, granting8 gil once and12 EXP per survivor.
Original result windows lead back to the field with real HP and Poison preserved.
See [encounter scope and next boundary](docs/RANDOM_ENCOUNTERS.md).

### Early opening and battle verification

Both tested New Game routes complete the first battle, return to Map 300,
heal Sol, join Diana/Glaive, and enter Map 301. Help displays the original How to
Play text. Up/Down or the wheel scrolls Help; Enter/Space continues and Backspace
returns. The story then reaches Map 1, ready for player control at **Tick 7866**
on the Counter route or **Tick 8226** on the established Attack/cancel route.
Arrow keys now walk; Enter/Space interacts. The reported random query now works;
tested walking enters formation4 at8064 and returns to player control at9115 after
EXP/results. Effect variant colours now draw through Diana’s weapon animation.
Battle menus and messages use opaque framed windows. Item opens the real bag
list. The bottom battle panels show actual party HP/maximum HP, MP, turn/casting
gauges, status icons and enemy names/counts; targeting uses the original full
party layout. See [battle panels](docs/BATTLE_HUD.md). Item
supports targeting and Backspace cancellation. Item effects/equipment,
Change and broader field services/menus remain in progress. See [walking scope](docs/PLAYER_WALKING.md).
The stop diagnostic is saved in `build/Release/opening-preview-last-stop.txt`.
Automatic capture also keeps three recent replay checkpoints and five stop
bundles in `build/Release/reports/automatic-stops/`. A bundle includes the last
completed state and attempted input, plus the failed state when replay supports
it. Capture uses a background writer and separate bounded files; user save slots
remain independent. See [capture details](docs/AUTOMATIC_CAPTURE.md).
See the [early subsystem plan](docs/DEVELOPMENT_BATCHES.md) and
[opening preview notes](docs/NARRATION.md).

`NPC Preview.cmd` opens the room501 NPC inspection fixture. Walk with arrows/WASD,
press Space to inspect talk selection, and H to show/hide the NPC. Original
appearance, collision and animation state are connected; dialogue and the real
opening remain separate. See [FIELD_MOTOR.md](docs/FIELD_MOTOR.md).

A [field walking preview](docs/FIELD_WALKING.md) is ready: double-click
**Walk Preview.cmd**, or run `./build/Release/ffseraph_walk.exe ../Android/proper_obb`.
Walk Sol around original room501 with Arrows/WASD. P pauses, R resets, Esc closes.
It uses the existing assets, original sprite animations, directional map collision
and six-tick steps. This separate inspection scene has no active story events,
NPCs, map exits, battles or game menus. The [original field camera](docs/FIELD_CAMERA.md)
now follows Sol using the map's own settings. The [original keyboard control rules](docs/FIELD_CONTROL.md)
handle direction priority, blocked turns and step completion. Desktop key mapping
and timer cadence remain PC choices.

The intended product is a native executable with recovered original game logic
and PC implementations of platform services. It will not execute the Android
binary or use FF5's executable as its host.

## Historical 0.1.93 audio checkpoint

Music now loads on a cancellable background worker. Current playback continues
until replacement PCM is ready; newer requests/stops cancel old work. A 96-MiB
LRU cache counts allocated PCM capacity, with safe voice/in-flight ownership and
low-priority alternate-track prefetch. Voice/gain/status handoff stays on the
caller thread and never ticks gameplay or fade clocks.

F3 opens audio settings: Left/Right chooses Original/Chiptune, +/- changes volume,
M mutes, Enter/F3/Esc returns. Gameplay holds in the panel while music continues
unless already paused/stopped. Soundtrack, volume and mute save atomically in
opening-audio.cfg beside the executable and reload next launch. Snapshot runs
ignore saved preferences and remain silent unless --audio 1 is explicit.

There are 44 Original and 42 Chiptune BGM files. IDs 27/43 fall back to Original;
effects keep normal bank 2. Changed variants restart when ready at the current
gain; reversed pending choices and identical fallback files preserve playback.
The decoder/source/license pins and 512 original ARM fade expectations remain
unchanged. Cold music can start after a short delay; this is full-buffer background
decoding, not Android streaming/mixing parity. Small effects keep their cache.

Release and all **96 CTest targets pass**, zero failures, **142.97 seconds**.
Worker races/cancellation/shutdown, LRU budget including spare allocation,
shared PCM lifetime, exact decoder outputs, saved preferences and real Windows
playback pass. Four actual story corridors (two routes × two soundtracks) agree
with silent gameplay every tick. All 261 retail audio hashes and previous source/
fixture pins match; no original expected output or whole-vector family changes.

The story remains **7852 (Counter) / 8212 (established), Map 1 / generation 12 /
common 267 / block 32 / payload 7882 / opcode 0x3d**, packet
`3d00020b00000004000000040609000000070000000800060022`.
Exact reason: `Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882`.
GetSceneEffectActive stays unsupported. Party [0,6,-1,7,-1,-1,-1,-1], Sol HP
71/MP 21, result/RNG 0x100/230 or 0x200/144, pending view (0 to 1) and original
black visual fade survive. Settings do not execute story frames or bypass stops.

Gameplay remains 0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96; presentation
remains 0.19.0/c0cc6681b255aace4c8695688b418df374d21897. stb_vorbis remains at
1ee679ca2ef753a528db5ba6801e1067b40481b8. FFOracle/FFSmith are untouched.
Registered native 2635/0/1402, field 1033/0/3172 across 18 transports, 350 separate
effects, presentation 200/0/400 and all 150 whole actions pending remain unchanged.

Recommend resuming the reached scene-effect query. Audio streaming or broader
configuration are alternatives. Broader combat/menus, field input, saves, 3D
presentation and later story remain open. Present choices before further
implementation; one verified local commit per milestone, never push.

[Audio controls/scope](docs/AUDIO.md), [validation](reports/audio-options-0.1.93.md),
[input/artifact pins](reports/audio-options-fixtures.json),
[GitHub Desktop description](reports/commit-0.1.93.txt).

## Build and verify

For a playable Windows package, use [build-launcher.ps1](build-launcher.ps1).
For direct testing with extracted assets, the developer previews
[Opening Preview.cmd](Opening%20Preview.cmd) and
[Opening Preview - Mobile.cmd](Opening%20Preview%20-%20Mobile.cmd) use
`../Android/proper_obb` and `../Android/proper_obb_mobile`, respectively.
The build below also runs the developer test suite.

CTest labels provide focused runs. `contract` selects tests without direct
retail-asset arguments. `retail` selects tests that use extracted game data.
`replay` and `frontend` identify the replay and Windows presentation paths.
Some contracts use generated FFOracle vectors.

```powershell
ctest --test-dir build -C Release -L '^contract$' --output-on-failure
ctest --test-dir build -C Release -L '^frontend$' --output-on-failure
```

Set the CMake paths `SERAPH_ANDROID_ASSETS` and `SERAPH_MOBILE_ASSETS` to
override the sibling asset directories. CMake reports unavailable roots and
disables the registered tests that use them. Use `SERAPH_ORACLE_TESTS=OFF`
when configuring without the FFOracle vector inputs.

See the [current battle observation](reports/capability-observation-266.md)
for the census command and the next capability priorities.

From this directory in PowerShell 7, with Visual Studio 2022 C++ tools and CMake:

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_walk.exe ../Android/proper_obb
./build/Release/ffseraph_preview.exe ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-initial-state
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-start-data
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-field-map 0
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-effect 7 72 1
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start ../Android/raw_obb
./build/Release/ffseraph.exe ../Android/proper_obb 150
./build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture
./build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture --enemy-hp 12 --run-end-sequence
```

The walking preview accepts `--map GROUP:PACK:ID` and an optional
`--spawn X,Y` in zero-based tile coordinates. Without these options it opens
the original map 501 fixture. The NPC inspection uses the default map and
spawn. For the isolated stair comparison, open `MC17 Stair Preview.cmd` and
choose map 606 or 2416, then choose the Android sheet, FFOracle Mobile port,
or stair candidate. The launcher uses the dedicated `build/mc17-walk` build and
the staged assets under `../Android/proper_obb_mc17_preview`.

Open `Map Explorer.cmd` to search by map ID or by an exact `GROUP:PACK:ID`
record. Choose artwork, then double-click a map to open an event-free preview.
Arrows or WASD pan the camera through the tile layout, R resets it, and Esc
closes that map. The picker stays open for side-by-side comparisons. It uses
PowerShell 7 and the same dedicated walking build. From this directory, rebuild
the preview with the local CMake and Visual Studio 2022 tools.

```powershell
cmake -S . -B build/mc17-walk -G "Visual Studio 17 2022" -A x64
cmake --build build/mc17-walk --config Release --target ffseraph_walk
```

The explorer displays tile layers with a shared free camera. Story scripts,
actors, encounters, and background or palette effects are inactive.

Conformance tests use a Python3 interpreter to import unchanged sibling-repository
fixtures. If needed, configure it once with `./build.ps1 -OraclePython 'C:/path/to/python.exe'`.
Normal native executables do not use Python. The field trace intentionally exits2
at the pending narration service. Its optional final argument chooses the image
directory; data files still come from the first directory. Existing assets can
stay where they are. Raw images preserve original logical size/filter metadata;
converted PNGs lack that metadata and leave it unknown.

The first probe stops before actor lookup (exit 2). The second completes only the
script frame (exit 0). The last uses an explicit damaged-enemy fixture and reaches
the cleanup boundary (exit 5). The isolated end driver assumes no other queued
actions and an initially idle fade. It is not the complete battle scheduler.

`--inspect-start-data` prints 21 original starting character records, including
equipped ability slots, learned lists and pre-equipment base stats, and exits 0.
It needs existing `chara_set.dat` and `boot_data.dat` in the asset directory. It does not initialize
the active party. See [starting party research](docs/STARTING_PARTY.md).
See [player base statistics](docs/PLAYER_STATS.md) for the calculation's scope.
The additional `direct_item_probe` applies only direct attribute bonuses to that
base snapshot. See [equipment research](docs/EQUIPMENT.md); passive and other
equipment effects are still absent, so this is not final combat initialization.
The [passive reconstruction](docs/PASSIVES.md) is independently tested; actual
equipped-slot snapshots and stat-probe integration remain pending. The new
[knowledge and innate-ability probes](docs/MAGIC_KNOWLEDGE.md) assume empty shared
knowledge and do not represent actual prologue progression. The
[ability-slot probe](docs/ABILITY_SLOTS.md) uses the job's original base capacity.

Exit 1 = invalid input, 2 = unsupported, 3 = unserviced wait, 4 = phase transition
requested, 5 = cleanup boundary. Without `--run-end-sequence`, the 12-HP scenario
stops at the phase request (exit 4). The instruction budget is 1,000; the end
driver is bounded to 100 updates. Update counts are not claimed to be milliseconds.

The build script normalizes duplicate environment variable casing in child
processes because this environment supplies both `Path` and `PATH`, which
otherwise breaks MSBuild. It does not change machine settings.

For another compiler/platform: standard CMake configure/build and CTest should
work, but only the Windows x64 Release build has been verified.

## Project boundaries

The [integrated initial-state probe](docs/INITIAL_STATE.md) processes all 21
characters with explicit zero-mastery/empty-shared-state assumptions. Twenty
produce partial numeric results; character 13 stops at an unreconstructed eighth
passive-stat target (exit 2). These are not final combat stats or the actual party.

- FFOracle documents original behavior and provides executable models and
  ARM/JVM evidence. FFSeraph consumes those contracts in the native runtime.
- Toolkit parsers, annotations, and extracted assets remain useful evidence.
- FFSmith remains intact as a separate implementation and visual reference.
- FFSeraph may implement recovered original resource loaders directly. Its
  fidelity goal does not inherit FFSmith's baked-bundle-only restriction.
- PC input/window/audio/filesystem services will be implemented natively.
- Unsupported logic must remain explicit. A successful build is not proof of
  original-game equivalence.
- External game assets and original decompilation exports stay in their existing
  locations. This folder contains reconstructed source, tests, and project notes.

Start with [the reconstruction ledger](docs/BATTLE_SCRIPT.md),
[the next-session handoff](HANDOFF.md), and [the roadmap](docs/ROADMAP.md).
Saved test output is in `reports/`.

See [actor parameters and binary evidence](docs/ACTOR_PARAMETERS.md) for the new
findings. `tools/audit_binary.py` independently verifies binary identity,
instruction signatures and the Toolkit monster decode; it requires Python and
the installed NDK LLVM tools, not for building or running the native executable.
