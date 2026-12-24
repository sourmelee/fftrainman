// The jar's drawing primitives over an RGBA image; see mobile_ui.hpp.
#include "trainman/mobile_ui.hpp"
#include <cstdlib>

namespace trainman::mui {
namespace {
constexpr int kAscent = 10, kHeight = 12;               // the handset font's metrics (text_layout.FONT)
int s16(const doja::Bytes& b, std::size_t o) { const int v = (int(b[o]) << 8) | int(b[o + 1]); return v & 0x8000 ? v - 0x10000 : v; }
std::map<std::string, Image>& glyph_cache() { static std::map<std::string, Image> cache; return cache; }
}  // namespace

void Painter::fill(int x, int y, int w, int h) {
    cv_.fill(x, y, w, h, int((colour_ >> 16) & 255), int((colour_ >> 8) & 255), int(colour_ & 255), int(colour_ >> 24));
}
void Painter::line(int x0, int y0, int x1, int y1) {
    const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (int guard = 0; guard < 4096; ++guard) {
        fill(x0, y0, 1, 1);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
int Painter::width(const std::string& s) const { return int(font_.measure(s)); }
std::vector<Painter::TextDraw>* Painter::text_log = nullptr;
void Painter::text(const std::string& s, int x, int y, int flags) {
    if (s.empty()) return;
    if (flags & 2) x -= width(s) >> 1;
    else if (flags & 4) x -= width(s);
    if (flags & 16) y -= kHeight >> 1;
    else if (flags & 32) y -= kHeight;
    (void)kAscent;                                      // the jar draws at baseline y + ascent
    if (text_log) text_log->push_back({s, x, y, colour_ | 0xFF000000u});
    auto& cache = glyph_cache();
    auto it = cache.find(s);
    if (it == cache.end()) {
        if (cache.size() > 512) cache.clear();
        it = cache.emplace(s, font_.line(s)).first;
    }
    const Image& t = it->second;
    const std::uint32_t c = colour_ | 0xFF000000u;
    for (unsigned j = 0; j < t.height; ++j) {
        const int py = y - 1 + int(j);
        if (py < 0 || py >= int(img_.height)) continue;
        for (unsigned i = 0; i < t.width; ++i) {
            const int px = x + int(i);
            if (px >= 0 && px < int(img_.width) && (t.pixels[j * t.width + i] >> 24))
                img_.pixels[std::size_t(py) * img_.width + std::size_t(px)] = c;
        }
    }
}
void Painter::window(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    for (int k = 0; k < 8; ++k)
        cv_.fill(x + 3, y + 3 + (h - 6) * k / 8, w - 6, (h - 6 + 7) / 8, 56 - k * 40 / 7, 56 - k * 40 / 7, 160 - k * 72 / 7, 255);
    static constexpr std::uint32_t border[3] = {0xFFB4B4B4u, 0xFFF8F8F8u, 0xFF787878u};   // j.n
    const std::uint32_t keep = colour_;
    for (int k = 0; k < 3; ++k) {
        colour(border[k]);
        line(x + 3, y + k, x + w - 3, y + k);
        line(x + 3, y + h - 3 + k, x + w - 3, y + h - 3 + k);
        line(x + k, y + 3, x + k, y + h - 3);
        line(x + w - 3 + k, y + 3, x + w - 3 + k, y + h - 3);
    }
    colour(keep);
    icon(x, y, 0, 40, 4, 4); icon(x + w - 4, y, 4, 40, 4, 4);
    icon(x, y + h - 4, 0, 44, 4, 4); icon(x + w - 4, y + h - 4, 4, 44, 4, 4);
}
void Painter::icon(int x, int y, int sx, int sy, int w, int h, int attr, int alpha) {
    if (jar_.icon_all) cv_.blit(*jar_.icon_all, x, y, sx, sy, w, h, attr, alpha);
}
void Painter::system(int x, int y, int sx, int sy, int w, int h, int attr, int alpha) {
    if (jar_.btl_system) cv_.blit(*jar_.btl_system, x, y, sx, sy, w, h, attr, alpha);
}
void Painter::record(int index, int dx, int dy) {
    if (!layout_ || layout_->size() < 2) return;
    const doja::Bytes& L = *layout_;
    const std::size_t p = std::size_t(index) * 12 + 2;
    if (index < 0 || index >= s16(L, 0) || p + 12 > L.size()) return;
    const int kind = L[p], v5 = s16(L, p + 1);
    const int x = int(L[p + 3]) + dx, y = s16(L, p + 4) + dy;
    const int v6 = L[p + 6], v7 = L[p + 7], v8 = L[p + 8], v9 = s16(L, p + 9);
    if (kind == 2) {                                    // image region of slot v5
        if (v5 == 0) icon(x, y, v6, v7, v8, v9);
        else if (v5 == 1) system(x, y, v6, v7, v8, v9);
    } else if (kind == 3) window(x, y, v8, v9);
    // Kinds 1 and 4..13 (strings, member values, clocks, icons) are not needed by the battle
    // screen yet; the menu port adds them (FFOracle menu_text.MenuModel.record).
}
}  // namespace trainman::mui
