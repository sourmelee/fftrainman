# Palettes (class_2)

Audit snapshot: 2026-12-22, FFTrainman 0.0.17. Module: `foundation/include/trainman/mobile_palette.hpp`.
Contract: [trainman/mobile-palette-v1](contracts/trainman-mobile-palette-v1.json).

Every picture slot the jar loads (`class_2.method_45`) becomes a DoJa `PalettedImage`; `ic`
pictures are converted to an 8-bit BMP first (`method_52`). Each slot keeps three byte palettes
of *n* RGB entries — base (`field_27`), current (`field_28`), target (`field_29`) — and the
DoJa palette whose entries 1..n − 1 the effects rewrite (entry 0 stays transparent):

| Picture | n (`field_26[640 + slot]`) |
| --- | --- |
| GIF | the global colour table, 2^((flags & 7) + 1); none without one |
| BMP | `biClrUsed` (0 or a ≤ 12-byte header: none) |
| `ic` | the converted BMP's 255, capped at the picture's `nc` |

`mpal` ports FFOracle's jar-verified model (`ffd/mobile/palette_fx.py`): fades (`method_53`..`64`,
stepped once per main-loop frame in every mode), the colour transforms of `method_56`, the
per-slot blends and rotations of `field_30` (`method_70`..`75`, stepped at the end of the battle
frame and of the field frame), and the field ops 0x27..0x29 (`class_10.method_383`..`385`).
Java `int` arithmetic throughout; where the jar throws, `mpal::JavaError` is thrown.

Evidence (HIGH, M-VERIFIED by proxy of the JVM oracle's recordings):

- 400 / 400 of FFOracle's jar-recorded vectors replay exactly (`trainman_mobile_palette_tests`,
  fixture converted by `tools/trainman/convert_palette_vectors.py`; synthetic banks, no game data).
- `doja::assets::pack_entry_paletted` + `render_paletted` equal the verified `pack_entry_image`
  on all 4 036 pictures and variants of the six dumps.
- In battle: the acting flash (`method_760`), status tints (`method_659`) and their pictures match
  the jar pixel for pixel through a monster's attack (battle layer 3a).

Not yet: the field runtime still skips ops 0x27..0x29 (the intro's dark-blue background) — the
module is ready for it.
