// Bounded decoders for the paletted pictures the DoJa runtime loads besides `ic`:
// GIF87a/89a (Chapter1 / Online monsters in ene.dat, three jar GIFs) and uncompressed
// 1/4/8-bit BMP (jar icon_all.bmp, btl_system.bmp, matrix.bmp, se_logo.bmp).
// DoJa: setTransparentIndex(0) for every picture the game loads (FFOracle
// docs/formats/mobile_graphics.md §1). Only the first image of a GIF is used.
#include "trainman/mobile_assets.hpp"
#include <algorithm>

namespace trainman::doja::assets {
namespace {
constexpr unsigned max_side = 2048;

unsigned le16(const std::uint8_t* p) { return unsigned(p[0]) | unsigned(p[1]) << 8; }
std::uint32_t le32(const std::uint8_t* p) { return std::uint32_t(le16(p)) | std::uint32_t(le16(p + 2)) << 16; }

// GIF LZW (variable code width, clear/end codes, 4096-entry table).
bool lzw(const std::uint8_t* data, std::size_t size, unsigned min_bits, std::vector<std::uint8_t>& out,
         std::size_t limit) {
    if (min_bits < 2 || min_bits > 8) return false;
    const unsigned clear = 1u << min_bits, end = clear + 1;
    std::vector<std::uint16_t> prefix(4096);
    std::vector<std::uint8_t> suffix(4096), stack;
    stack.reserve(4096);
    for (unsigned i = 0; i < clear; ++i) { prefix[i] = 0xFFFF; suffix[i] = std::uint8_t(i); }
    unsigned bits = min_bits + 1, next = end + 1;
    int previous = -1;
    std::uint8_t first = 0;
    std::uint32_t accumulator = 0;
    unsigned have = 0;
    std::size_t p = 0;
    while (out.size() < limit) {
        while (have < bits) {
            if (p >= size) return true;                          // data ran out: keep what we have
            accumulator |= std::uint32_t(data[p++]) << have;
            have += 8;
        }
        const unsigned code = accumulator & ((1u << bits) - 1);
        accumulator >>= bits;
        have -= bits;
        if (code == clear) { bits = min_bits + 1; next = end + 1; previous = -1; continue; }
        if (code == end) return true;
        if (previous < 0) {
            if (code >= clear) return false;
            out.push_back(std::uint8_t(code));
            previous = int(code);
            first = std::uint8_t(code);
            continue;
        }
        unsigned walk = code;
        stack.clear();
        if (code >= next) {
            if (code != next) return false;
            stack.push_back(first);
            walk = unsigned(previous);
        }
        while (walk >= clear) {
            if (walk >= 4096 || stack.size() >= 4096) return false;
            stack.push_back(suffix[walk]);
            walk = prefix[walk];
        }
        first = suffix[walk];
        stack.push_back(first);
        for (auto it = stack.rbegin(); it != stack.rend() && out.size() < limit; ++it) out.push_back(*it);
        if (next < 4096) {
            prefix[next] = std::uint16_t(previous);
            suffix[next] = first;
            ++next;
            if (next == (1u << bits) && bits < 12) ++bits;
        }
        previous = int(code);
    }
    return true;
}
}  // namespace

std::optional<IndexedImage> decode_gif(const std::uint8_t* d, std::size_t size) {
    if (size < 13 || std::string(reinterpret_cast<const char*>(d), 3) != "GIF") return std::nullopt;
    IndexedImage img;
    img.width = le16(d + 6);
    img.height = le16(d + 8);
    if (!img.width || !img.height || img.width > max_side || img.height > max_side) return std::nullopt;
    const unsigned flags = d[10];
    std::size_t p = 13;
    std::vector<std::array<std::uint8_t, 3>> global;
    if (flags & 0x80) {
        const unsigned n = 2u << (flags & 7);
        if (p + 3 * n > size) return std::nullopt;
        for (unsigned i = 0; i < n; ++i) global.push_back({d[p + 3 * i], d[p + 3 * i + 1], d[p + 3 * i + 2]});
        p += 3 * n;
    }
    img.index.assign(std::size_t(img.width) * img.height, 0);   // background: index 0 (transparent)
    img.palette = global;
    while (p < size) {
        const unsigned block = d[p++];
        if (block == 0x3B) break;
        if (block == 0x21) {                                       // extension: skip sub-blocks
            if (p >= size) return std::nullopt;
            ++p;
            while (p < size && d[p]) p += std::size_t(d[p]) + 1;
            if (p >= size) return std::nullopt;
            ++p;
            continue;
        }
        if (block != 0x2C || p + 9 > size) return std::nullopt;
        const unsigned x = le16(d + p), y = le16(d + p + 2), w = le16(d + p + 4), h = le16(d + p + 6);
        const unsigned image_flags = d[p + 8];
        p += 9;
        if (image_flags & 0x80) {                                  // local colour table
            const unsigned n = 2u << (image_flags & 7);
            if (p + 3 * n > size) return std::nullopt;
            img.palette.clear();
            for (unsigned i = 0; i < n; ++i) img.palette.push_back({d[p + 3 * i], d[p + 3 * i + 1], d[p + 3 * i + 2]});
            p += 3 * n;
        }
        if (p >= size || !w || !h || w > max_side || h > max_side) return std::nullopt;
        const unsigned min_bits = d[p++];
        Bytes data;
        while (p < size && d[p]) {
            const std::size_t n = d[p];
            if (p + 1 + n > size) return std::nullopt;
            data.insert(data.end(), d + p + 1, d + p + 1 + n);
            p += n + 1;
        }
        std::vector<std::uint8_t> pixels;
        if (!lzw(data.data(), data.size(), min_bits, pixels, std::size_t(w) * h)) return std::nullopt;
        pixels.resize(std::size_t(w) * h, 0);
        std::vector<unsigned> rows(h);
        if (image_flags & 0x40) {                                  // interlaced row order
            unsigned r = 0;
            for (unsigned start : {0u, 4u, 2u, 1u}) {
                const unsigned step = start == 0 ? 8 : start == 4 ? 8 : start == 2 ? 4 : 2;
                for (unsigned row = start; row < h; row += step) rows[r++] = row;
            }
        } else {
            for (unsigned row = 0; row < h; ++row) rows[row] = row;
        }
        for (unsigned r = 0; r < h; ++r)
            for (unsigned c = 0; c < w; ++c) {
                const unsigned tx = x + c, ty = y + rows[r];
                if (tx < img.width && ty < img.height)
                    img.index[std::size_t(ty) * img.width + tx] = pixels[std::size_t(r) * w + c];
            }
        return img;                                                // first image only
    }
    return std::nullopt;
}

std::optional<IndexedImage> decode_bmp(const std::uint8_t* d, std::size_t size) {
    if (size < 54 || d[0] != 'B' || d[1] != 'M') return std::nullopt;
    const std::uint32_t offset = le32(d + 10), header = le32(d + 14);
    if (header < 40 || 14 + std::size_t(header) > size) return std::nullopt;
    const std::int32_t w = std::int32_t(le32(d + 18)), raw_h = std::int32_t(le32(d + 22));
    const unsigned bpp = le16(d + 28);
    const std::uint32_t compression = le32(d + 30), used = le32(d + 46);
    if (compression != 0 || (bpp != 1 && bpp != 4 && bpp != 8)) return std::nullopt;
    const bool top_down = raw_h < 0;
    const std::int64_t h = top_down ? -std::int64_t(raw_h) : raw_h;
    if (w <= 0 || h <= 0 || w > std::int32_t(max_side) || h > max_side) return std::nullopt;
    IndexedImage img;
    img.width = unsigned(w);
    img.height = unsigned(h);
    const unsigned colors = used ? used : 1u << bpp;
    if (colors > 256) return std::nullopt;
    const std::size_t table = 14 + std::size_t(header);
    if (table + 4 * std::size_t(colors) > size) return std::nullopt;
    for (unsigned i = 0; i < colors; ++i)
        img.palette.push_back({d[table + 4 * i + 2], d[table + 4 * i + 1], d[table + 4 * i]});   // BGRx
    const std::size_t stride = (std::size_t(w) * bpp + 31) / 32 * 4;
    if (offset > size || stride * h > size - offset) return std::nullopt;
    img.index.resize(std::size_t(w) * h);
    for (unsigned y = 0; y < img.height; ++y) {
        const std::uint8_t* row = d + offset + stride * (top_down ? y : img.height - 1 - y);
        for (unsigned x = 0; x < img.width; ++x) {
            unsigned v;
            if (bpp == 8) v = row[x];
            else if (bpp == 4) v = (row[x / 2] >> (x % 2 ? 0 : 4)) & 15;
            else v = (row[x / 8] >> (7 - x % 8)) & 1;
            img.index[std::size_t(y) * img.width + x] = std::uint8_t(v);
        }
    }
    return img;
}

std::optional<IndexedImage> decode_indexed(const std::uint8_t* data, std::size_t size) {
    if (size >= 3 && data[0] == 'G' && data[1] == 'I' && data[2] == 'F') return decode_gif(data, size);
    if (size >= 2 && data[0] == 'B' && data[1] == 'M') return decode_bmp(data, size);
    return std::nullopt;
}

void apply_palette_variant(IndexedImage& image, const std::uint8_t* rgb, std::size_t size) {
    const std::size_t n = std::min(image.palette.size(), size / 3);
    for (std::size_t i = 0; i < n; ++i) image.palette[i] = {rgb[3 * i], rgb[3 * i + 1], rgb[3 * i + 2]};
}

Image render_indexed(const IndexedImage& image) {
    Image out(image.width, image.height, 0);
    for (std::size_t i = 0; i < image.index.size(); ++i) {
        const unsigned v = image.index[i];
        const auto c = v < image.palette.size() ? image.palette[v] : std::array<std::uint8_t, 3>{0, 0, 0};
        // setTransparentIndex(0): alpha 0, colour kept (as FFOracle's Pillow-based entry_image).
        out.pixels[i] = (v ? 0xFF000000u : 0u) | std::uint32_t(c[0]) << 16 | std::uint32_t(c[1]) << 8 | c[2];
    }
    return out;
}
}  // namespace trainman::doja::assets
