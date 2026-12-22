# First native field menu — 2026-12-02

The field prototype now has a native menu with the original Mobile ten-command order
and recovered label positions. It shows the five members from the supplied Chapter3
save slot 0, including their HP, MP, level and job, and offers inventory browsing,
item descriptions, equipment inspection, two status overview pages and working
display settings. The prepared snapshot has 49 inventory entries and 60 referenced
item records. Game data remains read-only.

## Use the prepared build

Double-click `Run FFTrainman Field.cmd`. From an idle field, Tab, X or Esc opens the
menu. Opening is blocked during movement or an active field message/event. The field
and its event runner pause while the menu is open.

| Input | Action |
| --- | --- |
| Up/Down or W/S | Select a command, party member, item or setting |
| Enter/Z/Space | Open a view, confirm a party member, or change a setting |
| Esc/Backspace/X/Tab | Return one level; close from the main menu |
| Left/Right or A/D in inventory | Move by nine items |
| Left/Right in item details | Previous/next item |
| Left/Right in equipment | Previous/next member; Up/Down selects a slot |
| Left/Right or Enter in status | Switch overview/equipment pages; Up/Down changes member |
| Left/Right or Enter in Config | Change the selected setting |
| F11 | Toggle fullscreen |
| F10 | Close the application |

Items, Equipment and Status are read-only views. Equipment and Status first ask
which party member to inspect. Config changes Japanese/English menu labels, 2x/3x/4x
window size, field-help visibility and fullscreen. These preferences last for the
running session; changing window scale returns to windowed mode. Names, item
descriptions, field messages and the field-help panel remain Japanese.

Job changes, abilities, magic, formation, suspend and save are grey and unavailable.
Item consumption, equipment modification, character progression and game saves are
not connected. The recovered save slot is a reference snapshot for these views,
not an imported playable chapter. Native field position/event flags remain the
separate prototype state. The clock shows elapsed prototype-session hours/minutes.

## Reproduce the local data

Use the clean FFOracle checkout at the agreed pin, with Python/Pillow and a JDK
available. From the FFTrainman root:

```powershell
python -B tools/trainman/prepare_menu.py --oracle ../FFOracle --mobile ../Mobile --slot 0 --map 102
python -B tools/trainman/prepare_field.py --oracle ../FFOracle --scratchpad ../Mobile/Scratchpads/Chapter3.sp --map 102
cmake --build build-field --config Release
ctest --test-dir build-field -C Release --output-on-failure
& '.\Run FFTrainman Field.cmd'
```

Both preparers require the exact clean FFOracle revision named by `PIN` in
`tools/trainman/mobile_oracle_smoke.py` (`ead8b2c51698c78e43f06dcc869d0515239a8cd4`
since 0.0.2; this snapshot was prepared at `b913dbefd22cb44987d5195b772adb431a9007ab`,
whose Mobile models differ only in documentation). A separate pinned local checkout works
when the active research checkout has edits. This build used an ignored local copy
at `local/oracle-b913dbefd22c` for the final menu preparation, preserving concurrent
changes in the active FFOracle and FFSeraph checkouts. Substitute that path for
`../FFOracle` in the preparation commands when appropriate.

The menu helper boots the original Mobile JAR for 40 virtual frames in the pinned
DoJa stub harness, then loads the requested save slot into memory. It reads the
party, active bag's counts/order, equipment, calculated stats and gil. It rejects
an invalid save instead of making up fallback statistics. Source JAR/scratchpad
and decompile checksums are checked before/after. JVM compilation, reference JSON,
the bitmap font and the `menu.ftm` bundle all stay under ignored `local/` paths.
Playing the prepared scene requires only the native executable, SDL2.dll and local
scene/menu bundles; Python, Java and FFOracle are preparation dependencies only.

## Evidence and limits

- **M-ASSET:** command labels and positions come from the JAR system strings and
  boot-data layout records 77–86. Character art, item names/descriptions and job
  names come from recovered Mobile resources. Party values are read from the
  original routines after loading the supplied save slot.
- **ENHANCEMENT:** the native navigation/controller, triangle pointer, blue window
  rendering, bitmap-font atlas, initial Items selection, read-only viewers, Config
  choices and desktop controls are prototype implementation choices. Sprite art
  uses the members' default recovered graphics; job-specific menu posing is pending.
- **UNKNOWN:** native menu fidelity against original menu execution. Reading original
  values is not a native/original behavioral comparison. No menu routine is promoted
  to M-VERIFIED by this work. The original full-screen layout, input repeat timing,
  selection rules, original status pagination and save/config persistence still need
  separate contracts. Only Windows x64 was built here.

There are no Android menu resources or audio fallback in this path. Menu navigation
draws no RNG and cannot mutate party/inventory data or retail saves. Exact hashes,
counts, checks and limitations are in [the evidence record](contracts/doja-menu-v1.json).

## Validation and format

All 11 CTest groups pass, including native controller and UTF-8/bundle validation
contracts. SDL integration tests exercise disabled choices, member selection,
inventory paging/details, equipment navigation, status paging, field pause/resume,
dialogue protection, language/help changes, actual window resizing, fullscreen
switching and damaged-data rejection. Captures of the real local menu screens were
visually inspected. Manual keyboard confirmation remains pending after the previous
desktop-tool timeout; replay and keyboard use the same menu input handler.

`FTMENU01` is a local payload format with CRC32 corruption detection (not
authentication), an 8 MiB file limit, at most five members, 640 item/inventory
entries, 4,096 glyphs, one MiB of UTF-8 strings and 1.1 million pixels. The loader
rejects invalid UTF-8, duplicate IDs, missing item references, duplicate glyphs,
unexpected atlas sizes, missing fallback glyphs and trailing bytes. The data
contains no executable commands. Runtime state and rendering are portable C++17;
SDL2 is confined to the desktop view. The default headless build needs neither
SDL2 nor retail data and still builds the controller tests.

Never commit or publish `menu.ftm`, `menu-reference.json`, screenshots, font atlases,
or game/slot payloads. The repository holds only implementation, synthetic fixtures
and sanitized metadata.
