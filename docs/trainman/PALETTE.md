# Palettes (class_2)

Audit snapshot: 2026-12-22, FFTrainman 0.0.26. Module: `foundation/include/trainman/mobile_palette.hpp`.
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

## The field (0.0.26)

`mfield::Field` keeps its own `mpal::Bank`: chara pictures in slots 27..58 (loaded with their
palette when `method_279` gives a picture a fresh slot), the tile sheets in 59 / 60
(`tileset_paletted`, reloaded at a map load only when the sheet or its palette changes, as
`method_190` does), dropped on entering the 3D view and reloaded fresh on leaving it
(`method_504`). Ops 0x27..0x29 run `mpal::run_op` with the selection built from the charas
(`field_327` words 0 / 1 / 18) and the sheets; field effects are not loaded, so their 50
reference counts are zero. `method_75` steps at the end of the field update and `method_53`
after it (the main loop's place). Wait kind 13 ends when the selected slot's fade stops
(`method_64`, trigger 14). The 2D renderer draws the sheets and pictures from their slots with
the live palette; 3D textures keep their own pictures, as the jar's `method_48` / `49` do.

Evidence: [trainman/mobile-field-palette-v1](contracts/trainman-mobile-field-palette-v1.json) —
the intro's sheet palette (107 colours) equals the jar's `class_2.field_28` on all 40 updates
compared and the background pixel is the jar's (0, 0, 252); `tileset_paletted` renders exactly
like `tileset_image` for all 188 tilesets × palettes of Chapter1 and Chapter3. Other maps'
palette ops are not compared yet (the oracle does not pass the intro's key waits).
