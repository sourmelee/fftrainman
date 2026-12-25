# Battle port (class_16)

Audit snapshot: 2026-12-22, FFTrainman 0.0.25. Status: **in progress** (full port chosen).
Battles in the game play to their end: Fight, spells, items and changing what a hand holds; victory (gil, EXP, level-ups, treasure) returns to the field, a defeat shows a labelled game-over notice (main-loop mode 1 is not ported).

Authority: the original jar. The research decompile (`class_16`, 14,335 lines; `class_17` actors)
is an older build, so every routine FFOracle has verified against the jar is ported from FFOracle's
model, not re-read from the decompile. Each further layer is to be checked against the jar through
FFOracle's JVM oracle (as `verify_party.py` does for New Game).

## Layers

| Layer | State | Evidence |
| --- | --- | --- |
| Monster pictures (GIF/BMP) | done (0.0.9) | M-ASSET, [NATIVE_ASSETS.md](NATIVE_ASSETS.md) |
| Record tables, party state, progression | done (0.0.10) | New Game M-VERIFIED, [PARTY_STATE.md](PARTY_STATE.md) |
| Actor (`class_17`) and resolution routines | done (0.0.11) | **jar vectors**: 90/90 |
| **Layer 1** (0.0.15): start (`class_10.method_281`, `method_810` form.bin), setup (`method_553` case 0: party and monster actors, pictures, background, pre-emptive / back-attack rolls, opening ATB), the entrance (phases 0 and 1, walk-in), the screen (`method_554` / `555`, `method_699` / `701`) | done | **M-VERIFIED** with the JVM oracle ([record](contracts/trainman-mobile-battle-layer1-v1.json)): 200 actor + 14 state fields, RNG draws, 39 frames' battle area pixel-exact |
| **Layer 2** (0.0.16): battle-script VM (`method_782` / `785`, bsc.dat, bem.dat), the scheduler (`method_553` case 1, `method_642`), the top message (`method_592` / `594`, phase 0), the ATB of phase 2 (`method_565`), status ticks, the end check (`method_560` / `561`) | done | **M-VERIFIED** with the JVM oracle ([record](contracts/trainman-mobile-battle-layer2-v1.json)): two battles, 168 + 188 actor-frames of ATB, 73 VM fields at each stop, frames outside text pixel-exact; synthetic VM contracts |
| **Layer 3a** (0.0.17): action dispatch, a monster's turn (`method_770`), Fight (`method_765`), damage display / commit (case 1's `field_592` / `field_595` blocks: hit effects, numbers, HP, statuses, KO, revival), the damage and return steps (`method_762` / `761`), escape keys, palettes ([PALETTE.md](PALETTE.md)) | done | **M-VERIFIED** with the JVM oracle ([record](contracts/trainman-mobile-battle-layer3a-v1.json)): a monster's attack, 123 frames with the whole VM and actor state every frame (16 728 fields) and the screen pixel-exact |
| **Layer 3b-1** (0.0.18): the command window (`method_571` / `572` / `575`, `method_582` states 0..2, target selection `method_584` / `587`..`589`), queuing commands (`method_684`), the party's turn (kind 10, `method_766`; combinations `method_724`), weapon swings, monster defeat (kinds 24 / 25 / 27), keys, the priority-queued screen | done | **M-VERIFIED** with key input through the JVM oracle ([record](contracts/trainman-mobile-battle-layer3b1-v1.json)): three battles to victory, every frame's state and the screen exact |
| **Layer 3b-2a** (0.0.19): magic — cast (kind 2, `method_767`), spell (11, `method_763`: targets, reflectors, Reflect, hit checks, damage), animation (12, `method_764` / `755` / `754`, flashes, palette shimmer), scan (14, `method_768`), shakes (`method_605`..`607`), the spell-icon message (`method_593`) | done | **M-VERIFIED** ([record](contracts/trainman-mobile-battle-layer3b2a-v1.json)): three spell-casting formations, every frame exact (to a party wipe in two) |
| **Layer 3b-2b** (0.0.22): the list screens — spells, items, hands (`method_582` states 3..6, `method_577`..`581` / `583` / `585`, `class_20.method_872` / `869`, `class_5.method_156`..`160`), item use (`method_888`) | done | **M-VERIFIED** ([record](contracts/trainman-mobile-battle-layer3b2b-v1.json)): an item, a spell and a hand swap, every frame exact |
| **Layer 3b-3** (0.0.24): status side effects — `method_811` at status changes, the automatic command (`method_564`), `method_565`'s timed effects (regen, poisons, doom, petrification `method_729`), `method_674`'s timers (`method_663`..`665`), `method_730` cases 3 / 16 | done | **M-VERIFIED** ([record](contracts/trainman-mobile-battle-layer3b3-v1.json)): petrification, poison and its tick, confusion, sleep, paralysis, every frame exact |
| **Layer 3b-4** (0.0.25): the remaining battle-script ops — palettes (22 / 23 / 210), fades and the background tint (24..26, `method_610`), effects (27, `method_800`), shakes (50 / 51), background (52 / 54), transform (53), party model (56), move (80), command (104), turn reset (105), attack (110), show / hide (220 / 221), event marks (250..253) — and action kinds 13 / 21 / 22 / 23 / 29 / 32 / 33 | done (op 61, a guest joining, came in 0.0.33) | **M-VERIFIED** ([record](contracts/trainman-mobile-battle-layer3b4-3d-v1.json)): nine battles, among them two bosses' scripts, じばく and four party abilities, every frame exact; several ops ported but not reached (listed in the record) |
| **Layer 3c** (0.0.20): victory (`method_566`: gil, EXP, level-ups, AP / job levels, the treasure window `method_556`), defeat / escape / fades (`567`..`570`), the hand-over `method_641`, fades `field_535` / `536`, key waits, the pause | done | **M-VERIFIED** ([record](contracts/trainman-mobile-battle-layer3c-v1.json)): victory, defeat, treasure and level-up battles exact to the hand-over; AP / job levels not reached |
| **Layer 3d** (0.0.25): the bottom message (`method_595`..`597`: tags C / S / K / W / E, the key icon) | done | **M-VERIFIED** (same record): formations 156 and 155, every frame exact |
| Effects (`class_12`), sprite objects (`class_4`), animation clocks (`class_18`) | ported in 0.0.14 ([EFFECTS.md](EFFECTS.md)); swing-layer weapon pictures pending | FFOracle `effects.py`, `anim.py` |
| Field hand-off (load mode 3) | done (0.0.13), with a debug win until the result layer exists | contract `mobile_field_tests` |

## Layer 1 (0.0.15) — `mobile_battle.hpp`, `mobile_ui.hpp`

`mbattle::Battle` keeps class_16's fields under their decompile numbers. Its sprites are objects
of the effect engine (`class_4` / `class_18`, [EFFECTS.md](EFFECTS.md)); image slots are
`class_20.field_1033` (0 `icon_all.bmp`, 1 `btl_system.bmp`, 3.. the background, 5 + slot the
party sheets, 10 + 2 (slot - 5) the monsters). The background and both HUD windows are drawn once
into a 256 x 336 buffer, as the jar does; each frame copies its battle area, draws the pictures by
priority, copies the HUD and draws HP, MP and the ATB gauges.

Where layer 1 ends: phase 2 (`method_565`) first runs every actor's opening script, so the ATB
clock needs the script VM (layer 2). The game shows the battle up to there, then offers the debug
win. Paths that need later layers are skipped and named, not errors: `script` (a formation's
opening script; battle 150 on the Forest Path has one), `guest`, `status` (kinds 3 / 16), `timer`,
`mimic` (`Battle::unported()`). Not yet drawn: the pre-emptive message (phase 0), status icons in
the HUD, palette tints by status (`method_659`), screen shake and the floating bob.

Verification (`tools/trainman/verify_battle.py`, local; game data stays in `--output`): the jar
boots Chapter1.sp, loads its save and walks the world map until a random battle starts (formation
6, background 8); at that frame the RNG is reseeded and the start state dumped; the probe
rebuilds the battle from the dump. Every compared actor field and state field, the RNG draw count
(6), the battle area of 39 frames (walk-in and animation timing included) and the HUD outside the
strings (the font differs) match; the HUD is compared until the jar's ATB clock starts (frame 9).
Harness: the oracle's stub DoJa graphics and virtual clock.

## Layer 2 (0.0.16) — `mobile_battle_vm.cpp`

The VM keeps class_16's script state under its field numbers: 32 frames `field_673` (bank, mode,
priority, owner, selected, pc, op, attacker, target, preset mode, preset target), the stack top
`field_670`, flags `field_674`, vars `field_675`, messages `field_527` (bem.dat: s16 count, u8-length
CP932 strings — not sysmes.dat's u16 lengths). Records: `section = s32(bank * 4)`, record =
`s32(section + id * 4) + section`; hooks 0..3 are s16 words at record + 2 mode, relative to the
word; modes 4 and 100 enter the body at record + 8 (mode 4 takes hook 2 when confused).

Ops ported: 1-17, 21, 28-30, 55, 71, 72, 81-83, 100, 101, 103, 111-114, 230, 240-242, 247, 253-255.
Ops that need layer 3 or the field are skipped with their operands and named
(`Battle::unported()`): 15 (story message), 22-27, 50-54, 56, 60, 61, 80, 102, 104 and 110 (these
end the frame), 105, 210, 220/221, 245/246, 250-252. Any other op ends the script frame, as in the
jar. Jar checks that differ from the research decompile: CALC divides and remainders by zero give 0
(the jar guards them); SELECT (op 11) searches by its kind operand; `method_788` bank 2 keeps the key.

The scheduler: when no wait of `method_642` holds (frame timer, moving objects, effects, the field
fade, top / bottom messages), the newest work runs — a queued action (`field_649`, priority
`field_796[field_797][1]`) or the top script frame (`field_673[k][2]`), whichever priority is
highest, lowering `field_647` to it — and only with no work the phase runs. Phase 0 shows the
pre-emptive / back-attack / surround message (sysmes 265 / 266 / 267) for 24 frames; phase 2 is the
ATB: init hooks once per actor, the formation's monitor (mode 100), field magic (`method_816`),
death and counter hooks, the end check, status ticks, the ready-queue pop (monsters run their mode 4
script, or act automatically when confused / berserk), then each clock adds `stat(5, 5)`.

Where layer 2 ends (`Battle::stop()`): `command` when a party member's gauge fills (`method_677`
queues it, `field_723` bit 19); `action` when a queued action outranks everything (the jar starts
`method_739` on that frame); `end` in phases 3-6. Verification (`verify_battle.py --seed`): seed
20261221 stops on ソール's command (frame 46), seed 18 is a pre-emptive battle where the monster's
own bsc.dat script (TARGET, ACTION_RANDOM) queues its attack (stop frame 41). The ATB of every
actor on every frame, the top message (string and position), the battle area and HUD outside
text, and 73 VM fields at the stop (stack, frames, queues, flags, vars, the actors' chosen actions,
RNG count) match. An action stop is compared on the frame before, since on the stop frame the jar
has already pushed `field_671` (`field_647` 2, `field_797` 1). Battle 150's opening script now
runs natively with nothing skipped.

## Layer 3a (0.0.17) — `mobile_battle_action.cpp`

The scheduler now runs every queued action whose priority (`field_796[field_797][1]`) is at least
`field_647`, in `field_649` order, and dispatches on its kind. Ported kinds: 0 (end of turn), 1
Fight, 3, 4 (row change), 15 (the 268 message), 16 return home, 17 damage, 18 a monster's turn
(pushes `field_671`, the command's kind), 26 (vanish with rewards). Other kinds stop the battle
and are named (`Battle::unported()`), as before.

A monster's attack, frame by frame in the jar (seed 18): kind 18 pushes kind 1; Fight's step 0
starts the acting flash (`method_760`: a `field_30` blend to white on the monster's slots) and
waits 6 frames; step 1 picks the targets (`method_693`), the hand (`method_749`), a cover (a party
member with modifier 2 may step in), a counter (`field_724` bit 8), a critical (3 or 5 %), then
`method_711` resolves the hit (4 RNG draws) and the impact effects start (`method_750` / `751`,
chained behind the swing); then case 1's `field_592` block shows the hurt pose (bank 1 effect),
the damage number (`method_727`, digits from `btl_system.bmp`) or the miss, kind 17 asks for
`field_595`, which commits HP / MP / statuses (KO through `method_667` with rewards `method_670`,
revival `method_666`, the hit reaction kind 16) and the action unwinds.

Verification (`verify_battle.py --seed 18 --frames 130`): 123 frames with every compared
`class_16` field, queue, script frame, flag, var, wait, damage flag and, per actor, 27 fields and
the whole action stack equal the jar on every frame (16 728 fields); the battle area and the HUD
outside text are pixel-exact (palettes included); the ATB matches for 492 actor-frames; the stop
at ソール's command (frame 122) holds 136 equal fields. Seed 20261221 stays exact. A sweep of all
260 Chapter 1 formations (400 frames each, the save's party) raises no exception; 2 end in a
defeat, 59 in a victory (formations without monsters), the rest at a command or an unported
action (party actions, magic).

Jar behaviour found on the way: a formation's opening script that queues an action crashes the
jar — case 0 pops every actor's stack (`method_738`) after the script but leaves the actor in
`field_649`, and the next frame reads `field_796[-1]` (synthetic contract). `method_750` reuses its
target counter for the inner loop over the effect's objects; the port does the same.

## Layer 3b-1 (0.0.18) — `mobile_battle_command.cpp`

Keys: the battle keeps class_20's key state — held (`field_885`), pressed since the last frame
(`field_886`) and the repeat set (`field_888`: a press, then the held keys every frame after three
frames of holding). Commands: a party member whose gauge fills joins the command queue
(`method_677`); case 1's tail pops it and opens the window (`method_571`; the first two frames
ignore keys, `field_562`). `method_582` runs the list (state 1: up / down with wrap and a 7-row
scroll, right to the row commands of state 2, `field_523` = {3, 4}), the target selection (modes 0
party member, 1 whole party, 4 monster, 5 all monsters, 8 everyone, 9 self, 11 others; arrow keys
move by distance, soft 1 / left / right switch between one and all) and the member switch (keys
1 / 7 when another member is waiting). Confirming queues the command (`method_684`: the command's
wait from the ATB length, `field_771`); when the wait is over the ATB's ready pop turns the choice
into kind 10, which (after `method_724`'s combination roll, one RNG draw per unlearned
combination of boot §6) steps forward and pushes the command's kind (`field_512`: 1 = Fight).

Fight from a party member swings the weapon (`method_750`: the item's swing layer, whose picture
`method_637` case 2 takes from `bip.dat` group 0 when boot §13 lists it for that swing — the jar
indexes §13 by the swing animation, not by the picture as the research decompile reads it).
A monster killed by it plays its defeat (kinds 24 red fade, 25 sinking, 27 darkening), and the end
check closes any open command window (`method_561` → `method_572(false)`).

The screen is replayed through class_0's queue: priority, then queue order; the flash fill
(`method_599`), pictures, overlays, the HUD (prio 9), the command windows, the hand cursor and
scroll arrows (prio 10), the target cursor (`method_590`, blinking for groups), the chooser's
marker and highlighted name.

Verification (`verify_battle.py --keys`, the same presses to the jar and the probe): Fight and a
kill (seed 20261221: 98 frames), a monster's attack then Fight and a kill (seed 18: 173 frames,
25 604 fields), and menu navigation with a cancelled target (135 frames) — every frame's state
and the screen outside text equal the jar up to the victory. Found on the way: the jar's
`method_551` clears a formation script whose hook 4 is missing, keeps `field_559` across battles,
and starts with `field_553` / `563` / `564` / `581` set.

## The game over (0.0.26)

After a defeat in a battle that may not be lost (`field_604` bit 1 clear), `method_567` sets
`field_679` = 1 and `method_641` hands mode 1 to the main loop: `class_20.method_852` tears the
game down (`class_10.method_175` / `class_16.method_552`), stops the music (`class_1.method_39(0)`)
and builds the title (mode 1 is the title; there is no separate game-over screen). The game now
does the same: it drops the field and the battle and opens the title at its first state; unsaved
progress is lost. Battles that may be lost (bit 1 set, `field_679` = 3) return to the field with
`field_608` bit 9, as before. Confidence: HIGH for the hand-over (decompile, jar-verified
defeat records up to `method_641`); the title itself is FFTrainman's (ENHANCEMENT).

## Layer 3b-4 and 3d (0.0.25) — `mobile_battle_script.cpp`

Every battle-script op except 61 (a guest joins: Chapter 5 only; ported in 0.0.33, see the end of this page) now runs. The presentation ops
work through the existing pieces: `method_756`..`759` / `801` blend or fade an actor's palette
slots, `method_802`..`807` pick the selected actor, the party (0..4; `method_803` takes 0..5),
the monsters, the targets or everyone. Ops 24..26 drive `field_534` (the flash), `field_536`
(the whole screen) or the background's palette slots (`method_610`); while `field_529` is set
the frame redraws the background into buffer 0 (`method_609`), and `method_817`'s field magic
now tints it too. `method_800` starts an effect from banks 1..6 (entry 4096: the weapon's own
two-part hit). Op 110 runs the damage routines of `Math` (`method_711` / `712` / `721`), a
flat or table-driven value (sub 4) or a steal (sub 5, `method_722` / `723`).

Action kinds: cover (13, `method_769`), transform (21, `method_771` — the jar swaps the object's
picture between its two pictures: `ActorGfx::swapped` records which one holds the jar's
`field_817`), appear (22, `method_772`), flee (23), revive-or-vanish all (29, `method_776`),
self-destruct (32, `method_777`), passing a spell on (33, `method_778`).

The bottom message (`method_595`..`597`): the text is laid out one character per step at
`field_588`'s speed into buffer 1's rows 160..296, shown at y 184; `<Cn>` colours, `<Sn>`
speed, `<K>` waits for a key, `<Wn>` waits n steps, `<E>` ends; the key icon (icon_all
26,49 12x7) blinks while it waits. The pen's x (`field_584`) needs the font, so it is kept on
the drawing side.

Jar-build differences found on the way: the `field_595` block clears every absent or unflagged
actor's results too (the research decompile skips them — とんずら left bits behind); tags
`abc` / `abp` are the command and the ability (they were swapped) and `bsv` / `blv` read
`method_789`; a shake leaves the uncovered pixels as they were (the jar does not clear the
display); the enemy and party windows are redrawn when `field_608` bits 13 / 15 ask.

Verification adds `--poke` (actor fields in both runs) and `--member` (party member fields in
the jar before the dump) to `verify_battle.py`, so the formations reach their scripted turns.
Nine battles (bottom message and moves; じばく; two bosses' turn scripts with a transform,
shakes, effects and an appearing monster; ためる, とんずら, ジャンプ, 祝福, かすめる) equal the
jar every frame; the 16 earlier records stay exact.

## Layer 3b-3 (0.0.24) — status side effects

The marks left at status changes were all calls of `method_811` (cancelling a charged action:
812..815), now `cancel_charge()`. The automatic command of a confused or berserk actor
(`method_564`) closes its command window, then queues command 2 or 6 through `method_684`; the jar
build adds a berserk rule (command 6 becomes 5 when the actor's first command with `field_512` = 1
has `field_508` bit 3). `method_565`'s timed effects: regen heals `max(maxHP / 64, 1)` and shows
it (`method_725` / `728` set the display and commit flags), the slow poison of `field_722` bit 6
takes `max(maxHP / 128, 1)` and can kill, doom kills when its count runs out, poison takes
maxHP / 16 (/ 8 for the stronger one) less a stat share, petrification advances `field_761[18]`
and at 20 kills a monster or turns a member to stone (`method_729`). A death ends that actor's
checks for the frame (the jar's `label449`); the native loop used to go on. `method_674` ends the
timers (`method_663`..`665`) and confusion (queueing kind 16); `method_730` case 3 stops an actor,
case 16 gives it a fresh turn.

Verification (select every 4 frames, 400 frames each): petrification starting (formation 171),
poison and its 4-HP tick (40), confusion (130), sleep (7) and paralysis wearing off (175) equal the
jar; the eleven earlier records stay exact.

## Layer 3b-2b (0.0.22) — `mobile_battle_list.cpp`

A command with `field_509` bit 0 opens a list (`method_577`): `class_20.method_872` collects the
entries — the bag in its order (`field_1010`) filtered by `method_869` for item commands, or each
school's spells (`field_150`) for spell commands: learned spells, an empty slot for an unlearned
one unless `field_516` bit 3, padded to whole rows, trailing unlearned entries dropped — and the
list skips rows that are empty. The windows go to buffer 1 (`method_578` / `579`; the party
target window `method_580` shares the same ordered paint list now) and replace the HUD while
`field_608` bit 16 is set. `method_581` marks what can be chosen (castable, allowed, enough MP; an
item still in the bag; a hand item `class_5.method_160` accepts). State 3 picks a spell, state 4 an
item (or a hand: mark one, swap the two, or open state 5 / 6 to change what it holds through
`class_5.method_156` / `157`, then `method_918` / `651` / `650`). The bag is `field_1009` =
`field_1007[field_1006]` (the item side), not the party side; `method_888` returns what did not fit.

The jar build differs from the research decompile in kind 10 (`method_766` case 0): it sets
`field_609` bit 16 when the actor wears an item with `field_266` bit 15 (`method_680`), and an
item-list command (`field_510` bit 0) never tries the spell combination with the item's id
(`method_724`'s 49 random draws).

Verification: the oracle keeps the keypad mask sticky, so the world-map walk's last direction is
still held in the battle; the probe now holds it too. Items are put in the jar's bag at the battle
frame (`--bag`). An item (ハイポーション, 260 frames), a spell (ケアル, 300 frames) and a hand swap
(ダガー, 200 frames, equipment and bag compared every frame) equal the jar; the eight earlier
records stay exact. A native sweep of 260 formations wandering through the lists raises nothing.

## Sound (0.0.21)

The battle's class_1 calls (`method_37` / `38` / `39`) and the effect engine's sound events
(class_12 event flag 1 → `method_38`) go to `Battle::sound_requests` in order; the shell feeds
them to the class_1 port ([AUDIO.md](AUDIO.md)). The calls layers 1..3c had left as comments are
in: the victory fanfare (37), the escape sound (11), method_570's 43 / 0, the end's
`method_39(0)`, the key wait's and the top message's sound 1 (`method_594` closing on a key now
ported), the pause sound (10). `verify_battle.py` compares every presenter play / stop with the
jar's per frame: all eight records exact.

## Layer 3c (0.0.20) — `mobile_battle_end.cpp`

`method_561` picks the end phase; `method_553` then runs one step of it per frame. Victory
(`method_566`) walks the living party home and plays the victory pose, sums the reward modifiers
(`method_669`), then shows one top message per reward and waits for a key (`method_643`: 5 or 4
frames, then select / key 5 through the repeat mask `field_888`): gil (`method_893`, capped by
`field_986`), EXP divided over the living members (`method_924`, capped at the level table's last
row), a message per level-up (`method_923` → `method_907`), AP and job levels (`method_925` /
`method_926`) with what each level teaches. The jar passes icon 0 for a learned spell (the research
decompile passes the school's icon). Then the black whole-screen fade `field_536` (to 128 over 8
frames with treasure, to 255 over 16 without). The treasure window (`method_556`, `field_546` = 2)
paints buffer 1, puts the drops in the bag (`method_888`) and fades to black (`field_548`).
Defeat (`567`) shows パーティーは全滅した… for 10 frames, fades over 30 and hands over mode 1 unless
`field_604` bit 1; escape (`568`) walks the party off to x 256. `method_641` writes HP, MP and
status back to the members (with the field_209 [15..18] recovery when `field_608` bit 8), and
hands `field_679` (`class_20.field_900`, 1 or 3) to the main loop.

The pose (`method_742`) now re-tints the actor's palettes unless `field_802` (status colours: a
stone-like grey for status 256 by `field_761[18]`, and so on), and setup tints every actor as the
jar does (`method_652`, `method_553` case 0). This was missing since layer 1, and showed up as a
member 1/8 too bright under status 256 in formation 85.

Verification: `verify_battle.py` now compares the battle's end fields (545..552, 614..616, 624,
531, 533, 679, `class_20.field_898`), and in the end phases the gil and each party member's EXP,
level, HP, MP, condition and job level / AP. An end stop is compared on its own frame. A hand-over
to mode 1 is compared on the hand-over alone, because the jar's `class_20` acts on it in the same
tick (it re-runs `method_551` and reloads the party). The treasure window's strings are masked at
their copied rows. Results (seed 20261221): the world-map battle won with Fight (131 frames), formation
186 lost to ファイラ (132), formation 85 won with a drop and the treasure window (592), formation 218
won with ディアナ's level-up (795). Every frame's state and screen equal the jar, and the six earlier
records stay exact. A native sweep of the 260 formations (900 frames, select every 4) raises no
exception: 113 hand over mode 3, 114 mode 1, 33 are still fighting.

## Layer 3b-2a (0.0.19) — `mobile_battle_magic.cpp`

A spell is three actions. Kind 2 (`method_767`) flashes a monster caster, shows the spell's name
with its element icon (`method_593`: icon + text centred together in the top message), pays the
MP for a party caster (`method_683`: cost through the modifiers 22 / 7 / 23), starts the caster's
casting effect (bank 3) and pushes kind 11 — or runs the spell's own battle script
(`field_159[10]`, bsc bank 1). Kind 11 (`method_763`) picks the targets (`method_753`; a living
actor with field_722 bit 28 draws single-target spells: bank 1 effect 25), checks each hit
(`method_716` → `Math::magic_hit`; a Reflect target bounces it to a random actor on the other
side), deals the damage (`method_719` → `Math::magic_damage`) and pushes kind 12 (and kind 14 for
scans). Kind 12 (`method_764`) fades the screen (the spell's `field_169` colour and `field_170`
bits), starts the animation per target or for the group (`method_755` / `754`, bank 4), tints and
shimmers the targets' palettes (`method_758`: a blend plus a kind-3 rotation), shakes the
background (`field_537`) and the invisible `field_538` (it still draws a random number each
frame), then unwinds and repaints the targets (`method_659`).

Verification (`verify_battle.py --formation N`, the jar's `method_810` at the battle frame):
formation 155 (ファイラ, 160 frames), 191 (ファイア and サンダラ against Fight, 136 frames to a party
wipe) and 186 (ファイラ, 88 frames to a wipe) — every frame's state and the screen equal the jar.
A sweep of all 260 Chapter 1 formations (600 frames, Fight on every command) now ends with 86
victories, 75 defeats and no exception; the remaining unported marks are status side effects.

## Resolution routines (0.0.11) — `mobile_battle_math.hpp`

`mbattle::Actor` is `class_17` field for field (decompile numbers; meanings from FFOracle
`ACTOR_NAMES`). `mbattle::Math` ports FFOracle `ffd/mobile/battle.py`: `stat` (method_818),
`element_point` / `race_point` (704 / 705), `revision` (706), `phys_damage` (710),
`normal_attack` (711), `spell_attack` (712), `magic_hit` (713), `magic_power` (714),
`ability_damage` (715), `add_status` / `dispel` (717 / 718), `magic_damage` (720),
`magic_attack` (721), `rebuild_side_mods` (816), target list / live targets / split damage
(695 / 697 / 696), `select_hand` (749), HP / MP deltas (707 / 708 / 709). Java int semantics
(32-bit wrap, truncating division); where the jar throws (division by zero, null item or member,
array bounds) the port throws `JavaException`.

Verification: `trainman_battle_math_contracts` replays FFOracle's 90 exported jar vectors
(`foundation/tests/fixtures/mobile_battle_vectors.txt`, converted by
`tools/trainman/convert_battle_vectors.py`; synthetic actors and the jar's outputs only): return
value, exception parity, RNG draw count, target count and every actor field — **0 mismatches**.
The vectors cover physical damage, the normal attack and the fixed-power spell; the ability
paths (`magic_hit`, `ability_damage`, `magic_damage`) are ported from the same verified model but
have no exported vectors yet (FFOracle verified them with 9,750 live oracle cases).

## Jar ground truth (findings, 2026-12-21)

The plan is to record the original jar playing battle 150 frame by frame under FFOracle's JVM oracle
and compare the native battle with the same RNG seed. Notes from the first attempts (scripts were
local, not committed):

- Title: boot, step 180 frames, then SELECT ("PUSH ANY KEY"), UP (the cursor starts on ロードゲーム
  because the retail Chapter1.sp holds a save), wait 10 frames, SELECT = ニューゲーム. A key press
  during boot instead resumes the dump's suspend data (world map, airship).
- `class_20.field_897` = game mode (1 title, 3 field, 4 battle), `class_10.field_350` = current map,
  `class_10.field_312` = field mode, `class_10.field_386` = event stacks (via FFOracle's
  declaration-order jar index).
- The intro's key waits (WaitKey, mask 0x1f) read the *held* keys and the text pages the *pressed* ones,
  so the oracle needs both: hold select three frames of every eight and press it on the first
  (`step(1, input=[[0, 1 << 20 or 0, ["select"] or None]])`). With that the jar plays New Game through the
  whole opening, and FFTrainman equals it on every update (`verify_field.py`,
  contract `trainman/mobile-field-runtime-v2`). An earlier note here called this open.
- The jar draws the intro text on a dark blue background (0, 0, 252); since 0.0.26 FFTrainman does too
  (palette ops 0x27-0x29, contract `trainman/mobile-field-palette-v1`). The intro's text lines sit where
  the jar puts them (0.0.27 comparison; only the glyphs differ).
- Battle entry (decompile): 0x50 → `class_10.method_281` (formation `field_600` via `method_810` from
  `form.bin`, background `field_601/602`, BGM `field_603`, flags `field_604/607`), field mode 262144
  (transition), `class_20.method_1013(4, 3, 3)`, battle mode 4 runs `class_16.method_553` each frame;
  afterwards the field reloads the map with load mode 3 (`method_189`) and queues trigger (8, 0).

## Death scripts (0.0.30)

An actor whose monster has a death hook (`method_781(3, ...)`) is not killed when its HP reach 0:
`method_667` sets `field_723` bit 28 and the script runs in mode 3. When that script ends (op 255 /
254) the jar calls `method_667(actor, false)` — the kill without the hook — and clears `field_724`
bit 9. The port had named this "death script end" and skipped it, so such enemies stayed at 0 HP and
the battle never ended (formations 154 and 159 of Chapter 1; found by `trainman_story_probe`). Fixed
in `mobile_battle_vm.cpp`. Evidence: `verify_battle.py --formation 159 --frames 600` with the party's
HP poked to 9999 at frame 1 and both monsters' HP to 1 at frame 270, select every 4 frames: the first
monster's death script, its death and the victory equal the jar on all 440 frames (VM state, pixels,
sounds; the battle ends at frame 439). Before the fix the same run differed from frame 379 on. The
earlier comparison runs (27 runs, 132 to 1,200 frames) still show no difference.

## Guests, lasting-state icons and the other chapters (0.0.33)

Battles of Chapters 3, 4 and 5 and of the Gladiator Hall were compared for the first time
(`verify_battle.py --chapter CHAPTER:SLOT` takes the party of a dump's save slot, `--inherit
SOURCE:SLOT` the party the chapter starts with from another chapter's save). What they showed:

- **A guest joins** (script op 61 and the formation's own guest rows, `method_810`): the member takes
  the first free place (`method_779`), joins the party's formation in the row of whoever stood there
  (`class_10.method_286` / `288`), gets its actor (`method_636`), walks in from the right
  (`method_656`: x 200 or 220, 64 further out) and starts its turn. After the battle the field takes
  the leader's picture again when a place up to the leader's changed. Formation 40 of Chapter 5 with
  the script's HP condition poked: 3,000 frames equal, the guest acts (record below).
- **Icons of lasting states in the HUD** (`c.java` 1764 and 1870 in the jar build): the clock of a
  timed state, the raised element (records 426.. / 446.. for the first three, 522.. / 527.. for the
  others), in the normal HUD and in the party window, with the state's name there (sysmes 287..295,
  338). Formation 37 of Chapter 5: 962 frames to the battle's end, equal.
- **Confusion on a member who is choosing or has chosen** gives the automatic command at once
  (`method_564` then `method_573`); the port asked whether a command was pending after it had taken
  the turn back, so the member stood still for a turn. Formation 40, frame 1,195.
- **Jobs above the twenty** (guests: 21, 23, 24) have no job level, points or cap; the reads are
  guarded where the jar's own tables end.

Record: [trainman-later-chapters-v1.json](contracts/trainman-later-chapters-v1.json). The 25 earlier
comparison runs still show no difference. `Battle::unported()` has no entry left.

## Found by fighting (0.0.37)

Battles of the rebuilt chapters with `--keys` and `--poke` (HP of members and monsters set in both programs), compared on every frame:

- **Effects of the background** (script op 54; the prologue's battle and the last boss): `method_555` draws them at once behind everything and the queue draws them again; `method_543` and
  `method_84` run once more for them on each frame.
- **A second change of form** (op 53): the two pictures of a monster take turns, so the slot follows the picture, not the place where it is stored.
- **Defeats and after-images** (`class_18.field_844`, drawn in `method_841`): 1 = three strips move apart, 2 and 3 = one or two after-images, which take turns, 4 = sinks two rows a frame, trembling.
- **Death sentence** (`field_722` bit 0): the count above the head. **Floating** (`field_721` bit 13, members only): up and down with `method_1012`, with a shadow.
- **Flags of worn items**: `method_680` reads the item's last field (`k.l`, f269) in the jar; the research decompile reads f266. Bit 16 of `field_609` (no limit to the damage) is set by the main
  action (kind 10) only and cleared when an action ends.

All bits of the four status words (`field_721` to `field_724`) were set on members and a monster for 180 frames: equal in state and picture. Confidence HIGH (M-VERIFIED).
