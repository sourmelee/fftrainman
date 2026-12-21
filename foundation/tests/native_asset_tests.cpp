// Asset-free contracts for doja/assets/native-decode-v1 and the native scene text panels.
// Every input is synthetic; expected values come from the format rules, Python's cp932
// codec and Pillow's alpha_composite (recorded constants), never from game files.
#include "trainman/mobile_assets.hpp"
#include "trainman/native_scene.hpp"
#include <iostream>
#include <chrono>
#include <fstream>

namespace {
using namespace trainman::doja;
using namespace trainman::doja::assets;
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) { std::cerr << "FAILED: " << what << '\n'; ++failures; }
}
template <class F> bool throws(F f) { try { f(); } catch (const std::exception&) { return true; } return false; }
void be32(Bytes& b, std::uint32_t v) { for (int s = 24; s >= 0; s -= 8) b.push_back(std::uint8_t(v >> s)); }
void be16(Bytes& b, unsigned v) { b.push_back(std::uint8_t(v >> 8)); b.push_back(std::uint8_t(v)); }
std::uint32_t px(unsigned r, unsigned g, unsigned b, unsigned a) { return a << 24 | r << 16 | g << 8 | b; }

std::string echo(const std::string& tag, long n, const void*) { return "[" + tag + std::to_string(n) + "]"; }
std::string names(const std::string& tag, long n, const void*) {
    if (tag != "cha") throw std::runtime_error("state");
    return n == 1 ? "Sol" : "?";
}
std::string numeric(const std::string& tag, long n, const void*) {
    if (tag == "tmp") return std::to_string(n + 1);
    return tag == "cha" && n == 1 ? "Sol" : "?";
}

void text_contracts() {
    const std::uint8_t sample[] = {0x82, 0xA0, 0xB1, 'A', 0x85, 0x40, 0x81};
    check(cp932_to_utf8(sample, sizeof sample) == u8"あｱA�@�", "cp932 replace semantics");
    check(expand_tags(u8"<cha1>さん", names, nullptr) == u8"Solさん", "cha tag");
    check(expand_tags("a<cha<tmp0>>b", numeric, nullptr) == "aSolb", "nested tag supplies the number");
    check(throws([] { expand_tags("a<cha<tmp0>>b", echo, nullptr); }), "non-numeric inner expansion rejected");
    check(expand_tags("x<par2>y<ite10>", echo, nullptr) == "x[par2]y[ite10]", "several tags");
    check(throws([] { expand_tags("<abc>", echo, nullptr); }), "tag without a number rejected");
    check(throws([] { expand_tags("<zzz1>", echo, nullptr); }), "unknown tag rejected");
    check(throws([] { expand_tags("<tmp0>", names, nullptr); }), "unresolvable state tag rejected");
    check(has_tags("a>b") && !has_tags("ab"), "tag detection");
}

Bytes ic_8x8(bool table, std::uint8_t cell) {
    Bytes b{'i', 'c', 0, 8, 0, 8, 2};
    b.insert(b.end(), {0, 0, 0, 30, 20, 10});           // BGR: index 1 = rgb(10, 20, 30)
    if (table) b.push_back(cell); else b.push_back(0xFF);
    // One 4bpp tile: row 0 = pixels 1,0,0,0,0,0,0,0; other rows empty.
    Bytes tile(32, 0);
    tile[0] = 0x10;
    b.insert(b.end(), tile.begin(), tile.end());
    return b;
}
Bytes picture_pack(const Bytes& picture, const Bytes& palette) {
    Bytes entry;
    be32(entry, 12); be32(entry, 12 + std::uint32_t(picture.size())); be32(entry, 12 + std::uint32_t(picture.size() + palette.size()));
    entry.insert(entry.end(), picture.begin(), picture.end());
    entry.insert(entry.end(), palette.begin(), palette.end());
    Bytes pack;
    be32(pack, 8); be32(pack, 8 + std::uint32_t(entry.size()));
    pack.insert(pack.end(), entry.begin(), entry.end());
    return pack;
}
void image_contracts() {
    const auto pack = picture_pack(ic_8x8(false, 0), {0, 0, 0, 200, 100, 50});
    check(pack_entry_count(pack) == 1, "pack entry count");
    check(pack_picture_kind(pack, 0) == PictureKind::ic, "ic picture kind");
    const auto base = pack_entry_image(pack, 0, 0);
    check(base && base->width == 8 && base->height == 8, "ic dimensions");
    check(base && base->pixels[0] == px(10, 20, 30, 255) && base->pixels[1] == 0, "BGR palette, index 0 transparent");
    const auto variant = pack_entry_image(pack, 0, 1);
    check(variant && variant->pixels[0] == px(200, 100, 50, 255), "RGB palette variant replaces colours");
    const auto flipped = pack_entry_image(picture_pack(ic_8x8(true, 0x80), {}), 0, 0);
    check(flipped && flipped->pixels[7] == px(10, 20, 30, 255) && flipped->pixels[0] == 0, "small-table horizontal flip");
    check(!pack_entry_image(pack, 1, 0) && !pack_entry_image(pack, -1, 0), "out-of-range entries are empty");
    Bytes broken = ic_8x8(false, 0);
    broken[3] = 9;                                       // width not a multiple of 8
    check(!pack_entry_image(picture_pack(broken, {}), 0, 0), "invalid ic rejected");

    Image canvas(1, 1, px(0, 0, 255, 255)), red(1, 1, px(255, 0, 0, 128));
    composite(canvas, red, 0, 0);
    check(canvas.pixels[0] == px(128, 0, 127, 255), "Pillow blend, half alpha over opaque");
    Image c2(1, 1, px(90, 40, 250, 240)), s2(1, 1, px(10, 200, 30, 77));
    composite(c2, s2, 0, 0);
    check(c2.pixels[0] == px(65, 90, 181, 245), "Pillow blend, translucent over translucent");
    Image c3(1, 1), s3(1, 1, px(5, 6, 7, 1));
    composite(c3, s3, 0, 0);
    check(c3.pixels[0] == px(5, 6, 7, 1), "Pillow blend over empty");
    Image clip(2, 2);
    composite(clip, Image(4, 4, px(1, 1, 1, 255)), -3, -3);
    check(clip.pixels[0] == px(1, 1, 1, 255) && clip.pixels[1] == 0, "composite clips at canvas edges");
}

Bytes animation_blob() {
    // images @6: 1 image, ids; sprites @10: 1 sprite (0, 0, 2, 1); anims @15: one sequence.
    Bytes b;
    be16(b, 6); be16(b, 10); be16(b, 15);
    b.insert(b.end(), {1, 1}); be16(b, 7);
    b.insert(b.end(), {1, 0, 0, 2, 1});
    b.push_back(1); be16(b, 3);                         // one anim, at +3 from the anims block
    b.insert(b.end(), {1, 0, 0}); be16(b, 5);           // anim: one frame at +5
    b.insert(b.end(), {3, 2});                          // duration 3, two parts
    b.insert(b.end(), {0x80 | 0x40 | 0x20 | 0x10, 0, 1, 2, 1, 255});   // sprite 0 at (1, 2), mirror, opaque
    b.push_back(1); be16(b, 0); be16(b, 0); b.insert(b.end(), {1, 1, 9, 8, 7});
    return b;
}
void animation_contracts() {
    const auto blob = animation_blob();
    const auto a = parse_animation(blob, 0);
    check(a.images.size() == 1 && a.images[0] == 7, "animation image ids");
    check(a.sprites.size() == 1 && a.sprites[0].w == 2 && a.sprites[0].h == 1, "animation sprites");
    check(a.anims.size() == 1 && a.anims[0].frames.size() == 1 && a.anims[0].frames[0].duration == 3, "animation frames");
    const auto& parts = a.anims[0].frames[0].parts;
    check(parts.size() == 2 && parts[0].x == 1 && parts[0].y == 2 && parts[0].attr == 1 && parts[1].kind == 1, "animation parts");
    Image sheet(2, 1);
    sheet.pixels = {px(1, 0, 0, 255), px(2, 0, 0, 255)};
    const auto frame = render_animation_frame(a, {{0, &sheet}}, 0, 0, 0, 0, 4, 4);
    check(frame.pixels[0] == px(9, 8, 7, 255), "fill part");
    check(frame.pixels[2 * 4 + 1] == px(2, 0, 0, 255) && frame.pixels[2 * 4 + 2] == px(1, 0, 0, 255), "mirrored sprite");
    check(render_animation_frame(a, {{0, &sheet}}, 5, 0, 0, 0, 4, 4).pixels[0] == 0, "missing animation draws nothing");
    Bytes bad = blob;
    bad[25] = 3;                                         // first part: kind 3
    check(throws([&] { parse_animation(bad, 0); }), "unknown part kind rejected");
    check(throws([&] { parse_animation(Bytes(blob.begin(), blob.begin() + 20), 0); }), "truncated animation rejected");
}

void map_contracts() {
    Bytes m(34, 0);
    m[5] = 3; m[6] = 0xFF; m[9] = 2; m[10] = 1;
    m[11] = 0; m[12] = 5;                                // bgm 5
    m[25] = 1; m[26] = 0;                                // entry
    m[33] = 0x11;                                        // flags: tile layer 0, bit 4
    m.push_back(2); m.push_back('A'); m.push_back('B');  // name
    m.insert(m.end(), {7, 9});                           // u8 tiles (one tileset)
    m.push_back(1); be16(m, 300); m.insert(m.end(), {4, 1, 0, 5, 5});   // one trigger
    const auto npc_at = m.size();
    m.push_back(1);
    Bytes record(60, 0); record[2] = 1; record[40] = 2;
    m.insert(m.end(), record.begin(), record.end());
    be16(m, 1); m.insert(m.end(), {3, 0x57, 1, 2});
    const std::uint32_t rel = std::uint32_t(npc_at - 4);
    for (int i = 0; i < 4; ++i) m[i] = std::uint8_t(rel >> (24 - 8 * i));
    const auto map = parse_map(m);
    check(map.width == 2 && map.height == 1 && map.name == "AB" && map.bgm == 5, "map header");
    check(map.tilesets[0] == 3 && map.tilesets[1] == -1, "signed tileset ids");
    check(map.layers[0] == std::vector<int>({7, 9}) && map.layers[1].empty(), "single-tileset u8 layer");
    check(map.triggers.size() == 1 && map.triggers[0].x1 == 1 && map.triggers[0].y1 == 0, "trigger clamped to map");
    check(map.npcs.size() == 1 && map.npcs[0].commands.size() == 1 && map.npcs[0].commands[0].size() == 3, "npc commands");
    check(map.end == m.size(), "record end");
    check(throws([&] { parse_map(Bytes(m.begin(), m.begin() + 38)); }), "truncated map rejected");

    Bytes capk;
    be32(capk, 4); be16(capk, 1); be32(capk, 0x1000020F); capk.insert(capk.end(), {0x80, 0, 1}); capk.insert(capk.end(), {9, 0x7F});
    const auto chips = parse_capk(capk, 0, 1);
    check(chips.tiles.size() == 1 && chips.tiles[0][0] == 256 && chips.tiles[0][1] == 0x0F, "capk id and pass bits");
    check(chips.tiles[0][3] == 0 && chips.tiles[0][4] == 1 && chips.tiles[0][10] == 1 && chips.tiles[0][2] == 1, "capk bit fields");
    check(chips.tiles[0][9] == 1 && chips.trailer[0] == 9 && chips.trailer[1] == 31 && chips.trailer[2] == 3, "capk high bits and trailer");
}

Bytes boot_with_sections(const std::vector<Bytes>& sections) {
    Bytes boot;
    std::uint32_t at = std::uint32_t(4 * (sections.size() + 1));
    for (const auto& s : sections) { be32(boot, at); at += std::uint32_t(s.size()); }
    be32(boot, at);
    for (const auto& s : sections) boot.insert(boot.end(), s.begin(), s.end());
    return boot;
}
void chapter_contracts() {
    std::vector<Bytes> sections(21);
    // §12 chip packs: skip 4, widths (1, 1, 2), one pack with one tileset id 5 of size N.
    const auto tile_entry = picture_pack(ic_8x8(false, 0), {});
    const Bytes tileset(tile_entry.begin() + 8, tile_entry.end());   // the cpk chunk is the entry itself
    sections[12] = {0, 0, 0, 0, 1, 1, 2, 1, 1, 5};
    be16(sections[12], unsigned(tileset.size()));
    sections[14] = {0, 1, 1, 'X', 1, 'Y'};
    Scratchpad sp;
    sp.app_data_version = 8;
    sp.resources.push_back({"boot_data.dat", 0, boot_with_sections(sections), true, {}});
    sp.resources.push_back({"cpk0.dat", 0, tileset, true, {}});
    const Chapter chapter(sp);
    check(chapter.section(14) == sections[14], "boot section bounds");
    const auto dir = pack_directory(chapter, 48);
    check(dir.size() == 1 && dir.at(5).pack == 0 && dir.at(5).size == tileset.size(), "chip pack directory");
    const auto image = tileset_image(chapter, 5, 0);
    check(image && image->pixels[0] == px(10, 20, 30, 255), "tileset from chip pack");
    check(!tileset_image(chapter, 6, 0) && !tileset_image(chapter, 255, 0), "unknown tileset is empty");
    const auto pairs = field_names(chapter);
    check(pairs.size() == 1 && pairs[0].first == "X" && pairs[0].second == "Y", "field name pairs");
    check(throws([&] { chapter.require("mpk0.dat"); }), "missing resource reported");
}

void panel_contracts() {
    const trainman::field::PanelFont font(read_local_file(std::filesystem::u8path(TRAINMAN_SOURCE_FONT), 8 * 1024 * 1024));
    check(font.measure("AB") == 12.0f && font.measure(u8"あ") == 12.0f, "PixelMplus advances");
    std::string long_line;
    for (int i = 0; i < 20; ++i) long_line += u8"あ";
    const auto lines = font.wrap(long_line + "\nz");
    check(lines.size() == 3 && font.measure(lines[0]) == 216.0f && lines[2] == "z", "wrap at 226 pixels");
    const auto panel = font.panel("A", 24);
    check(panel.width == 240 && panel.height == 24, "panel size");
    check(panel.pixels[0] == px(160, 181, 215, 255) && panel.pixels[240 * 12 + 120] == px(13, 24, 52, 240), "panel frame and fill");
    bool glyph = false;
    for (unsigned y = 5; y < 18; ++y) for (unsigned x = 7; x < 13; ++x) glyph |= panel.pixels[y * 240 + x] == 0xFFFFFFFFu;
    check(glyph, "glyph drawn inside the text origin");
}
void reference_contracts() {
    using namespace trainman::field;
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() /
        ("ft-reference-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(dir)) throw std::runtime_error("reference test directory unavailable");
    const Bytes red{137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,6,0,0,0,
                    31,21,196,137,0,0,0,13,73,68,65,84,120,156,99,248,207,192,240,31,0,5,0,1,255,
                    137,153,61,29,0,0,0,0,73,69,78,68,174,66,96,130};
    const auto png = dir / "sample file.png", link = dir / "123-1-0-4.ftref";
    std::ofstream(png, std::ios::binary).write(reinterpret_cast<const char*>(red.data()), red.size());
    auto receipt = [&](const char* decision) {
        std::ofstream(link, std::ios::binary) << "FTREF1 " << decision << " 123 1 0 4 " << crc32(red)
                                             << "\n" << png.u8string() << "\n";
    };
    NativeSceneReport report;
    Animation anim;
    anim.sprites.push_back({0, 0, 1, 1, 0});
    const Bytes empty{0,0,0,12, 0,0,0,12, 0,0,0,12};
    auto read = [&] { return field_sheet(empty, 1, 0, 4, anim, dir, 123, report); };
    check(!read(), "no receipt");
    receipt("pending");
    check(throws(read), "unreviewed rejected");
    receipt("reviewed");
    check(!field_sheet(empty, 1, 0, 4, anim, {}, 123, report), "opt-in required");
    check(!field_sheet(empty, 1, 0, 4, anim, dir, 124, report), "other scratchpad");
    auto native = picture_pack(ic_8x8(false, 0), {});
    // Insert an empty first entry so the native sheet occupies the reviewed slot.
    native.insert(native.begin(), 4, 0);
    native[3] = native[7] = 12;
    native[11] += 4;
    auto image = field_sheet(native, 1, 0, 4, anim, dir, 123, report);
    check(image && image->width == 8 && report.references_used.empty(), "native wins");
    image = read();
    check(image && image->pixels[0] == 0xffff0000u && report.references_used.size() == 1, "reviewed PNG");
    anim.sprites[0].w = 2;
    check(throws(read), "incompatible rectangle");
    anim.sprites[0].w = 1;
    std::ofstream(png, std::ios::binary) << "changed";
    check(throws(read), "changed PNG rejected");
    fs::remove(link);
    fs::remove(png);
    fs::remove(dir);
}

// Paletted GIF/BMP (Chapter1/Online monsters, jar UI bitmaps). The GIF is a synthetic
// 7x5 picture written by Pillow; BMPs are built here.
void indexed_contracts() {
    const unsigned char gif_bytes[] =
        "\x47\x49\x46\x38\x37\x61\x07\x00\x05\x00\x82\x00\x00\x00\x00\x00\xff\x00\x00\x00\xff\x00\x00\x00\xff\x0a"
        "\x14\x1e\x28\x32\x3c\x46\x50\x5a\x64\x6e\x78\x2c\x00\x00\x00\x00\x07\x00\x05\x00\x00\x08\x19\x00\x01\x0c"
        "\x30\x10\x80\xc0\x01\x01\x05\x04\x12\x34\x88\x50\x61\xc1\x83\x09\x07\x3e\x6c\x38\x30\x20\x00\x3b";
    Bytes gif(gif_bytes, gif_bytes + sizeof gif_bytes - 1);
    auto expected = [](unsigned x, unsigned y) { return (x * 3 + y * 5) % 8; };
    auto g = decode_gif(gif.data(), gif.size());
    bool same = g && g->width == 7 && g->height == 5 && g->palette.size() == 8;
    for (unsigned y = 0; same && y < 5; ++y)
        for (unsigned x = 0; x < 7; ++x) same = same && g->index[y * 7 + x] == expected(x, y);
    check(same, "GIF LZW indices and global palette");
    Bytes interlaced = gif;
    interlaced[46] |= 0x40;                                   // image descriptor flags
    g = decode_gif(interlaced.data(), interlaced.size());
    const unsigned order[5] = {0, 4, 2, 1, 3};                 // stream row r lands on order[r]
    same = bool(g);
    for (unsigned r = 0; same && r < 5; ++r)
        for (unsigned x = 0; x < 7; ++x) same = same && g->index[order[r] * 7 + x] == expected(x, r);
    check(same, "GIF interlaced row order");
    check(!decode_gif(gif.data(), 40), "truncated GIF rejected");
    Bytes bad = gif;
    bad[47] = 12;                                             // LZW minimum code size out of range
    check(!decode_gif(bad.data(), bad.size()), "bad LZW code size rejected");
    const auto rgba = render_indexed(*decode_gif(gif.data(), gif.size()));
    check(rgba.pixels[0] == px(0, 0, 0, 0) && rgba.pixels[1] == px(0, 0, 255, 255), "index 0 transparent, others opaque");

    // Pack entry: GIF picture + one RGB palette variant replacing the first colours.
    Bytes entry;
    be32(entry, 12); be32(entry, 12 + std::uint32_t(gif.size())); be32(entry, 12 + std::uint32_t(gif.size()) + 6);
    entry.insert(entry.end(), gif.begin(), gif.end());
    for (unsigned char c : {9, 9, 9, 1, 2, 3}) entry.push_back(c);
    Bytes pack;
    be32(pack, 8); be32(pack, 8 + std::uint32_t(entry.size()));
    pack.insert(pack.end(), entry.begin(), entry.end());
    check(pack_picture_kind(pack, 0) == PictureKind::gif, "GIF picture kind");
    const auto base = pack_entry_image(pack, 0, 0), variant = pack_entry_image(pack, 0, 1);
    check(base && base->pixels[3] == px(255, 0, 0, 255), "GIF pack entry decodes");
    check(variant && variant->pixels[3] == px(1, 2, 3, 255) && variant->pixels[1] == px(0, 0, 255, 255),
          "GIF palette variant replaces the first colours only");

    auto bmp = [](unsigned w, int h, unsigned bpp, std::uint32_t compression, const std::vector<unsigned>& rows) {
        const unsigned colors = 1u << bpp, stride = (w * bpp + 31) / 32 * 4;
        const unsigned hh = unsigned(h < 0 ? -h : h);
        Bytes b{'B', 'M'};
        auto le = [&](std::uint32_t v, int n) { for (int i = 0; i < n; ++i) b.push_back(std::uint8_t(v >> (8 * i))); };
        le(0, 4); le(0, 4); le(54 + 4 * colors, 4);
        le(40, 4); le(w, 4); le(std::uint32_t(h), 4); le(1, 2); le(bpp, 2); le(compression, 4);
        le(stride * hh, 4); le(0, 4); le(0, 4); le(0, 4); le(0, 4);
        for (unsigned i = 0; i < colors; ++i) { b.push_back(std::uint8_t(i)); b.push_back(std::uint8_t(2 * i)); b.push_back(std::uint8_t(3 * i)); b.push_back(0); }
        for (unsigned r = 0; r < hh; ++r) {
            Bytes row(stride, 0);
            for (unsigned x = 0; x < w; ++x) {
                const unsigned v = rows[r * w + x];
                if (bpp == 8) row[x] = std::uint8_t(v);
                else if (bpp == 4) row[x / 2] |= std::uint8_t(v << (x % 2 ? 0 : 4));
                else row[x / 8] |= std::uint8_t(v << (7 - x % 8));
            }
            b.insert(b.end(), row.begin(), row.end());
        }
        return b;
    };
    // Stored rows, bottom-up for positive heights: stored row 0 = image row h-1.
    const std::vector<unsigned> stored8 = {1, 2, 3, 4, 5, 6};
    auto b8 = bmp(3, 2, 8, 0, stored8);
    auto i8 = decode_bmp(b8.data(), b8.size());
    check(i8 && i8->index == std::vector<std::uint8_t>({4, 5, 6, 1, 2, 3}), "8-bit BMP bottom-up rows");
    check(i8 && i8->palette[2] == std::array<std::uint8_t, 3>{6, 4, 2}, "BMP BGRx palette");
    auto td = bmp(3, -2, 8, 0, stored8);
    auto itd = decode_bmp(td.data(), td.size());
    check(itd && itd->index == std::vector<std::uint8_t>({1, 2, 3, 4, 5, 6}), "top-down BMP");
    auto b4 = bmp(3, 1, 4, 0, {15, 0, 7});
    auto i4 = decode_bmp(b4.data(), b4.size());
    check(i4 && i4->index == std::vector<std::uint8_t>({15, 0, 7}), "4-bit BMP nibbles");
    auto b1 = bmp(9, 1, 1, 0, {1, 0, 1, 1, 0, 0, 0, 0, 1});
    auto i1 = decode_bmp(b1.data(), b1.size());
    check(i1 && i1->index == std::vector<std::uint8_t>({1, 0, 1, 1, 0, 0, 0, 0, 1}), "1-bit BMP bits");
    auto rle = bmp(3, 2, 8, 1, stored8);
    check(!decode_bmp(rle.data(), rle.size()), "compressed BMP rejected");
    check(!decode_bmp(b8.data(), b8.size() - 2), "truncated BMP rejected");
}
} // namespace

int main() {
    text_contracts();
    image_contracts();
    indexed_contracts();
    reference_contracts();
    animation_contracts();
    map_contracts();
    chapter_contracts();
    panel_contracts();
    if (failures) { std::cerr << failures << " native asset contract(s) failed\n"; return 1; }
    std::cout << "native asset contracts passed\n";
    return 0;
}
