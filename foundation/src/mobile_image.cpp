#include "trainman/mobile_assets.hpp"
#include <algorithm>

namespace trainman::doja::assets {
namespace {
std::uint32_t u32(const Bytes& d, std::size_t p) {
    if (p > d.size() || d.size() - p < 4) fail("truncated_picture");
    return std::uint32_t(d[p]) << 24 | std::uint32_t(d[p + 1]) << 16 | std::uint32_t(d[p + 2]) << 8 | d[p + 3];
}
int s16(const Bytes& d, std::size_t p) {
    if (p > d.size() || d.size() - p < 2) fail("truncated_animation");
    const int v = d[p] << 8 | d[p + 1];
    return v >= 32768 ? v - 65536 : v;
}
int byte_at(const Bytes& d, std::size_t p) {
    if (p >= d.size()) fail("truncated_animation");
    return d[p];
}
std::uint32_t rgba(unsigned r, unsigned g, unsigned b, unsigned a) { return a << 24 | r << 16 | g << 8 | b; }
using Palette = std::vector<std::array<std::uint8_t, 3>>;

struct Ic {
    unsigned width = 0, height = 0, colors = 0;
    Palette palette;
    struct Cell { unsigned tile; bool hflip, vflip; };
    std::vector<Cell> cells;
    std::size_t data = 0, tile_bytes = 0;
};
// ffd.images.ic.parse_ic; nullopt where FFOracle returns None.
std::optional<Ic> parse_ic(const Bytes& buf, std::size_t off) {
    if (off + 7 > buf.size() || buf[off] != 'i' || buf[off + 1] != 'c') return std::nullopt;
    Ic ic;
    ic.width = buf[off + 2] << 8 | buf[off + 3];
    ic.height = buf[off + 4] << 8 | buf[off + 5];
    ic.colors = buf[off + 6];
    if (ic.width < 8 || ic.width > 1024 || ic.height < 8 || ic.height > 1024 || ic.colors < 1 ||
        ic.width % 8 || ic.height % 8) return std::nullopt;
    const std::size_t pal = off + 7;
    if (pal + ic.colors * 3 > buf.size()) return std::nullopt;
    for (unsigned i = 0; i < ic.colors; ++i)
        ic.palette.push_back({buf[pal + 3 * i + 2], buf[pal + 3 * i + 1], buf[pal + 3 * i]});   // BGR
    std::size_t p = pal + ic.colors * 3;
    if (p >= buf.size()) return std::nullopt;
    const unsigned flag = buf[p++];
    const std::size_t cells = std::size_t(ic.width / 8) * (ic.height / 8);
    if (flag == 0xFF) {
        for (std::size_t i = 0; i < cells; ++i) ic.cells.push_back({unsigned(i), false, false});
    } else {
        --p;
        const bool large = ic.width * ic.height >= 4096;
        for (std::size_t i = 0; i < cells; ++i) {
            if (large) {
                if (p + 2 > buf.size()) return std::nullopt;
                const unsigned v = buf[p] << 8 | buf[p + 1];
                p += 2;
                ic.cells.push_back({v & 0x3FFF, (v & 0x8000) != 0, (v & 0x4000) != 0});
            } else {
                if (p >= buf.size()) return std::nullopt;
                const unsigned v = buf[p++];
                ic.cells.push_back({v & 0x3F, (v & 0x80) != 0, (v & 0x40) != 0});
            }
        }
    }
    ic.data = p;
    ic.tile_bytes = ic.colors <= 16 ? 32 : 64;
    return ic;
}
// ffd.images.ic.render_ic: indices outside the palette and index 0 are transparent.
std::vector<std::uint8_t> ic_indices(const Ic& ic, const Bytes& src) {
    const unsigned w = ic.width, h = ic.height, tiles_w = w / 8;
    std::vector<std::uint8_t> index(std::size_t(w) * h, 0);
    const std::size_t per_row = ic.tile_bytes == 32 ? 4 : 8;
    for (std::size_t cell = 0; cell < ic.cells.size(); ++cell) {
        const auto& c = ic.cells[cell];
        const unsigned tc = unsigned(cell % tiles_w), tr = unsigned(cell / tiles_w);
        const std::size_t base = ic.data + ic.tile_bytes * c.tile;
        for (unsigned row = 0; row < 8; ++row) {
            const unsigned src_row = c.vflip ? 7 - row : row;
            const std::size_t roff = base + src_row * per_row;
            const unsigned dy = tr * 8 + row, dxb = tc * 8;
            if (dy >= h) continue;
            if (ic.tile_bytes == 32) {
                for (unsigned bi = 0; bi < 4; ++bi) {
                    if (roff + bi >= src.size()) break;
                    const unsigned b = src[roff + bi];
                    unsigned hi = b >> 4 & 15, lo = b & 15, px;
                    if (c.hflip) { std::swap(hi, lo); px = dxb + (6 - bi * 2); } else px = dxb + bi * 2;
                    if (px < w) index[std::size_t(dy) * w + px] = std::uint8_t(hi);
                    if (px + 1 < w) index[std::size_t(dy) * w + px + 1] = std::uint8_t(lo);
                }
            } else {
                for (unsigned k = 0; k < 8; ++k) {
                    if (roff + k >= src.size()) break;
                    const unsigned dx = dxb + (c.hflip ? 7 - k : k);
                    if (dx < w) index[std::size_t(dy) * w + dx] = src[roff + k];
                }
            }
        }
    }
    return index;
}
Image render_ic(const Ic& ic, const Bytes& src, const Palette& palette) {
    const auto index = ic_indices(ic, src);
    Image out(ic.width, ic.height);
    const std::size_t usable = std::min<std::size_t>(palette.size(), 256);
    for (std::size_t i = 0; i < index.size(); ++i) {
        const unsigned v = index[i];
        if (v == 0 || v >= usable) continue;
        out.pixels[i] = rgba(palette[v][0], palette[v][1], palette[v][2], 255);
    }
    return out;
}
// images.entry_blob: the raw entry, "PK" entries replaced by their member "0".
std::optional<Bytes> entry_blob(const Bytes& pack, int entry) {
    if (entry < 0 || std::size_t(entry) >= pack_entry_count(pack)) return std::nullopt;
    const auto a = u32(pack, 4 * std::size_t(entry)), b = u32(pack, 4 * std::size_t(entry) + 4);
    if (b <= a) return std::nullopt;
    if (b > pack.size()) fail("truncated_picture_pack");
    Bytes blob(pack.begin() + a, pack.begin() + b);
    if (blob.size() >= 2 && blob[0] == 'P' && blob[1] == 'K') {
        for (auto& member : read_zip(blob)) {
            if (member.name != "0") continue;
            if (!member.valid) fail("invalid_picture_archive");
            return std::move(member.data);
        }
        fail("picture_archive_without_member_0");
    }
    return blob;
}
std::vector<std::pair<std::size_t, std::size_t>> subs(const Bytes& blob) {
    const std::size_t n = u32(blob, 0) / 4;
    if (n > blob.size() / 4) fail("invalid_picture_entry");
    std::vector<std::size_t> offs;
    for (std::size_t k = 0; k < n; ++k) offs.push_back(u32(blob, 4 * k));
    std::vector<std::pair<std::size_t, std::size_t>> out;
    for (std::size_t k = 0; k + 1 < n; ++k) out.emplace_back(offs[k], offs[k + 1]);
    return out;
}
// Pillow AlphaComposite.c (PRECISION_BITS 7), straight alpha.
std::uint32_t blend(std::uint32_t dst, std::uint32_t src) {
    const std::uint32_t sa = src >> 24;
    if (sa == 0) return dst;
    const std::uint32_t da = dst >> 24;
    const std::uint32_t outa255 = sa * 255 + da * (255 - sa);
    const std::uint32_t coef1 = sa * 255 * 255 * (1u << 7) / outa255;
    const std::uint32_t coef2 = 255 * (1u << 7) - coef1;
    auto div255 = [](std::uint32_t a) { return ((a >> 8) + a) >> 8; };
    auto channel = [&](unsigned shift) {
        const std::uint32_t t = (src >> shift & 255) * coef1 + (dst >> shift & 255) * coef2;
        return div255(t + (0x80u << 7)) >> 7;
    };
    return div255(outa255 + 0x80) << 24 | channel(16) << 16 | channel(8) << 8 | channel(0);
}
Image crop(const Image& src, int x, int y, int w, int h) {
    Image out(unsigned(std::max(w, 0)), unsigned(std::max(h, 0)));
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        const int sx = x + i, sy = y + j;
        if (sx >= 0 && sy >= 0 && unsigned(sx) < src.width && unsigned(sy) < src.height)
            out.pixels[std::size_t(j) * w + i] = src.pixels[std::size_t(sy) * src.width + sx];
    }
    return out;
}
// anim.transform: Pillow transpose ops for the eight method_842 corner mappings.
Image transform(const Image& in, int attr) {
    const unsigned w = in.width, h = in.height, op = unsigned(attr) & 7;
    if (op == 0) return in;
    const bool swap = op >= 4;
    Image out(swap ? h : w, swap ? w : h);
    for (unsigned y = 0; y < out.height; ++y) for (unsigned x = 0; x < out.width; ++x) {
        unsigned sx = 0, sy = 0;
        switch (op) {
            case 1: sx = w - 1 - x; sy = y; break;                 // FLIP_LEFT_RIGHT
            case 2: sx = x; sy = h - 1 - y; break;                 // FLIP_TOP_BOTTOM
            case 3: sx = w - 1 - x; sy = h - 1 - y; break;         // ROTATE_180
            case 4: sx = w - 1 - y; sy = x; break;                 // ROTATE_90 (counter-clockwise)
            case 5: sx = y; sy = h - 1 - x; break;                 // ROTATE_270 (clockwise)
            case 6: sx = y; sy = x; break;                         // TRANSPOSE
            default: sx = w - 1 - y; sy = h - 1 - x; break;        // TRANSVERSE
        }
        out.pixels[std::size_t(y) * out.width + x] = in.pixels[std::size_t(sy) * w + sx];
    }
    return out;
}
AnimFrame parse_frame(const Bytes& b, std::size_t p) {
    AnimFrame frame;
    frame.duration = byte_at(b, p);
    const int parts = byte_at(b, p + 1);
    p += 2;
    auto s8 = [](int v) { return v >= 128 ? v - 256 : v; };
    for (int n = 0; n < parts; ++n) {
        const int flags = byte_at(b, p++);
        AnimPart part;
        part.kind = flags & 3;
        if (part.kind == 0) {
            part.sprite = byte_at(b, p++);
            if (flags & 0x08) part.x = s8(byte_at(b, p++)) * 8;
            else if (flags & 0x80) part.x = s8(byte_at(b, p++));
            else { part.x = s16(b, p); p += 2; }
            if (flags & 0x04) part.y = s8(byte_at(b, p++)) * 8;
            else if (flags & 0x40) part.y = s8(byte_at(b, p++));
            else { part.y = s16(b, p); p += 2; }
            if (flags & 0x20) part.attr = byte_at(b, p++);
            if (flags & 0x10) part.alpha = byte_at(b, p++);
        } else if (part.kind == 1) {
            part.x = s16(b, p); part.y = s16(b, p + 2);
            part.w = byte_at(b, p + 4); part.h = byte_at(b, p + 5);
            part.r = std::uint8_t(byte_at(b, p + 6)); part.g = std::uint8_t(byte_at(b, p + 7));
            part.b = std::uint8_t(byte_at(b, p + 8));
            p += 9;
        } else fail("unsupported_animation_part");
        frame.parts.push_back(part);
    }
    return frame;
}
} // namespace

Image::Image(unsigned w, unsigned h, std::uint32_t fill) : width(w), height(h) {
    if (w > 4096 || h > 4096) fail("image_size_limit");
    pixels.assign(std::size_t(w) * h, fill);
}

std::size_t pack_entry_count(const Bytes& pack) {
    if (pack.size() < 4) return 0;
    const auto first = u32(pack, 0) / 4;
    return first == 0 ? 0 : std::min<std::size_t>(first - 1, pack.size() / 4 - 1);
}

bool pack_entry_present(const Bytes& pack, int entry) {
    if (entry < 0 || std::size_t(entry) >= pack_entry_count(pack)) return false;
    const auto offset = 4 * std::size_t(entry);
    // Unknown, malformed and unsupported entries still own their native slot.
    return u32(pack, offset) != u32(pack, offset + 4);
}

PictureKind pack_picture_kind(const Bytes& pack, int entry) {
    const auto blob = entry_blob(pack, entry);
    if (!blob) return PictureKind::none;
    const auto p = u32(*blob, 0);
    if (p + 2 <= blob->size() && (*blob)[p] == 'i' && (*blob)[p + 1] == 'c') return PictureKind::ic;
    if (p + 3 <= blob->size() && (*blob)[p] == 'G' && (*blob)[p + 1] == 'I' && (*blob)[p + 2] == 'F') return PictureKind::gif;
    if (p + 2 <= blob->size() && (*blob)[p] == 'B' && (*blob)[p + 1] == 'M') return PictureKind::bmp;
    return PictureKind::none;
}

std::optional<Image> pack_entry_image(const Bytes& pack, int entry, int variant) {
    const auto blob = entry_blob(pack, entry);
    if (!blob) return std::nullopt;
    const auto s = subs(*blob);
    if (s.empty() || s[0].second <= s[0].first) return std::nullopt;
    const auto p0 = s[0].first;
    if (p0 + 2 <= blob->size() && ((*blob)[p0] == 'G' || (*blob)[p0] == 'B') && (*blob)[p0] != 'i') {
        const std::size_t end = std::min(s[0].second, blob->size());
        auto indexed = decode_indexed(blob->data() + p0, end - p0);
        if (!indexed) return std::nullopt;
        if (variant > 0 && std::size_t(variant) < s.size() && s[variant].second > s[variant].first) {
            const auto a = s[variant].first, z = std::min(s[variant].second, blob->size());
            if (z > a) apply_palette_variant(*indexed, blob->data() + a, z - a);
        }
        return render_indexed(*indexed);
    }
    if (p0 + 2 > blob->size() || (*blob)[p0] != 'i' || (*blob)[p0 + 1] != 'c') return std::nullopt;
    auto ic = parse_ic(*blob, p0);
    if (!ic) return std::nullopt;
    Palette palette = ic->palette;
    if (variant > 0 && std::size_t(variant) < s.size() && s[variant].second > s[variant].first) {
        const auto a = s[variant].first, z = std::min(s[variant].second, blob->size());
        const std::size_t n = std::min<std::size_t>(ic->colors, z > a ? (z - a) / 3 : 0);
        for (std::size_t i = 0; i < n; ++i)
            palette[i] = {(*blob)[a + 3 * i], (*blob)[a + 3 * i + 1], (*blob)[a + 3 * i + 2]};   // RGB
    }
    return render_ic(*ic, *blob, palette);
}

std::optional<PalettedImage> pack_entry_paletted(const Bytes& pack, int entry, int variant) {
    const auto blob = entry_blob(pack, entry);
    if (!blob) return std::nullopt;
    const auto s = subs(*blob);
    if (s.empty() || s[0].second <= s[0].first) return std::nullopt;
    const auto p0 = s[0].first;
    const auto le32 = [&](std::size_t at) -> std::uint32_t {
        if (at + 4 > blob->size()) return 0;
        return std::uint32_t((*blob)[at]) | std::uint32_t((*blob)[at + 1]) << 8 | std::uint32_t((*blob)[at + 2]) << 16 | std::uint32_t((*blob)[at + 3]) << 24;
    };
    PalettedImage out;
    if (p0 + 2 <= blob->size() && ((*blob)[p0] == 'G' || (*blob)[p0] == 'B')) {
        const std::size_t end = std::min(s[0].second, blob->size());
        auto indexed = decode_indexed(blob->data() + p0, end - p0);
        if (!indexed) return std::nullopt;
        if (variant > 0 && std::size_t(variant) < s.size() && s[variant].second > s[variant].first) {
            const auto a = s[variant].first, z = std::min(s[variant].second, blob->size());
            if (z > a) apply_palette_variant(*indexed, blob->data() + a, z - a);
        }
        if ((*blob)[p0] == 'G') {                                        // class_2.method_45: the global table
            const unsigned flags = p0 + 10 < blob->size() ? (*blob)[p0 + 10] : 0;
            out.jar_colours = (flags & 128) ? 1u << ((flags & 7) + 1) : 0;
        } else {                                                         // method_51: biClrUsed (header <= 12: none)
            out.jar_colours = le32(p0 + 14) <= 12 ? 0 : le32(p0 + 46);
        }
        out.image = std::move(*indexed);
        return out;
    }
    if (p0 + 2 > blob->size() || (*blob)[p0] != 'i' || (*blob)[p0 + 1] != 'c') return std::nullopt;
    auto ic = parse_ic(*blob, p0);
    if (!ic) return std::nullopt;
    Palette palette = ic->palette;
    if (variant > 0 && std::size_t(variant) < s.size() && s[variant].second > s[variant].first) {
        const auto a = s[variant].first, z = std::min(s[variant].second, blob->size());
        const std::size_t n = std::min<std::size_t>(ic->colors, z > a ? (z - a) / 3 : 0);
        for (std::size_t i = 0; i < n; ++i)
            palette[i] = {(*blob)[a + 3 * i], (*blob)[a + 3 * i + 1], (*blob)[a + 3 * i + 2]};
    }
    out.ic = true;
    out.jar_colours = std::min(255u, ic->colors);                       // method_52's BMP: biClrUsed 255, capped at nc
    out.image.width = ic->width;
    out.image.height = ic->height;
    out.image.index = ic_indices(*ic, *blob);
    out.image.palette.assign(palette.begin(), palette.end());
    return out;
}

Image render_paletted(const PalettedImage& p, const std::vector<std::int32_t>* live) {
    Image out(p.image.width, p.image.height, 0);
    const std::size_t n = live ? live->size() : p.image.palette.size();
    const std::size_t usable = p.ic ? std::min<std::size_t>(n, 256) : n;
    for (std::size_t i = 0; i < p.image.index.size(); ++i) {
        const unsigned v = p.image.index[i];
        std::uint32_t c = 0;
        if (v < usable) {
            if (live) c = std::uint32_t((*live)[v]) & 0xFFFFFFu;
            else { const auto& e = p.image.palette[v]; c = std::uint32_t(e[0]) << 16 | std::uint32_t(e[1]) << 8 | e[2]; }
        } else if (p.ic) continue;                                       // ic: outside the palette = transparent
        if (p.ic && v == 0) continue;
        out.pixels[i] = (v ? 0xFF000000u : 0u) | c;
    }
    return out;
}

std::optional<Image> tileset_image(const Chapter& chapter, int entry, int palette_index) {
    if (entry == 255) return std::nullopt;
    const auto directory = pack_directory(chapter, 48);
    const auto it = directory.find(entry);
    if (it == directory.end()) return std::nullopt;
    const auto* cpk = chapter.find("cpk" + std::to_string(it->second.pack) + ".dat");
    if (!cpk) return std::nullopt;
    const std::size_t off = std::min(it->second.offset, cpk->size());
    const std::size_t size = it->second.size;
    const Bytes chunk(cpk->begin() + off, cpk->begin() + std::min(off + size, cpk->size()));
    if (chunk.size() < 4) return std::nullopt;
    const auto first = u32(chunk, 0);
    if (first == 0 || first % 4 || first > chunk.size()) return std::nullopt;
    const std::size_t n_sub = first / 4;
    if (!(first + 2 <= chunk.size() && chunk[first] == 'i' && chunk[first + 1] == 'c')) {
        if (first == 8 && chunk.size() >= 10 && chunk[8] == 'i' && chunk[9] == 'c') {
            const auto ic = parse_ic(chunk, 8);
            if (!ic) return std::nullopt;
            return render_ic(*ic, chunk, ic->palette);
        }
        return std::nullopt;
    }
    const auto ic = parse_ic(chunk, first);
    if (!ic) return std::nullopt;
    Palette pal = ic->palette;
    if (palette_index > 0 && std::size_t(palette_index) < n_sub) {
        const auto rel = u32(chunk, std::size_t(palette_index) * 4);
        const std::size_t next = std::size_t(palette_index) + 1 < n_sub
            ? u32(chunk, (std::size_t(palette_index) + 1) * 4) : size;
        if (0 < rel && rel < next && next <= size && next - rel >= ic->colors * 3 &&
            rel + ic->colors * 3 <= chunk.size())
            for (unsigned i = 0; i < ic->colors; ++i)
                pal[i] = {chunk[rel + 3 * i], chunk[rel + 3 * i + 1], chunk[rel + 3 * i + 2]};
    }
    return render_ic(*ic, chunk, pal);
}

std::optional<PalettedImage> tileset_paletted(const Chapter& chapter, int entry, int palette_index) {
    if (entry == 255) return std::nullopt;
    const auto directory = pack_directory(chapter, 48);
    const auto it = directory.find(entry);
    if (it == directory.end()) return std::nullopt;
    const auto* cpk = chapter.find("cpk" + std::to_string(it->second.pack) + ".dat");
    if (!cpk) return std::nullopt;
    const std::size_t off = std::min(it->second.offset, cpk->size());
    const std::size_t size = it->second.size;
    const Bytes chunk(cpk->begin() + off, cpk->begin() + std::min(off + size, cpk->size()));
    if (chunk.size() < 4) return std::nullopt;
    const auto first = u32(chunk, 0);
    if (first == 0 || first % 4 || first > chunk.size()) return std::nullopt;
    const std::size_t n_sub = first / 4;
    std::size_t at = first;
    if (!(first + 2 <= chunk.size() && chunk[first] == 'i' && chunk[first + 1] == 'c')) {
        if (!(first == 8 && chunk.size() >= 10 && chunk[8] == 'i' && chunk[9] == 'c')) return std::nullopt;
        at = 8;
    }
    const auto ic = parse_ic(chunk, at);
    if (!ic) return std::nullopt;
    Palette pal = ic->palette;
    if (at == first && palette_index > 0 && std::size_t(palette_index) < n_sub) {   // as tileset_image
        const auto rel = u32(chunk, std::size_t(palette_index) * 4);
        const std::size_t next = std::size_t(palette_index) + 1 < n_sub
            ? u32(chunk, (std::size_t(palette_index) + 1) * 4) : size;
        if (0 < rel && rel < next && next <= size && next - rel >= ic->colors * 3 &&
            rel + ic->colors * 3 <= chunk.size())
            for (unsigned i = 0; i < ic->colors; ++i)
                pal[i] = {chunk[rel + 3 * i], chunk[rel + 3 * i + 1], chunk[rel + 3 * i + 2]};
    }
    PalettedImage out;
    out.ic = true;
    out.jar_colours = std::min(255u, ic->colors);                         // method_52's BMP, as pack_entry_paletted
    out.image.width = ic->width;
    out.image.height = ic->height;
    out.image.index = ic_indices(*ic, chunk);
    out.image.palette.assign(pal.begin(), pal.end());
    return out;
}

void composite_region(Image& canvas, const Image& src, int sx, int sy, int w, int h, int x, int y) {
    for (int j = 0; j < h; ++j) {
        const int ty = y + j, fy = sy + j;
        if (ty < 0 || unsigned(ty) >= canvas.height) continue;
        for (int i = 0; i < w; ++i) {
            const int tx = x + i, fx = sx + i;
            if (tx < 0 || unsigned(tx) >= canvas.width) continue;
            std::uint32_t s = 0;
            if (fx >= 0 && fy >= 0 && unsigned(fx) < src.width && unsigned(fy) < src.height)
                s = src.pixels[std::size_t(fy) * src.width + fx];
            auto& d = canvas.pixels[std::size_t(ty) * canvas.width + tx];
            d = blend(d, s);
        }
    }
}
void composite(Image& canvas, const Image& src, int x, int y) {
    composite_region(canvas, src, 0, 0, int(src.width), int(src.height), x, y);
}

Animation parse_animation(const Bytes& d, std::size_t off) {
    Animation a;
    const std::size_t o_img = off + s16(d, off), o_spr = off + s16(d, off + 2), o_anm = off + s16(d, off + 4);
    const int n_img = byte_at(d, o_img);
    const bool has_ids = byte_at(d, o_img + 1) != 0;
    for (int k = 0; k < n_img; ++k) a.images.push_back(has_ids ? s16(d, o_img + 2 + 2 * k) : -1);
    const int n_spr = byte_at(d, o_spr);
    const std::size_t stride = n_img > 1 ? 5 : 4;
    for (int k = 0; k < n_spr; ++k) {
        const std::size_t p = o_spr + 1 + k * stride;
        a.sprites.push_back({byte_at(d, p), byte_at(d, p + 1), byte_at(d, p + 2), byte_at(d, p + 3),
                             n_img > 1 ? byte_at(d, p + 4) : 0});
    }
    const int n_anims = byte_at(d, o_anm);
    for (int k = 0; k < n_anims; ++k) {
        const std::size_t pa = o_anm + s16(d, o_anm + 1 + 2 * k);
        AnimSequence seq;
        seq.loop_from = byte_at(d, pa + 1);
        seq.loop_to = byte_at(d, pa + 2);
        const int frames = byte_at(d, pa);
        for (int f = 0; f < frames; ++f) seq.frames.push_back(parse_frame(d, pa + s16(d, pa + 3 + 2 * f)));
        a.anims.push_back(std::move(seq));
    }
    return a;
}

Animation field_animation_record(const Chapter& chapter, int record) {
    const Bytes section = chapter.section(19);
    const long index = long(record) * 4;
    if (index < 0 || std::size_t(index) + 4 > section.size()) fail("invalid_animation_record");
    const auto offset = std::int32_t(u32(section, std::size_t(index)));
    if (offset < 0) fail("invalid_animation_record");
    return parse_animation(section, std::size_t(offset));
}

Image render_animation_frame(const Animation& an, const std::map<int, const Image*>& images,
                             int anim, int frame, int ox, int oy, unsigned width, unsigned height) {
    Image canvas(width, height);
    if (anim < 0 || std::size_t(anim) >= an.anims.size() || an.anims[anim].frames.empty()) return canvas;
    const auto& frames = an.anims[anim].frames;
    const auto& fr = frames[std::size_t(std::min<long>(std::max(frame, 0), long(frames.size()) - 1))];
    for (const auto& pt : fr.parts) {
        const int a = 255 * pt.alpha / 255;
        if (pt.kind == 1) {
            int w = pt.w, h = pt.h;
            if (pt.attr & 4) std::swap(w, h);
            if (!w || !h) continue;
            Image box(unsigned(w), unsigned(h), rgba(pt.r, pt.g, pt.b, unsigned(a)));
            composite(canvas, box, std::max(0, pt.x + ox), std::max(0, pt.y + oy));
            continue;
        }
        if (pt.sprite < 0 || std::size_t(pt.sprite) >= an.sprites.size()) fail("invalid_animation_sprite");
        const auto& s = an.sprites[std::size_t(pt.sprite)];
        const auto it = images.find(s.slot);
        if (it == images.end() || !it->second || s.w <= 0 || s.h <= 0) continue;
        Image region = transform(crop(*it->second, s.x, s.y, s.w, s.h), pt.attr);
        if (a < 255)
            for (auto& px : region.pixels) px = (px & 0x00FFFFFFu) | (std::uint32_t((px >> 24) * unsigned(a) / 255) << 24);
        composite(canvas, region, pt.x + ox, pt.y + oy);
    }
    return canvas;
}
} // namespace trainman::doja::assets
