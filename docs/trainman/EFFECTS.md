# Mobile effect engine and title picture

Audit snapshot: 2026-12-21, FFTrainman 0.0.14. Code: `foundation/src/mobile_effects.cpp`
(`trainman/mobile_effects.hpp`), contract `trainman/mobile-effects-v1`
([record](contracts/trainman-mobile-effects-v1.json)). Source: FFOracle `ffd/mobile/effects.py`
at the pinned revision (jar-verified) and the CFR decompile of the retail jar (local only, never
committed).

## What it is

The handset draws battle effects, and also its title logo, with one engine:

| Jar class | Role | FFTrainman |
| --- | --- | --- |
| `class_12` (`g`) | an effect: a `btlefc.dat` record (bank, entry) with layers, key tracks, events, palette variants | `mfx::Effect`, `mfx::parse_record` |
| `class_4` (`p`) | an object: position, linear / curved moves, wobble, orbit | `mfx::Obj` |
| `class_18` (`a`) | the object's picture: image rectangle, `btlanm.dat` animation or filled rectangle | `mfx::Picture`, `mfx::draw_picture` |
| `class_16` | pools and the frame loop (`method_631` effects, `method_626` objects, `method_632` followers, `method_598` background flash) | `mfx::Engine::step` |

Pictures are drawn by priority bucket 0..11 into a canvas with the DoJa stub's blending
`(c * a + d * (255 - a)) / 255`. Images come from the chapter's packs with the jar's empty-entry
rule (`class_2.method_45` loads the next non-empty entry; a missing `chpk` sheet uses entry 2).

## The title (HIGH, M-VERIFIED with the JVM oracle)

`j.java` case 1: the current chapter's §0 record names three bank-7 effects (field 940) and their
anchors (941). Each starts as `c.a(7, effect, anchor, null, variant 0, priority 0, no weapon)` and
is kept; the engine runs until no effect is alive, and the objects are drawn over colour 938 into a
256 x 336 picture. `j.c(Graphics)` then draws that picture at (0, 0), the copyright line (sysmes 37)
with the `icon_all.bmp` © icon, and either PUSH ANY KEY (sysmes 38, 20 of every 30 frames) or the
menu: `n2 = min((320 - 14d) / 2 + 64, 320 - 14d - 24)`, window `(50, n2 - 12, 140, 14d + 24)`
(eight bands, three border lines, `icon_all` corners), entries at (80, n2 + 14i), the hand at
(62, n2 + 14X). The cursor starts on Load Game when a save exists.

Chapter 1 has no `img_etc` entry 1; the empty-entry rule loads entry 2, the 216 x 168 sheet of logo
pieces. 0.0.12 drew that sheet whole, which is why the logo looked broken.

Verification: the composed picture equals the jar's screen after 180 frames in Chapters 1, 3, 4,
5 and Gladiator Hall (0 of 67,680 pixels differ outside the two text lines drawn later). The jar
cannot show the Online chapter's title (it stops at "初期化に失敗しました").

## Effect frames (M-ASSET)

595 frames of random records from all five chapters (after 3, 12 and 30 frames) equal FFOracle's
`effects.render` pixel for pixel. Not yet covered: swing layers (weapon pictures), sounds (recorded
only), `method_726` (event command 2, battle side).
