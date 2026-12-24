# The original save slots and the way from chapter to chapter

Audit snapshot: 2026-12-24, FFTrainman 0.0.33. Code: `foundation/include/trainman/mobile_saves.hpp`,
`foundation/src/mobile_saves.cpp` (namespace `trainman::msave`), used by `mfield::Field`
(`slot_state`, `continue_slot`, `start_from`) and `fftrainman_game`. Research source: FFOracle's
Mobile save format and model at the pin, and the jar's `class_20` / `class_10`.

M-VERIFIED = compared with the original jar under FFOracle's JVM oracle.

## The slot

A chapter's scratchpad holds two slots of 4,450 bytes, at 128 and 4,578 (after the dump's 64-byte
header). Byte 0 is the marker 13, the last byte the sum of all others. FFTrainman **reads** the slots
of a `.sp` file and never writes them.

| Part | Routine | Here |
| --- | --- | --- |
| Slot image to state | `class_20.method_1091`, `class_10.method_185` | `load` |
| State to slot image | `method_1093` (clears bit 0 of the flag word, marks the chapter as played), `method_1090`, `class_10.method_183` | `save` |
| The slot list's view | `method_1095` | `preview` |
| Whether a save can start a chapter | `method_1081` | `can_inherit` |
| A chapter started from a save | `method_1099`, `class_10.method_184` | `inherit` |
| The recommended level | state 122 of `method_1082` | `offers_level`, `raise_level` |

What a slot does not keep: flag bank 0 and variable banks 0 and 2 (the map's own), NPC places, the
cursor memory. Continuing a slot enters its map with load mode 1 (`class_10.method_177`); only the
suspend record uses mode 2 and trigger 31.

Two things differ from the research decompile and follow the jar: after a member's learned abilities
are read, the innate ability slots are rebuilt (`method_908` without reset); a job number may lie
above the twenty jobs a player can take (guests: 21, 23, 24), and then has no level or points.

## From chapter to chapter

The chapter record (boot section 0) says what a chapter asks for: `flags & 6` = New Game wants a
save; `v942[0] - 1` = the chapter it names; `v944` = the chapters of which one must be cleared;
`v961` = without all of these cleared, the player is offered the recommended level `v947`;
`v945` = which members are taken over; `v942[3..]` = which side goes where. A **clear save** is one
whose chapter is marked in the cleared mask (`field_990`, event flag bank 5), which the chapter's own
last script sets before it asks for the save.

Taken over: the members asked for (level, job, equipment, abilities, spells), bags, gil, learned
magic and abilities of the sides, unlocked jobs, options, event bank 4, the played and cleared masks.

Of the dumps, Chapters 3, 4 and 5 ask for a clear save (of the Prologue or a later chapter); the
Prologue, Online and the Gladiator Hall do not.

### In `fftrainman_game`

- **New Game** in a chapter that asks for a save opens a list: FFTrainman's own save files and the
  slots of every `.sp` file beside the open one that hold a fitting clear save, then "start without a
  save" (ENHANCEMENT; the original never starts these chapters cold). When a chapter in between was
  not cleared the recommended level is offered, as in the original.
- **Load Game** also lists the open dump's own two slots and continues them. A clear save of another
  chapter that fits starts this chapter.
- FFTrainman's save file (`ftsave` v4) holds the slot image of the moment beside its own state. Saves
  made where the original saves (save points, the menu's save row, the chapter's end) load through
  the image, as the original loads its slot; saves from the pause menu and the suspend row keep the
  whole state and load as the suspend record does. v3 files are still read, and can start a later
  chapter when their chapter's `.sp` lies beside the open one.

The lists, their wording and FFTrainman's file are ENHANCEMENT; the original's server transfer of
saves, its slot screens and its dialogs (sysmes 416..437) are not ported.

## Evidence

`tools/trainman/verify_saves.py` ([record](contracts/trainman-mobile-saves-v1.json)): the jar's own
load, carry-over, level raise and write against `trainman_party_probe`, on the slots of the dumps and
on random slots made from them: **612 cases, no difference** — every field of the twenty members, the
party statics, both bags and their order, the event banks, place, timer, and the written image byte
for byte. Chapters 1, 3, 4, 5 and the Gladiator Hall. M-VERIFIED.

```
python -B tools/trainman/verify_saves.py --oracle ../FFOracle --game ../Mobile --native <build>/trainman_party_probe --out local/saves --fuzz 40
```

The field after a load: `verify_field.py --slot N` and `--inherit CHAPTER:SLOT [--raise]`
([LATER_CHAPTERS.md](LATER_CHAPTERS.md)). Synthetic contracts: `trainman_mobile_saves_contracts`.
