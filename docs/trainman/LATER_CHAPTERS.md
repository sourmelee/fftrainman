# Chapters 3, 4 and 5 and the Gladiator Hall

Audit snapshot: 2026-12-24, FFTrainman 0.0.33. Until 0.0.32 only Chapter 1 had been compared and
played through. This page says what is known about the other supplied dumps. Records:
[later chapters](contracts/trainman-later-chapters-v1.json), [saves](contracts/trainman-mobile-saves-v1.json).

## Frame by frame against the jar (M-VERIFIED)

`verify_field.py --chapter CHAPTER --slot 0 --keys walk --tour ...`: the jar continues the dump's own
save and is then sent through the chapter's maps, one every 120 frames, with a wandering key script;
the native field does the same.

| Chapter | Maps in the dump | Maps entered | Updates compared | Fields differing |
| --- | --- | --- | --- | --- |
| 3 | 126 | 126 | 15,798 | 0 |
| 4 | 115 | 115 | 16,646 | 0 |
| 5 | 104 | 104 | 16,886 | 0 |

Compared on each update: charas, camera, events and their call stacks, variables and flags, messages,
choices, effects, fades, party, bag, RNG draws. The oracle draws no 3D, so the 3D world maps are
compared in state, not in pixels.

Starts: six dump slots continued (400 frames each) and seven chapter starts from another chapter's
save (2,400 updates each, with and without the level raise): no difference.

Battles (`verify_battle.py --chapter CHAPTER:SLOT --formation N`): every VM field on every frame, the
screen outside text and the sound calls equal.

| Battle | Frames | What it covers |
| --- | --- | --- |
| Chapter 3, formation 31 | 482, to its end | a won battle |
| Chapter 4, formation 53 | 700 | |
| Chapter 5, formation 37 | 962, to its end | a boss that revives itself; the clock and weather icons of lasting states; a guest's job above the twenty |
| Chapter 5, formation 40 | 2,400 and 3,000 | confusion put on a member whose command window is open; **a guest joins** (script op 61) and acts |
| Gladiator Hall, formation 18 | 700 | level 99 party |

The Gladiator Hall's field was compared for 268 updates: map 200 then asks for the server
(field mode 327681), which the oracle does not have.

## Played through

`trainman_story_probe` ([STORY_PROBE.md](STORY_PROBE.md)) reaches the end of Chapters 1, 3, 4 and 5,
each started from the clear save the run before it wrote. The clear marks add up as they should:
1, 9, 25, 57 (chapters 0, 3, 4, 5). Not every exploration order gets there; the table is in
STORY_PROBE.md.

## What the comparison found (all fixed in 0.0.33)

- **A map whose first script leaves at once.** The next load then follows in the same mode, and the
  jar does not run the block that clears pictures, message, choice, effects and camera; the native
  field always did. Seen on Chapter 4's map 709 to 705.
- **"Which ways are open" asked for another layer** (expression target 6, group 4): the layer and
  neighbour the script asks about were ignored. The airship flew on where
  the original stops it (Chapter 3, map 1).
- **A random turn in a walking command** draws from the game's Random twice, once when it is checked.
- **The star of the boss transition** (type 2) is drawn with the game's Random: 72 draws per frame.
  The battle after it therefore began from another state.
- **Confusion on a member who has already chosen** (or is choosing): the automatic command is given at
  once. The port asked after it had already taken the turn back.
- **Field operations** 0x0b (give a job), 0x0c (a member's five commands), 0x1a (a member's field
  picture), 0x40 (jump to one of several places in the script, by chance), 0x6f (the two sides' bags become one), and
  0x18 with an empty slot; eight more do nothing in the jar and are now passed over.
- **Icons of raised elements** beyond the third use other records.

## Rebuilt chapters (0.0.35)

No dump exists of Dragoon, Memorist, Dancer, Paladin, Ninja, Dusk, both parts of the Finale and the Ending.
FFOracle rebuilds them from the Android version as `.sp` files (`tools/bridge.py build lost`); pictures that no
phone file or approved drawing has are placeholders. FFTrainman plays them like a dump; the files stay local.
`trainman_story_probe`, started from Chapter 1's clear save with raised members, reached:

| Chapter | Maps seen | Battles | Ends at |
|---|---|---|---|
| Dragoon | 69 of 92 | 198 | **the chapter's end** |
| Memorist | 78 of 128 | 495 | **the chapter's end** |
| Dancer | 30 of 128 | 196 | map 350: the explorer does not find the next step |
| Paladin | 93 of 130 | 300 | **the chapter's end** |
| Ninja | 68 of 118 | | maps 721 to 725, a dungeon with switches |
| Dusk | 16 of 137 | | maps 300 to 308, the next step is not found |
| Finale 1 | 37 of 106 | | stopped by time |
| Finale 2 | 86 of 116 | 377 | a dead end on map 1621 |
| Ending | 29 of 65 | 0 | **the chapter's end** |

No run stops with an engine or battle error. Whether the open ones are gaps of the explorer or of the conversion
is not known.

A phone shows at most 31 figures on a map besides the player; the builder leaves out figures without a script
where Android has more.

## Open

- 3D pixels, as for Chapter 1.
- The server functions (story change, purchase, the Gladiator Hall's rankings) have no counterpart;
  the native field answers them as refused.
- ChapterOnline behaves as Chapter 1 and was not toured on its own.
