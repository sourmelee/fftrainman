#include <algorithm>
#include "trainman/native_scene.hpp"
#include <cmath>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../third_party/stb/stb_truetype.h"

namespace trainman::field {
using doja::assets::Image;
namespace {
// Decode UTF-8 produced by cp932_to_utf8; invalid input becomes U+FFFD.
std::vector<std::uint32_t> codepoints(const std::string& s) {
    std::vector<std::uint32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned c = static_cast<unsigned char>(s[i]);
        unsigned n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (!n || i + n > s.size()) { out.push_back(0xFFFD); ++i; continue; }
        std::uint32_t v = n == 1 ? c : c & (0x7F >> n);
        for (unsigned k = 1; k < n; ++k) v = v << 6 | (static_cast<unsigned char>(s[i + k]) & 63);
        out.push_back(v);
        i += n;
    }
    return out;
}
std::string encode(std::uint32_t c) {
    std::string out;
    if (c < 0x80) out += char(c);
    else if (c < 0x800) { out += char(0xC0 | c >> 6); out += char(0x80 | (c & 63)); }
    else if (c < 0x10000) { out += char(0xE0 | c >> 12); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
    else { out += char(0xF0 | c >> 18); out += char(0x80 | (c >> 12 & 63)); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
    return out;
}
constexpr std::uint32_t panel_fill = 240u << 24 | 13u << 16 | 24u << 8 | 52u;
constexpr std::uint32_t panel_edge = 255u << 24 | 160u << 16 | 181u << 8 | 215u;
} // namespace

struct PanelFont::Impl {
    doja::Bytes data;
    stbtt_fontinfo info{};
    float scale = 0;
    int ascent = 0;
};

PanelFont::PanelFont(doja::Bytes ttf) : impl_(new Impl) {
    impl_->data = std::move(ttf);
    const int offset = stbtt_GetFontOffsetForIndex(impl_->data.data(), 0);
    if (offset < 0 || !stbtt_InitFont(&impl_->info, impl_->data.data(), offset)) {
        delete impl_;
        throw std::runtime_error("invalid_font");
    }
    impl_->scale = stbtt_ScaleForMappingEmToPixels(&impl_->info, 12.0f);
    int ascent = 0, descent = 0, gap = 0;
    stbtt_GetFontVMetrics(&impl_->info, &ascent, &descent, &gap);
    impl_->ascent = int(std::ceil(float(ascent) * impl_->scale));       // FreeType rounds the ascender up
}
PanelFont::~PanelFont() { delete impl_; }

float PanelFont::measure(const std::string& utf8) const {
    float width = 0;
    for (auto c : codepoints(utf8)) {
        int advance = 0, bearing = 0;
        stbtt_GetCodepointHMetrics(&impl_->info, int(c), &advance, &bearing);
        width += std::round(float(advance) * impl_->scale);
    }
    return width;
}

void PanelFont::draw(Image& image, int x, int y, const std::string& utf8) const {
    float pen = float(x);
    for (auto c : codepoints(utf8)) {
        int advance = 0, bearing = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        stbtt_GetCodepointHMetrics(&impl_->info, int(c), &advance, &bearing);
        stbtt_GetCodepointBitmapBox(&impl_->info, int(c), impl_->scale, impl_->scale, &x0, &y0, &x1, &y1);
        const int w = x1 - x0, h = y1 - y0;
        if (w > 0 && h > 0 && w <= 64 && h <= 64) {
            std::vector<unsigned char> mask(std::size_t(w) * h);
            stbtt_MakeCodepointBitmap(&impl_->info, mask.data(), w, h, w, impl_->scale, impl_->scale, int(c));
            const int gx = int(pen) + x0, gy = y + impl_->ascent + y0;
            for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
                const int px = gx + i, py = gy + j;
                if (px < 0 || py < 0 || unsigned(px) >= image.width || unsigned(py) >= image.height) continue;
                // Pixel-font coverage is thresholded: crisp glyphs (ENHANCEMENT, see FIELD_PROTOTYPE.md).
                if (mask[std::size_t(j) * w + i] >= 128) image.pixels[std::size_t(py) * image.width + px] = 0xFFFFFFFFu;
            }
        }
        pen += std::round(float(advance) * impl_->scale);
    }
}

std::vector<std::string> PanelFont::wrap(const std::string& utf8) const {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (true) {
        const auto end = utf8.find('\n', start);
        const std::string paragraph = utf8.substr(start, end == std::string::npos ? std::string::npos : end - start);
        std::string line;
        for (auto c : codepoints(paragraph)) {
            const auto next = encode(c);
            if (measure(line + next) > 226) { lines.push_back(line); line.clear(); }
            line += next;
        }
        lines.push_back(line);
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return lines;
}

Image PanelFont::line(const std::string& utf8) const {
    Image image(unsigned(std::max(1.0f, std::ceil(measure(utf8)) + 1)), 14, 0u);
    draw(image, 0, 0, utf8);
    return image;
}

Image PanelFont::panel(const std::string& utf8, unsigned height) const {
    Image image(240, height, panel_fill);
    for (unsigned x = 0; x < 240; ++x) {
        image.pixels[x] = panel_edge;
        image.pixels[std::size_t(height - 1) * 240 + x] = panel_edge;
    }
    for (unsigned y = 0; y < height; ++y) {
        image.pixels[std::size_t(y) * 240] = panel_edge;
        image.pixels[std::size_t(y) * 240 + 239] = panel_edge;
    }
    int y = 5;
    for (const auto& line : wrap(utf8)) { draw(image, 7, y, line); y += 14; }
    return image;
}
} // namespace trainman::field
