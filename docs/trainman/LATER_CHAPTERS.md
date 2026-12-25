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

## Rebuilt chapters

Audit snapshot: 2026-12-25, FFOracle `46ca2e4`. No dump exists of Dragoon, Memorist, Dancer, Paladin, Ninja,
Dusk, both parts of the Finale and the Ending. FFOracle rebuilds them from the Android version as `.sp` files
(`tools/bridge.py build lost`). They are **new work after Android's data**, not recovered originals: equality with
the jar below means that both programs do the same with the same file, not that the lost chapter was like it.
The files stay local. Ways between chapters: [OPEN_WORLD.md](OPEN_WORLD.md).

### Played through

`trainman_story_probe`, each chapter started from the clear save of the one before, members raised, several
exploration orders. No field error, no battle error, no dead end.

| Chapter | Orders | Maps seen, of | Battles, fewest to most | Ends at |
|---|---|---|---|---|
| Dragoon | 4 | 67 to 73 of 92 | 273 to 377 | the chapter's end, all four |
| Memorist | 4 | 78 to 79 of 128 | 544 to 1,713 | the chapter's end, all four |
| Dancer | 4 | 95 to 98 of 128 | 1,249 to 2,400 | the chapter's end, all four |
| Paladin | 4 | 91 to 95 of 130 | 269 to 496 | the chapter's end, all four |
| Ninja | 4 | 80 of 118 | 1,164 to 7,651 | the chapter's end, all four |
| Dusk | 4 | 122 to 125 of 137 | 618 to 833 | the chapter's end, all four |
| Finale 1 | 4 | 119 to 120, with rooms of other chapters | 6,641 to 16,465 | the way to Finale 2, all four; see below |
| Finale 2 | 4 | 113 of 116 | 915 to 1,277 | the chapter's end, all four; one optional monster (formation 19, map 812) sentences the whole party to death and wins against an explorer that does not defend itself |
| Ending | 4 | 29 of 65 | 0 | the chapter's end, all four |

Finale 1 opens the world: 147 doors lead into other chapters. The four runs kept most of them closed (`--only`), which is what a player with
few chapter files meets; a passage that is closed can then cut off a part of the world, so orders 1 and 3 needed other doors than 0 and 2.
With **every** door open, one run went through 585 maps of eleven chapters in 58.7 million frames, 86,081 battles, without an error, a dead end or a lost battle.
It got as far as map 2504, a few rooms before the end, and then kept roaming until its time without news was up: that end was not reached with all doors open.
Two earlier runs of this kind had found closed rooms behind doors of Chapter 1 (maps 450 and 901), which the builder now places right.

The maps not seen are mostly rooms of earlier or later parts of the story that Android's file holds as well, and
maps that only one of several ways enters.

### Against the original program

Method as for the dumps above: the jar gets the rebuilt file and a clear save, visits **every map** for 180 frames
each with a wandering key script, and the native field does the same. HIGH (M-VERIFIED for the engine).

| Chapter | Updates compared | Fields differing | Battles run in the jar | Exceptions |
| --- | --- | --- | --- | --- |
| Dragoon | 16,243 | 0 | 130 | 0 |
| Memorist | 22,716 | 0 | 199 | 0 |
| Dancer | 22,533 | 0 | 141 | 0 |
| Paladin | 23,073 | 0 | 141 | 0 |
| Ninja | 20,911 | 0 | 130 | 0 |
| Dusk | 24,152 | 0 | 119 | 0 |
| Finale 1 | 18,404 | 0 | 138 | 0 |
| Finale 2 | 20,205 | 0 | 97 | 0 |
| Ending | 11,196 | 0 | none in the file | |

Battles: every formation, fought to its end in the original program with members kept alive, 1,095 in all.
Pixels: 46 battles of the eight chapters (the ones with the most effects) without a player, 700 to 1,500 frames, and 15 with a pressing player
against weakened monsters, to their end or 1,300 to 1,500 frames, among them the last boss with its changes of form: every field, pixel (outside text), HUD row and sound equal.

Limits: the first tours let maps start their events, so a map is seen in the state its flags give, not in each
state the story can bring. Members that a story battle asks for were put into the party. The oracle draws no 3D.
Two battles fought in one run of the program after one was broken off by the harness can stop it when a monster
changes its picture; that does not happen after a battle that ended.

What stopped the original program and was mended in FFOracle's builder (Android passes over all of it): a missing
map effect, a 32nd figure, commands for a figure the map does not have, a third party or bag, a door that opens a
picture it lacks, the confirm key in a flight over a world map without ships, names in angle brackets in battle
texts, a monster that changes its picture while it still fades, and the wait for a battle message that is to stay.

What was wrong in FFTrainman and is fixed: [CHANGELOG](../../CHANGELOG.md), 0.0.36 and 0.0.37.

## Open

- 3D pixels, as for Chapter 1.
- The server functions (story change, purchase, the Gladiator Hall's rankings) have no counterpart;
  the native field answers them as refused.
- ChapterOnline behaves as Chapter 1 and was not toured on its own.
