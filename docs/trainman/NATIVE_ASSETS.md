# Native Mobile asset decoding — 2026-12-21

Contract `doja/assets/native-decode-v1`, evidence **M-ASSET**. FFTrainman now reads
recovered chapter resources directly in portable C++17. No Python, FFOracle or
offline-baked pixels are needed to build a field scene from a scratchpad.

## What is decoded natively

| Resource | Reader | Reference model (FFOracle) |
| --- | --- | --- |
| boot_data sections, §9 map and §12 chip pack directories | `Chapter::section`, `pack_directory` | `ffd/mobile/tables.py` |
| boot_data record tables: items, magic (v6 and v8 layouts), abilities, commands, jobs, §6, monsters, §7 levels, §0 chapters, §10 magic tree (0.0.10) | `mdata::read_tables` | `ffd/mobile/tables.py` `parse_all` |
| Map records: header, name, both tile layers, attribute planes, triggers, NPC records and event commands | `map_bytes`, `parse_map` | `ffd/mobile/maps.py` |
| `capk.dat` chip attributes, all eleven words per tile | `parse_capk` | `ffd/mobile/maps.py` |
| `cpk*` tilesets with palette variants | `tileset_image` | `ffd/tilesets/parser.py` |
| Picture packs (`chpk`, `ene`, `bg`, `bip`, `feimg`, `img_etc`): `ic` tiles, flips, BGR palettes, RGB palette variants, zipped entries, GIF entries (Chapter1/Online monsters) | `pack_entry_image` | `ffd/mobile/images.py`, `ffd/images/ic.py` |
| GIF (first image, LZW, interlace) and uncompressed 1/4/8-bit BMP; DoJa's transparent index 0 (0.0.9) | `decode_gif`, `decode_bmp`, `render_indexed` | Pillow (`images.entry_image`) |
| `class_18` animations (boot §19 field records and the same blob format), frame drawing with the eight transforms, alpha and fills | `parse_animation`, `render_animation_frame` | `ffd/mobile/anim.py`, `field_chara.py` |
| `chara_set.dat` member names, sheets, palettes, records | `chara_set_members` | `ffd/characters/parser.py` |
| §14 field text pairs and the JAR's `sysmes.dat` | `field_names`, `system_messages` | `ffd/mobile/tables.py`, `text.py` |
| CP932 text to UTF-8 | `cp932_to_utf8` | Python's `cp932` codec |
| `<tag N>` expansion of `j.a(String)` | `expand_tags` | `ffd/mobile/text.py` |

Compositing reproduces Pillow's `alpha_composite` integer arithmetic, so drawn frames
match pixel for pixel. The CP932 table in `foundation/src/cp932_table.inc` is generated
from Python's codec by `tools/trainman/generate_cp932_table.py`; it is character-set
data, not game content. Every reader bounds-checks its input and rejects malformed data
with a named error instead of reading out of range.

GIF/BMP (0.0.9): the 52 GIF monster entries of Chapter1 and Online (GIF89a, one image,
global table, no interlace) and the jar's `icon_all.bmp`, `btl_system.bmp` (8-bit),
`matrix.bmp`, `se_logo.bmp` (4-bit) and three GIFs decode natively. A transparent pixel
keeps index 0's colour with alpha 0, as FFOracle's Pillow path does.

## Differential result

`tools/trainman/verify_native_assets.py` runs `trainman_asset_probe` over each supplied
scratchpad and compares every decoded item with FFOracle at
`ead8b2c51698c78e43f06dcc869d0515239a8cd4`. The probe prints CRC32 values and counts only.

| Dump | Data version | Maps | Tilesets × palettes | Picture entries | Agreeing values | Both rejected | Mismatches |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Chapter1 | 6 | 164 | 150 | 247 | 13,290 | 3 | 0 |
| Chapter3 | 8 | 127 | 132 | 317 | 10,811 | 6 | 0 |
| Chapter4 | 8 | 116 | 144 | 332 | 11,527 | 5 | 0 |
| Chapter5 | 8 | 105 | 120 | 339 | 10,546 | 5 | 0 |
| ChapterGladiatorHall | 8 | 10 | 54 | 443 | 12,053 | 3 | 0 |
| ChapterOnline | 6 | 164 | 150 | 247 | 13,290 | 3 | 0 |

0.0.10 adds one CRC per boot_data record (about 1,000-1,600 values per dump). Chapter1/Online
rose from 11,189 values to 11,761 in 0.0.9: the GIF entries (4 palette
variants each) were "unsupported" before. Also compared: the seven jar GIF/BMP pictures
against Pillow with DoJa's transparency rule, all 439 `sysmes.dat` messages and their tag
expansions, and 53,024 CP932 samples (random strings, every lead/trail byte pair, every single byte). All
agree. "Both rejected" items are truncated animation records and empty slots that
FFOracle and the native reader both refuse. Every input hash is unchanged afterwards.
The reviewed record is [contracts/doja-native-assets-v2.json](contracts/doja-native-assets-v2.json) (v1: 0.0.4-0.0.8, without GIF/BMP).

**Version 6 dumps.** Chapter1 and Online carry app-data version 6. They differ from
version 8 only in boot §1 (magic records, 51-byte body); `mdata::read_tables` detects the
version like FFOracle's `data_version` and reads `f166[0..2]` as single bytes.

**Limits.** This is agreement with FFOracle's jar-verified models on the supplied
dumps, not original-runtime execution. It promotes no game behavior to M-VERIFIED.

## Reproduce

After a build, from the FFTrainman root, with a clean FFOracle checkout at the pin:

```powershell
python -B tools/trainman/verify_native_assets.py --oracle ../FFOracle --mobile ../Mobile --probe build-field/foundation/Release/trainman_asset_probe.exe --output local/native-assets
```

`trainman_native_asset_contracts` (CTest) covers the same readers with synthetic
inputs only: CP932 replacement rules, nested and invalid tags, `ic` palettes and flips,
Pillow blend constants, animation parts and transforms, map and `capk` bit fields,
chip-pack directories, field text pairs and panel layout.
