#pragma once
#include "trainman/mobile_import.hpp"
#include <array>
#include <map>
#include <optional>

// Native readers for recovered DoJa chapter resources. Layouts follow FFOracle's
// jar-verified Mobile models (ffd/mobile/tables.py, maps.py, images.py, anim.py,
// field_chara.py, text.py). Contract doja/assets/native-decode-v1, evidence M-ASSET:
// agreement with those models on the supplied dumps, not original-runtime execution.
namespace trainman::doja::assets {

[[noreturn]] void fail(const std::string& reason);

// ---- text -----------------------------------------------------------------------
// CP932 bytes -> UTF-8. Undecodable sequences become U+FFFD, as Python's "replace".
std::string cp932_to_utf8(const std::uint8_t* data, std::size_t size);
Bytes utf8_to_cp932(const std::string& text);      // what cp932 lacks is left out
// Tag expansion of j.a(String) (class_20.method_1052/1053/1047). The resolver
// receives the first tag name found in the body (tmp, cha, par, ...) and its number.
using TagResolver = std::string (*)(const std::string& tag, long number, const void* context);
std::string expand_tags(const std::string& utf8, TagResolver, const void* context);
bool has_tags(const std::string& utf8);

// ---- chapter ----------------------------------------------------------------------
class Chapter {
public:
    explicit Chapter(Scratchpad scratchpad);
    const Bytes* find(const std::string& name) const;
    const Bytes& require(const std::string& name) const;
    std::uint8_t app_data_version() const { return scratchpad_.app_data_version; }
    std::uint8_t chapter_id() const { return scratchpad_.chapter_id; }   // j.field_931
    // boot_data section idx (method_940): TOC[idx] .. TOC[idx + 1], bounds-checked.
    Bytes section(unsigned index) const;
private:
    Scratchpad scratchpad_;
    std::map<std::string, const Resource*> index_;
};

struct PackLocation { unsigned pack = 0; std::size_t offset = 0, size = 0; };
// boot_data §9 (map packs, method_1117) and §12 (chip packs, method_1143).
std::map<int, PackLocation> pack_directory(const Chapter&, unsigned toc_offset);

// ---- maps -----------------------------------------------------------------------------
struct Trigger { int id = 0, type = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0; };
struct MapNpc { std::array<std::uint8_t, 60> record{}; std::vector<Bytes> commands; };
struct MapRecord {
    std::size_t npc_offset = 0;
    bool show_name = false;
    std::array<int, 2> tilesets{-1, -1}, palettes{0, 0};
    unsigned width = 0, height = 0;
    int bgm = 0;
    std::int32_t flags_a = 0, flags = 0;
    std::array<std::uint8_t, 4> entry{};
    std::string name;                                   // UTF-8
    std::array<std::vector<int>, 2> layers;             // empty when absent
    std::array<std::vector<std::uint8_t>, 2> attributes;
    std::vector<Trigger> triggers;
    std::vector<MapNpc> npcs;
    std::size_t end = 0;
};
Bytes map_bytes(const Chapter&, int map_id);             // empty when absent
MapRecord parse_map(const Bytes& record);
// capk.dat record of one tileset: per tile the eleven words of method_190.
struct ChipSet { std::vector<std::array<std::int32_t, 11>> tiles; std::array<int, 4> trailer{}; };
ChipSet parse_capk(const Bytes& capk, int tileset, int slot);

// ---- tables ---------------------------------------------------------------------------
struct Member { std::string name; int sheet = 0, palette = 0, record = 0; };
std::vector<Member> chara_set_members(const Bytes& chara_set);
std::vector<std::pair<std::string, std::string>> field_names(const Chapter&);   // §14 pairs
std::vector<std::string> system_messages(const Bytes& sysmes);                   // jar sysmes.dat

// ---- images ---------------------------------------------------------------------------
// Straight (not premultiplied) RGBA, one 0xAARRGGBB word per pixel.
struct Image {
    unsigned width = 0, height = 0;
    std::vector<std::uint32_t> pixels;
    Image() = default;
    Image(unsigned w, unsigned h, std::uint32_t fill = 0);
};
enum class PictureKind { none, ic, gif, bmp };
// Mobile picture packs (class_2.method_45..47): offset table of entries; an entry is an
// offset table of subs (0 = picture, 1.. = RGB palettes); "PK" entries hold member "0".
std::size_t pack_entry_count(const Bytes& pack);
bool pack_entry_present(const Bytes& pack, int entry);
PictureKind pack_picture_kind(const Bytes& pack, int entry);
// images.entry_image(pack, entry, variant): ic, GIF (Chapter1/Online monsters) and BMP
// entries; a palette variant replaces the first colours; index 0 is transparent.
std::optional<Image> pack_entry_image(const Bytes& pack, int entry, int variant = 0);

// Paletted GIF (first image, LZW) and uncompressed 1/4/8-bit BMP, bounded (sides <= 2048).
struct IndexedImage {
    unsigned width = 0, height = 0;
    std::vector<std::uint8_t> index;
    std::vector<std::array<std::uint8_t, 3>> palette;   // RGB
};
std::optional<IndexedImage> decode_gif(const std::uint8_t* data, std::size_t size);
std::optional<IndexedImage> decode_bmp(const std::uint8_t* data, std::size_t size);
std::optional<IndexedImage> decode_indexed(const std::uint8_t* data, std::size_t size);
void apply_palette_variant(IndexedImage&, const std::uint8_t* rgb, std::size_t size);
// DoJa setTransparentIndex(0): index 0 transparent, others opaque palette colours.
Image render_indexed(const IndexedImage&);
// A picture slot as class_2.method_45 loads it: the indices, the picture's palette (variant
// applied) and the number of entries the jar's palette effects work on (field_26[640 + slot]).
struct PalettedImage {
    IndexedImage image;
    unsigned jar_colours = 0;
    bool ic = false;               // ic: index 0 and indices outside the palette are transparent
};
std::optional<PalettedImage> pack_entry_paletted(const Bytes& pack, int entry, int variant = 0);
// Renders with the live DoJa palette (ARGB entries; null: the picture's own), with the same
// rules as pack_entry_image.
Image render_paletted(const PalettedImage&, const std::vector<std::int32_t>* live = nullptr);
// tilesets.parser.MobileTilesetResolver.get(entry, palette) for cpk tilesets.
std::optional<Image> tileset_image(const Chapter&, int entry, int palette);
// The same tileset as a picture slot (class_2.method_45): indices, palette and the jar's n.
std::optional<PalettedImage> tileset_paletted(const Chapter&, int entry, int palette);
// Pillow Image.alpha_composite arithmetic, clipped at the canvas edges.
void composite(Image& canvas, const Image& source, int x, int y);
void composite_region(Image& canvas, const Image& source, int sx, int sy, int w, int h, int x, int y);

// ---- class_18 animations ----------------------------------------------------------
struct AnimPart { int kind = 0, x = 0, y = 0, sprite = 0, attr = 0, alpha = 255, w = 0, h = 0;
                  std::uint8_t r = 0, g = 0, b = 0; };
struct AnimFrame { int duration = 0; std::vector<AnimPart> parts; };
struct AnimSequence { int loop_from = 0, loop_to = 0; std::vector<AnimFrame> frames; };
struct Sprite { int x = 0, y = 0, w = 0, h = 0, slot = 0; };
struct Animation { std::vector<int> images; std::vector<Sprite> sprites; std::vector<AnimSequence> anims; };
Animation parse_animation(const Bytes& data, std::size_t offset);
Animation field_animation_record(const Chapter&, int record);          // boot §19 record k
// anim.render_frame with images keyed by slot, onto a transparent canvas.
Image render_animation_frame(const Animation&, const std::map<int, const Image*>& images,
    int anim, int frame, int origin_x, int origin_y, unsigned width, unsigned height);

} // namespace trainman::doja::assets
