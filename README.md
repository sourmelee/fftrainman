# FFTrainman v0.0.41

[Portable player builds and controls](docs/trainman/PORTS.md) covers macOS, handhelds, consoles and Android.
During name entry, press End or Shift+Enter for OK, then Up and Enter to confirm Yes.

Independent preservation engine for Final Fantasy Legends Mobile (DoJa).
It reads your own recovered JAR and scratchpads natively and offers a walkable field
prototype with a title screen, native saves and a native port of the Mobile field engine. New Game runs Chapter 1's own scripts to free play on the 3D world map; Chapters 3, 4 and 5 start from the clear save of an earlier chapter, as in the original; battles play to their end with Fight, spells and items, including victory, treasure and level-ups; the chapter's own music and sound effects play; the original's menus, shops and name entry run natively. Verification is scoped per contract.

**Continuing development? Start with [HANDOFF.md](HANDOFF.md).** Changes: [CHANGELOG.md](CHANGELOG.md).

## Optional reviewed field references

`fftrainman_field` and `fftrainman_game` accept `--field-references DIR` with
`--sp`. Point it to FFOracle's local `local/recreation/remaster/trainman`
directory only after reviewing and explicitly linking a reference. Leave the
option out for native play. Remove a link to withdraw it.

Only a missing character pack entry can use an external PNG. The original
scratchpad, palettes, animation records, saves and conversion recipes stay
unchanged. Known and unsupported native entries keep priority. The console
identifies each external link used. These are unverified visual alternatives.
Scene export is disabled with the option. See [the contract](HANDOFF.md#reviewed-field-reference-contract).

## Play the prototype

Ready-made Windows and Linux builds: [Releases](https://github.com/sourmelee/fftrainman/releases)
(bring your own chapter `.sp` files and `Final_Fantasy_Legends.jar`; see `README-RELEASE.txt` in the
package). **The nine lost chapters** can be rebuilt from your own Android `main.obb` and the known `.sp` dumps:
Title > Story select > Rebuild the lost chapters ([how](docs/trainman/LOST_CHAPTERS.md)).
**In English**: the same window makes a language pack from your Android version ([how](docs/trainman/ENGLISH.md)). To build it yourself: [BUILDING.md](BUILDING.md).

On the prepared Windows checkout (built with SDL2, see [BUILD.md](docs/trainman/BUILD.md)):

- `Run FFTrainman.cmd` shows the logos (Enter skips them) and opens the original title screen (press any key for the menu): New Game (runs Chapter 1 natively, including
  the 3D airship and world map, name entry and a debug continue past the first battle), Load
  Game, Story select (every chapter in the folders), Options and the Prototype Map. Saves live in `saves\` (saves older than 0.0.10 are refused).
  See [title and saves](docs/trainman/TITLE_AND_SAVES.md).
- `Run FFTrainman Chapter 1.cmd` builds Lux Village from `..\Mobile\Scratchpads\Chapter1.sp`
  in C++ at startup. Villagers whose scripts fit the supported opcodes speak, with
  party names resolved.
- `Run FFTrainman Field.cmd` opens the older offline-prepared Chapter3 forest scene with
  the read-only field menu.

Arrow keys/WASD move; Enter/Z confirm and talk; X or Backspace is the phone's right soft key (the
menu, cancel); C the left soft key (volume, save points, sorting); Q and E the phone's 1 and 3
(previous / next member, page); P the phone's 0 (the pause of a battle); Esc or Tab opens FFTrainman's pause menu; F11 full screen; F10 closes. Details and limits: [field prototype](docs/trainman/FIELD_PROTOTYPE.md),
[field menu](docs/trainman/MENU.md), [field events](docs/trainman/FIELD_EVENTS.md).

## What exists

| Area | State | Evidence |
| --- | --- | --- |
| Containers | JAR/JAM/SP inspection with bounded ZIP/DEFLATE | M-ASSET, [IMPORTER.md](docs/trainman/IMPORTER.md) |
| Asset decoding | Maps, chip attributes, tilesets, `ic`/GIF/BMP pictures, field animations, character sets, field/system text, CP932, tags — native C++ | M-ASSET, zero mismatches against FFOracle on all six dumps, [NATIVE_ASSETS.md](docs/trainman/NATIVE_ASSETS.md) |
| Field | Native scene from any 2D map; provisional collision; 8 event opcodes | M-ASSET scene; 7 opcodes M-VERIFIED in narrow scope |
| Menus and shops | The original's main menu, jobs, abilities, items, magic, equipment, status, formation, options, help, shops, party chooser and name entry, in the game | M-VERIFIED frame by frame against the jar, [MOBILE_MENU.md](docs/trainman/MOBILE_MENU.md) |
| Playthroughs | `trainman_story_probe`: an explorer plays Chapters 1, 3, 4 and 5 natively to their ends, each from the clear save of the one before, every battle fought by the battle port | Ten exploration orders of each reach the end (128.2 million frames, 186,768 battles); shows that nothing stops, not frame equality, [STORY_PROBE.md](docs/trainman/STORY_PROBE.md) |
| Older field menu (`fftrainman_field`) | Read-only party, items, equipment, status, config (Chapter3 snapshot) | Values read by original routines; UI is ENHANCEMENT |
| RNG | DoJa Rand | M-VERIFIED, [RNG_VERIFICATION.md](docs/trainman/RNG_VERIFICATION.md) |
| Audio | The chapter's own snd.dat in the game: the jar's sound class (requests, volumes, fades) and a streaming MFi player with seamless loops; title, field scripts and battles; volume option. Timbre: two-operator FM per GM family (an approximation) | Battle sound calls M-VERIFIED (319 jar events); MFi layout M-ASSET; timbre unverified, [AUDIO.md](docs/trainman/AUDIO.md) |
| Party state | Members, jobs, equipment, abilities and New Game from the chapter's own data | New Game M-VERIFIED against the original jar, [PARTY_STATE.md](docs/trainman/PARTY_STATE.md) |
| Mobile field runtime | The jar's frame loop and event VM with every opcode the six dumps use: map changes, charas and collision, messages, choices, effects, fades, shake, far backdrops, 3D view with the minimap, party | M-VERIFIED on all 163 Chapter 1 maps and on every map of Chapters 3, 4 and 5 (126, 115, 104), [MOBILE_FIELD_RUNTIME.md](docs/trainman/MOBILE_FIELD_RUNTIME.md), [LATER_CHAPTERS.md](docs/trainman/LATER_CHAPTERS.md) |
| Original save slots, chapter to chapter | The 4,450-byte slot read and written; a chapter started from another chapter's clear save, with the recommended level; in the game: New Game in Chapters 3-5 from a clear save, Load Game from the dump's own slots | M-VERIFIED (612 cases against the jar, byte for byte); the lists are ENHANCEMENT, [MOBILE_SAVES.md](docs/trainman/MOBILE_SAVES.md) |
| Logos, title, New Game, saves, options | The jar's logos and title, its soft key labels under the picture, Chapter 1 to the world map, native save slots (v4, with the original slot image inside), name entry, options; the jar's screen change (bars, fades) between title and game | Logos, title picture, screen change and labels M-VERIFIED; save format and options ENHANCEMENT, [TITLE_AND_SAVES.md](docs/trainman/TITLE_AND_SAVES.md) |
| Battles (layers 1-3d) | Start, setup and screen; battle-script VM and ATB; monsters' attacks and magic, damage, palettes; the command window, targets, party Fight, spells, items, abilities and hand changes; status effects; scripted presentation (palettes, fades, effects, shakes, transforms, moves) and the bottom message; guests joining; victory, treasure, level-ups, defeat and escape | M-VERIFIED on Chapter 1 and on battles of Chapters 3, 4, 5 and the Gladiator Hall, [BATTLE.md](docs/trainman/BATTLE.md) |
| Palettes | class_2 fades, blends and transforms; field palette ops 0x27..0x29 on live picture slots | 400/400 jar vectors; field intro M-VERIFIED, [PALETTE.md](docs/trainman/PALETTE.md) |
| Effect engine | Battle effects and the title logo (`btlefc.dat`, `btlanm.dat`) | Title M-VERIFIED, effect frames M-ASSET, [EFFECTS.md](docs/trainman/EFFECTS.md) |

## Ground rules

Portable C++17, Windows first, SDL2 behind a hardware-independent renderer. Japanese
and original episodic behavior are defaults; [English](docs/trainman/ENGLISH.md) is an option.
Android restoration is opt-in. The latest recoverable DoJa release of each chapter is
canonical, with documented earlier differences preserved. Retail files, prepared
bundles and captured screens stay local and must never be committed.

FFSeraph ancestry is pinned to `1bd8a167f6db156dbc6bfe638437e4542802e084`.
FFOracle research is pinned to `ead8b2c51698c78e43f06dcc869d0515239a8cd4` in
`sourmelee/FFOracle` (moved from `b913dbef` in 0.0.2; the Mobile models
differ only in documentation). Evidence records keep the revision they ran against.
Neither upstream repository is modified.

See the [charter](docs/trainman/CHARTER.md), [roadmap](docs/trainman/ROADMAP.md),
[provenance rules](docs/trainman/PROVENANCE.md), [original JVM oracle design](docs/trainman/ORACLE.md)
and [recovery inventory](docs/trainman/MOBILE_INVENTORY.md). Inherited FFSeraph
material is reference only: [baseline README](docs/FFSERAPH_BASELINE_README.md),
[handoff](docs/FFSERAPH_BASELINE_HANDOFF.md), [current notes](docs/FFSERAPH_BASELINE_CURRENT.md),
[changelog](docs/FFSERAPH_BASELINE_CHANGELOG.md). Historical launchers, reports and
Android tests describe FFSeraph, not Mobile behavior.

## License and disclaimer

Original code is licensed under [GPL-3.0-or-later](LICENSE). This independent project is unaffiliated with Square Enix. The license excludes game content and separately licensed components. See [credits, third-party terms and usage notes](NOTICE.md).
