// Software frame of the Mobile field (method_197 order, 2D). Layout from FFOracle's
// JVM-verified models: field_layers (cells, scroll), field_charas (order, positions, alpha),
// field_text (message window), sentence/_box (text boxes), field_screen (fades).
// Fonts and window corners are FFTrainman's (ENHANCEMENT): PixelMplus 12 and drawn frames.
#include "trainman/mobile_field.hpp"
#include <algorithm>
#include <cmath>

namespace trainman::mfield {
namespace {
using doja::assets::Animation;

std::uint32_t blend(std::uint32_t dst, std::uint32_t src, int alpha) {
    const int a = int((src >> 24) & 255) * alpha / 255;
    if (a <= 0) return dst;
    if (a >= 255) return 0xFF000000u | (src & 0xFFFFFFu);
    auto ch = [&](int s) { const int d = int((dst >> s) & 255), v = int((src >> s) & 255); return std::uint32_t(d + (v - d) * a / 255) << s; };
    return 0xFF000000u | ch(16) | ch(8) | ch(0);
}
struct Canvas {
    Image& img;
    int cx0 = 0, cy0 = 0, cx1 = 240, cy1 = 320;
    void clip(int x, int y, int w, int h) {
        cx0 = std::max(x, 0); cy0 = std::max(y, 0); cx1 = std::min(x + w, int(img.width)); cy1 = std::min(y + h, int(img.height));
    }
    void reset() { clip(0, 0, int(img.width), int(img.height)); }
    void put(int x, int y, std::uint32_t c, int alpha = 255) {
        if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return;
        auto& p = img.pixels[std::size_t(y) * img.width + std::size_t(x)];
        p = blend(p, c, alpha);
    }
    void fill(int x, int y, int w, int h, std::uint32_t c, int alpha = 255) {
        for (int j = std::max(y, cy0); j < std::min(y + h, cy1); ++j)
            for (int i = std::max(x, cx0); i < std::min(x + w, cx1); ++i) put(i, j, c, alpha);
    }
    // A region of `src` with a class_18 transform (attr 0..7, method_842 corner mapping).
    void blit(const Image& src, int sx, int sy, int w, int h, int x, int y, int attr = 0, int alpha = 255, bool key0 = true) {
        const bool tr = attr & 4;
        const int ow = tr ? h : w, oh = tr ? w : h;
        for (int j = 0; j < oh; ++j) for (int i = 0; i < ow; ++i) {
            int u = tr ? j : i, v = tr ? i : j;
            if (attr & 1) { if (tr) v = h - 1 - v; else u = w - 1 - u; }
            if (attr & 2) { if (tr) u = w - 1 - u; else v = h - 1 - v; }
            const int px = sx + u, py = sy + v;
            if (px < 0 || py < 0 || unsigned(px) >= src.width || unsigned(py) >= src.height) continue;
            const std::uint32_t c = src.pixels[std::size_t(py) * src.width + std::size_t(px)];
            if (key0 && (c >> 24) == 0) continue;
            put(x + i, y + j, c, alpha);
        }
    }
};
int sb(int v) { v &= 255; return v > 127 ? v - 256 : v; }
// j.method_989: eight vertical colour bands, three grey borders (mobile_graphics.md §7).
void window(Canvas& cv, int x, int y, int w, int h) {
    for (int b = 0; b < 8; ++b) {
        const int r = 56 + (16 - 56) * b / 7, g = r, bl = 160 + (88 - 160) * b / 7;
        const int y0 = y + h * b / 8, y1 = y + h * (b + 1) / 8;
        cv.fill(x, y0, w, y1 - y0, 0xFF000000u | std::uint32_t(r) << 16 | std::uint32_t(g) << 8 | std::uint32_t(bl));
    }
    const std::uint32_t greys[3] = {0xFFB4B4B4u, 0xFFF8F8F8u, 0xFF787878u};
    for (int k = 0; k < 3; ++k) {
        cv.fill(x + k, y + k, w - 2 * k, 1, greys[k]); cv.fill(x + k, y + h - 1 - k, w - 2 * k, 1, greys[2]);
        cv.fill(x + k, y + k, 1, h - 2 * k, greys[k]); cv.fill(x + w - 1 - k, y + k, 1, h - 2 * k, greys[2]);
    }
}
std::string java_prefix(const std::string& s, int n) {                      // String.substring(0, n)
    std::size_t i = 0;
    for (int k = 0; k < n && i < s.size(); ++k) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        i += c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    }
    return s.substr(0, i);
}
} // namespace

// ---- 3D maths (world_map.py: util3d stand-in conventions, float) ----
struct V3 { float x = 0, y = 0, z = 0; };
V3 sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 norm(V3 a) { const float n = std::sqrt(dot(a, a)); return n != 0 ? V3{a.x / n, a.y / n, a.z / n} : a; }
constexpr float deg = 3.14159265358979f / 180.0f;
struct Camera3D {
    float m[12]{};                                                         // rows s, u, -f with translations
    float dist = 0, focal = 0, fog_end = 0;
    int tilt = 0, zoom = 4096, height = 0;
    V3 apply(float x, float y, float z) const {
        return {m[0] * x + m[1] * y + m[2] * z + m[3], m[4] * x + m[5] * y + m[6] * z + m[7], m[8] * x + m[9] * y + m[10] * z + m[11]};
    }
};
Camera3D make_camera(int tilt, int zoom, int h, int fog_const) {          // world_map.camera (method_509)
    Camera3D cam;
    cam.tilt = tilt; cam.zoom = zoom; cam.height = h;
    cam.focal = 160.0f / std::tan(22.5f * deg);
    cam.dist = cam.focal * float(zoom) / 4096.0f;
    const float a = float(90 - tilt) * deg;
    const V3 eye{0, std::cos(a) * cam.dist, -std::sin(a) * cam.dist - float(h)}, look{0, 0, float(-h)};
    V3 v = norm(sub(look, eye)), up;
    if (v.x == 0 && v.y == 0) up = {0, -1, 0};
    else { const V3 side = cross(v, {0, 0, 1}); up = cross(v, side); }
    const V3 fwd = norm(sub(look, eye)), s = norm(cross(fwd, up)), u = cross(s, fwd);
    const float r[12] = {s.x, s.y, s.z, -dot(s, eye), u.x, u.y, u.z, -dot(u, eye), -fwd.x, -fwd.y, -fwd.z, dot(fwd, eye)};
    std::copy(r, r + 12, cam.m);
    cam.fog_end = cam.dist + std::sin(float(fog_const) * deg) * 160.0f;
    return cam;
}
int f2i(float v) { return std::isnan(v) ? 0 : v >= 2147483647.0f ? INT32_MAX : v <= -2147483648.0f ? INT32_MIN : int(v); }
int sphere(int r, int rs, float s, int y) { return -f2i((std::sin(float(80 - y * 10 / 160) * deg) * float(r) - float(rs)) * s); }

struct Draw {
    const Field& f;
    const field::PanelFont& font;
    Canvas cv;

    const Image* text(const std::string& s) {
        auto it = f.text_images_.find(s);
        if (it == f.text_images_.end()) {
            if (f.text_images_.size() > 512) f.text_images_.clear();
            it = f.text_images_.emplace(s, font.line(s)).first;
        }
        return &it->second;
    }
    int width(const std::string& s) { return int(font.measure(s)); }
    void string(const std::string& s, int x, int y, std::uint32_t rgb = 0xFFFFFF) {
        if (s.empty()) return;
        const Image* t = text(s);
        for (unsigned j = 0; j < t->height; ++j) for (unsigned i = 0; i < t->width; ++i)
            if (t->pixels[j * t->width + i] >> 24) cv.put(x + int(i), y - 1 + int(j), 0xFF000000u | rgb);
    }
    const Image* tiles(int layer) {
        const int entry = f.sheets_[std::size_t(layer)];
        if (entry < 0 || f.flag(2048)) return nullptr;
        if (const Image* live = f.slot_image(59 + layer)) return live;      // slot 59 / 60 with its live palette
        const std::pair<int, int> key{entry, f.palettes_[std::size_t(layer)]};
        auto it = f.tile_images_.find(key);
        if (it == f.tile_images_.end()) {
            std::optional<Image> img;
            try { img = doja::assets::tileset_image(f.chapter_, entry, key.second); } catch (const std::exception&) {}
            it = f.tile_images_.emplace(key, std::move(img)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    const Image* sheet(int slot) {
        if (slot < 0 || slot >= 32) return nullptr;
        const auto key = std::make_pair(f.pictures_[std::size_t(slot)][0], f.pictures_[std::size_t(slot)][1]);
        if (key.first < 0) return nullptr;
        if (const Image* live = f.slot_image(27 + slot)) return live;       // slot 27 + i with its live palette
        auto it = f.chara_images_.find(key);
        if (it == f.chara_images_.end()) {
            std::optional<Image> img;
            try { img = doja::assets::pack_entry_image(f.chapter_.require("chpk.dat"), key.first, key.second); } catch (const std::exception&) {}
            it = f.chara_images_.emplace(key, std::move(img)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    // method_359: a chip whose record has [3] = 1 shows record[0] + an animation step.
    int animated(int chip) const {
        if (chip < 0 || (chip >> 8) > 1) return chip;
        const auto& set = f.chips_[std::size_t(chip >> 8)];
        if (std::size_t(chip & 255) >= set.size()) return chip;
        const auto& rec = set[std::size_t(chip & 255)];
        if (rec[3] != 1) return chip;
        const int n = rec[5], speed = f.c(144 + rec[6]);
        if (speed <= 0 || n <= 0) return chip;
        int k = 0;
        const int step = f.frame_ / speed;
        if (rec[4] == 0) k = step % n;
        else if (rec[4] == 1 && n > 1) { const int m = n - 1; k = step % (m * 2); k = m - std::abs(k - m); }
        return rec[0] + k;
    }
    void layer(int L) {                                                     // method_364 / field_layers.cell
        if (!f.flag(1 << L)) return;
        const int sx = f.scroll_[std::size_t(L + 20)] - (f.shaken_tiles() ? f.shake_[6] : 0);
        const int sy = f.scroll_[std::size_t(L + 22)] - (f.shaken_tiles() ? f.shake_[7] : 0);
        const int ox = ((sx % 16) + 16) % 16, oy = ((sy % 16) + 16) % 16;
        const std::uint32_t bg = 0xFF000000u | std::uint32_t(f.background_ & 0xFFFFFF);
        for (int row = 0; row < 21; ++row) for (int col = 0; col < 16; ++col) {
            int x = (sx < 0 ? sx - 15 : sx) / 16 + col, y = (sy < 0 ? sy - 15 : sy) / 16 + row;
            if (f.flag(0x1000000 << L)) x = ((x % f.width_) + f.width_) % f.width_;
            if (f.flag(0x4000000 << L)) y = ((y % f.height_) + f.height_) % f.height_;
            const int px = col * 16 - ox, py = row * 16 - oy;
            int chip;                                                            // method_350 / 351
            if (x >= 0 && x < f.width_ && y >= 0 && y < f.height_) chip = animated(f.chip_id(L, x, y));
            else chip = L == 0 && f.outside_ != 0 ? animated(f.outside_) : -2;
            if (L == 0) cv.fill(px, py, 16, 16, bg);
            if (chip < 0) continue;
            // The chip's high byte names the tileset slot; a layer without a tileset of its own
            // (map header tileset -1, e.g. map 300 layer 1) still draws from the other slot.
            const Image* img = tiles((chip >> 8) < 2 ? chip >> 8 : L);
            if (!img) continue;
            const int k = chip & 255;
            cv.blit(*img, k % 16 * 16, k / 16 * 16, 16, 16, px, py);
        }
    }
    void picture(const Chara& ch, int x, int y, int alpha) {               // class_18.method_841 kind 1
        if (ch.record < 0) return;
        const Animation& a = f.records_.at(ch.record);
        if (ch.clock.anim < 0 || std::size_t(ch.clock.anim) >= a.anims.size()) return;
        const auto& seq = a.anims[std::size_t(ch.clock.anim)];
        if (seq.frames.empty()) return;
        const auto& fr = seq.frames[std::size_t(std::clamp(ch.clock.frame, 0, int(seq.frames.size()) - 1))];
        const Image* img = sheet(ch.w[1]);
        for (const auto& p : fr.parts) {
            const int pa = alpha * p.alpha / 255;
            if (p.kind == 1) { cv.fill(x + p.x, y + p.y, p.w, p.h, 0xFF000000u | std::uint32_t(p.r) << 16 | std::uint32_t(p.g) << 8 | p.b, pa); continue; }
            if (!img || p.sprite < 0 || std::size_t(p.sprite) >= a.sprites.size()) continue;
            const auto& s = a.sprites[std::size_t(p.sprite)];
            cv.blit(*img, s.x, s.y, s.w, s.h, x + p.x, y + p.y, p.attr & 7, pa);
        }
    }
    int screen(int L, int v, bool x) const {                                // method_201 / 202
        const int span = (x ? f.width_ : f.height_) << 4, sc = f.scroll_[std::size_t(L + (x ? 0 : 2))];
        return f.flag((x ? 0x1000000 : 0x4000000) << L) ? ((v + span - sc) % std::max(span, 1)) : v - sc;
    }
    void charas(int priority) {                                             // method_369 / 373
        int idx[32], key[32], n = 0;
        for (int k = 0; k < 32; ++k) if ((f.charas_[std::size_t(k)].w[18] & 3072) == 3072) idx[n++] = k;
        for (int i = 0; i < n; ++i) { const auto& c = f.charas_[std::size_t(idx[i])].w; key[i] = c[22] + 8 + sb(f.c(81 + c[10])); }
        for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j)
            if (!(key[i] < key[j])) { std::swap(key[i], key[j]); std::swap(idx[i], idx[j]); }
        for (int i = 0; i < n; ++i) {
            const Chara& ch = f.charas_[std::size_t(idx[i])];
            const auto& c = ch.w;
            const int shx = f.shaken_chara(c[20]) ? f.shake_[6] : 0, shy = f.shaken_chara(c[20]) ? f.shake_[7] : 0;
            const int x = screen(c[2], c[21] + c[13], true) + shx, y = screen(c[2], c[22] + 8, false) + shy, h = c[14] - c[5];
            if (x < -32 || x > 272 || y + h < -48 || y + h > 368) continue;
            const int attr = f.attribute(c[2], c[3], c[4]);
            if (attr & 64) continue;
            if ((attr & 128 ? 4 : 1) != priority) continue;
            if (c[1] == -1) continue;
            picture(ch, x, y + h, 255 * c[27] / std::max(f.c(87), 1));
        }
    }
    const Image* feimg(int slot) {                                          // far pictures: feimg entry, header palette
        if (slot < 0 || std::size_t(slot) >= f.far_anim_.images.size()) return nullptr;
        const std::pair<int, int> key{-1000 - f.far_anim_.images[std::size_t(slot)], f.far_palette_};
        auto it = f.chara_images_.find(key);
        if (it == f.chara_images_.end()) {
            std::optional<Image> img;
            try { img = doja::assets::pack_entry_image(f.chapter_.require("feimg.dat"), f.far_anim_.images[std::size_t(slot)], f.far_palette_); } catch (const std::exception&) {}
            it = f.chara_images_.emplace(key, std::move(img)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    void far_picture(std::size_t layer, int x, int y) {
        const auto& a = f.far_anim_;
        const Clock& cl = f.far_clocks_[layer];
        if (cl.anim < 0 || std::size_t(cl.anim) >= a.anims.size() || a.anims[std::size_t(cl.anim)].frames.empty()) return;
        const auto& seq = a.anims[std::size_t(cl.anim)];
        const auto& fr = seq.frames[std::size_t(std::clamp(cl.frame, 0, int(seq.frames.size()) - 1))];
        for (const auto& p : fr.parts) {
            if (p.kind == 1) { cv.fill(x + p.x, y + p.y, p.w, p.h, 0xFF000000u | std::uint32_t(p.r) << 16 | std::uint32_t(p.g) << 8 | p.b, p.alpha); continue; }
            if (p.sprite < 0 || std::size_t(p.sprite) >= a.sprites.size()) continue;
            const auto& sp = a.sprites[std::size_t(p.sprite)];
            if (const Image* img = feimg(a.images.size() > 1 ? sp.slot : 0)) cv.blit(*img, sp.x, sp.y, sp.w, sp.h, x + p.x, y + p.y, p.attr & 7, p.alpha);
        }
    }
    void far() {                                                            // display.draw_far (method_378)
        if (!f.flag(0x100000) || f.far_clocks_.empty()) { cv.fill(0, 0, 240, 320, 0xFF000000u | std::uint32_t(f.background_ & 0xFFFFFF)); return; }
        const int n = int(f.far_clocks_.size());
        int k = f.c(151) * n;
        for (int i = 0; i < n; ++i) {
            if (i == 0) far_picture(0, 0, 0);
            else {
                const int w = f.far_state_[4], h = f.far_state_[5];
                if (w != 0 && h != 0 && k != 0) {
                    const int ox = ((f.far_state_[std::size_t(i + 6)] / k + w) % w + w) % w;
                    const int oy = ((f.far_state_[std::size_t(i + 9)] / (k << 1) + h) % h + h) % h;
                    for (int r = -1; r <= 1; ++r) for (int col = -1; col <= 1; ++col) {
                        const int x = (col + 1) * w - ox, y = r * h + oy;
                        if (x + w >= 0 && x < w + w && y + h >= 0 && y < h + h) far_picture(std::size_t(i), x, y);
                    }
                }
            }
            k /= 2;
        }
    }
    // ---- 3D (method_365 ground, method_372 billboards) ----
    const Image* texture(int sheet) {                                       // a loaded tile sheet as texture
        const int entry = f.sheets_[std::size_t(sheet)];
        if (entry < 0) return nullptr;
        const std::pair<int, int> key{entry, f.palettes_[std::size_t(sheet)]};
        auto it = f.tile_images_.find(key);
        if (it == f.tile_images_.end()) {
            std::optional<Image> img;
            try { img = doja::assets::tileset_image(f.chapter_, entry, key.second); } catch (const std::exception&) {}
            it = f.tile_images_.emplace(key, std::move(img)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    struct PV { float x, y, z, u, v, fog; };
    void triangle(const PV& a, const PV& b, const PV& c, const Image& tex, std::uint32_t fogc) {   // affine, fogged
        const float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
        if (area == 0) return;
        const int x0 = std::max(cv.cx0, int(std::floor(std::min({a.x, b.x, c.x})))), x1 = std::min(cv.cx1 - 1, int(std::ceil(std::max({a.x, b.x, c.x}))));
        const int y0 = std::max(cv.cy0, int(std::floor(std::min({a.y, b.y, c.y})))), y1 = std::min(cv.cy1 - 1, int(std::ceil(std::max({a.y, b.y, c.y}))));
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const float px = float(x) + 0.5f, py = float(y) + 0.5f;
            const float w0 = ((b.x - px) * (c.y - py) - (c.x - px) * (b.y - py)) / area;
            const float w1 = ((c.x - px) * (a.y - py) - (a.x - px) * (c.y - py)) / area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            const int u = int(w0 * a.u + w1 * b.u + w2 * c.u), v = int(w0 * a.v + w1 * b.v + w2 * c.v);
            if (u < 0 || v < 0 || unsigned(u) >= tex.width || unsigned(v) >= tex.height) continue;
            std::uint32_t texel = tex.pixels[std::size_t(v) * tex.width + std::size_t(u)];
            if ((texel >> 24) == 0) continue;
            const float fg = std::clamp(w0 * a.fog + w1 * b.fog + w2 * c.fog, 0.0f, 1.0f);
            if (fg > 0) texel = blend(texel, fogc, int(fg * 255));
            cv.put(x, y, texel | 0xFF000000u);
        }
    }
    bool project(const Camera3D& cam, float x, float y, float z, float u, float v, PV& out) {
        const V3 e = cam.apply(x, y, z);
        if (e.z > -1.0f) return false;                                      // behind the near plane (1)
        const float k = cam.focal / -e.z;
        out = {120.0f + e.x * k, 160.0f - e.y * k, -e.z, u, v, (-e.z - cam.dist) / std::max(cam.fog_end - cam.dist, 1.0f)};
        return true;
    }
    int far_rows(const Camera3D& cam, int bend) const {                     // method_519(method_517())
        const int v = f2i(std::sin(float(cam.tilt) * deg) * float(bend) / 2.0f);
        return ((((160 + bend + v + 24) * cam.zoom) >> 12) / 16 << 4) + 8;
    }
    int depth_of(const Camera3D& cam, int cy, int ybase) const {           // method_514(method_513)
        const float a = float(90 - cam.tilt) * deg;
        const float ey = std::cos(a) * cam.dist, ez = -std::sin(a) * cam.dist - float(cam.height);
        const int d = f2i(float(ybase - cy) - ey);
        const float t = float(d * d) + ez * ez;
        return f2i(std::sqrt(t / 100.0f) * 10.0f - (cam.dist + float(cam.height))) / 38 << 4;
    }
    int half_width(const Camera3D& cam, int depth, int cy, int ybase, int y, int bend) const {   // method_518(method_516)
        int v = f2i(float(depth) * std::sin(float(cam.tilt) * deg)) * (y - cy);
        v = ybase - cy ? v / (ybase - cy) : 0;
        v = y < cy ? v * 3 / 2 : (v << 1) / 3;
        return ((120 + bend + v + 16) * cam.zoom) >> 12;
    }
    void ground(const Camera3D& cam) {                                      // world_map.ground
        const std::uint32_t fogc = std::uint32_t(f.fog_colour_);
        for (int L = 0; L < 2; ++L) {
            if (!f.flag(1 << L)) continue;
            const int sx = f.scroll_[std::size_t(L + 20)], sy = f.scroll_[std::size_t(L + 22)];
            const int bend = f2i(float(cam.height) * std::cos(float(cam.tilt) * deg)) / 38 << 4;
            const int cx = sx + 120, cy = sy + 160;
            const int k = far_rows(cam, bend), y0 = cy - k - 8, y1 = cy + k + 8;
            const int r = f2i(1.0f / std::cos(80.0f * deg) * 160.0f), rs = f2i(std::sin(80.0f * deg) * float(r));
            int top = y0 / 16 << 4;
            if (y0 <= 0) top -= 16;
            const int depth = depth_of(cam, cy, top);
            const float s = std::sin(float(cam.tilt) * deg);
            int a13 = std::abs(sy) % 16;
            if (sy < 0 && a13 != 0) a13 = 16 - std::abs(sy) % 16;
            int a14 = std::abs(sy) % 16;
            if (sy < 0) a14 = 16 - std::abs(sy) % 16;
            const int ybase = cy / 16 << 4;
            for (int row = top; row < y1; row += 16) {
                const int hw = half_width(cam, depth, cy, top, row, bend);
                const int x0 = cx - hw - 8, x1 = cx + hw + 8;
                int ya = row - ybase, za = sphere(r, rs, s, ya);
                int yb = ya + 16, zb = sphere(r, rs, s, yb);
                const int ya2 = ya + 16, yb2 = yb + 16, za2 = sphere(r, rs, s, ya2), zb2 = sphere(r, rs, s, yb2);
                ya -= a13 * (ya2 - ya) / 16; yb -= a13 * (yb2 - yb) / 16;
                za -= a13 * (za2 - za) / 16; zb -= a13 * (zb2 - zb) / 16;
                if (!(za + 16 > zb)) continue;
                if (row == top) ya += a14;
                for (int col = x0 / 16 << 4; col < x1; col += 16) {
                    int gx = col / 16, gy = row / 16;
                    if (col < 0 && col % 16) --gx;
                    if (row < 0 && row % 16) --gy;
                    if (f.flag(0x1000000 << L)) gx = ((gx % f.width_) + f.width_) % f.width_;
                    if (f.flag(0x4000000 << L)) gy = ((gy % f.height_) + f.height_) % f.height_;
                    int v;
                    if (gx >= 0 && gx < f.width_ && gy >= 0 && gy < f.height_) v = f.chip_id(L, gx, gy);
                    else v = L == 0 && f.outside_ != 0 ? f.outside_ : -2;
                    if (v == -2) continue;
                    const int sheet = v >> 8, chip = v & 255;
                    if (sheet < 0 || sheet > 1 || (chip == 0 && sheet == 0)) continue;
                    const Image* tex = texture(sheet);
                    if (!tex) continue;
                    const int qx0 = col - cx, qx1 = qx0 + 16;
                    const int u = (chip & 15) << 4, vv = chip >> 4 << 4;
                    float u0 = float(u + 1), u1 = float(u + 15), v0 = float(vv + 1), v1 = float(vv + 15);
                    if (row == top) { v0 += float(a14); if (v1 - v0 <= 0) continue; }
                    PV p[4];
                    if (!project(cam, float(qx0), float(ya), float(za), u0, v0, p[0]) || !project(cam, float(qx1), float(ya), float(za), u1, v0, p[1]) ||
                        !project(cam, float(qx1), float(yb), float(zb), u1, v1, p[2]) || !project(cam, float(qx0), float(yb), float(zb), u0, v1, p[3])) continue;
                    triangle(p[0], p[1], p[2], *tex, fogc);
                    triangle(p[0], p[2], p[3], *tex, fogc);
                }
            }
        }
    }
    bool in_view(const Camera3D& cam, const Chara& ch, int bend) const {   // world_map.in_view (method_370)
        const auto& c = ch.w;
        if ((c[18] & 3072) != 3072) return false;
        const int L = c[2], cx = f.scroll_[std::size_t(L)] + 120, cy = f.scroll_[std::size_t(L + 2)] + 160;
        const int k = far_rows(cam, bend), y0 = cy - k - 8, span = cy + k + 8 - y0;
        int rel = c[22] - y0;
        if (f.flag(0x4000000 << L)) rel = ((c[22] + (f.height_ << 4) - y0) % (f.height_ << 4) + (f.height_ << 4)) % (f.height_ << 4);
        if (!(rel >= 0 && rel < span)) return false;
        int top = y0 / 16 << 4;
        if (y0 < 0) top -= 16;
        const int hw = half_width(cam, depth_of(cam, cy, top), cy, top, rel - cy, bend);   // (sic: rel - cy)
        const int x0 = cx - hw - 8, xs = cx + hw + 8 - x0;
        int rx = c[21] - x0;
        if (f.flag(0x1000000 << L)) rx = ((c[21] + (f.width_ << 4) - x0) % (f.width_ << 4) + (f.width_ << 4)) % (f.width_ << 4);
        return rx >= 0 && rx < xs;
    }
    // A chara as a camera-facing billboard (method_510 / 512): its anchor goes through the
    // camera, the picture is drawn screen-aligned at the projected scale (MEDIUM: DoJa's
    // own rasterisation of the quad is not reproduced).
    void billboards(const Camera3D& cam) {
        const int bend = f2i(float(cam.height) * std::cos(float(cam.tilt) * deg)) / 38 << 4;
        int idx[32], key[32], n = 0;
        for (int k = 0; k < 32; ++k) if (in_view(cam, f.charas_[std::size_t(k)], bend)) idx[n++] = k;
        for (int i = 0; i < n; ++i) { const auto& c = f.charas_[std::size_t(idx[i])].w; key[i] = c[22] + 8 + sb(f.c(81 + c[10])); }
        for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) if (!(key[i] < key[j])) { std::swap(key[i], key[j]); std::swap(idx[i], idx[j]); }
        const Chara& camc = f.charas_[std::size_t(f.camera_)];
        const int r = f2i(1.0f / std::cos(80.0f * deg) * 160.0f), rs = f2i(std::sin(80.0f * deg) * float(r));
        const float s = std::sin(float(cam.tilt) * deg), co = std::cos(float(cam.tilt) * deg);
        for (int i = 0; i < n; ++i) {
            const Chara& ch = f.charas_[std::size_t(idx[i])];
            const auto& c = ch.w;
            if (c[1] == -1 || ch.record < 0) continue;
            int depth = 0;
            if (&ch != &camc) { const int k92 = f.c(92), kk = sb(f.c(81 + c[10])); depth = camc.w[2] < c[2] ? k92 + c[2] + kk : -(k92 - c[2] - kk) - 1; }
            const int x = screen(c[2], c[21] + c[13], true) - 120, y = screen(c[2], c[22] + 8, false) - 160, h = c[14] - c[5];
            const int near = f.scroll_[std::size_t(c[2] + 2)] + 160, edge = near - far_rows(cam, bend) - 8, span = (near - edge) >> 2;
            const int rel = c[22] - edge;
            const int fade = rel >= 0 && rel < span && span > 0 ? rel * 100 / span : 100;
            const int alpha = c[27] * 100 / std::max(f.c(87), 1) * fade / 100;
            const int zc = (sphere(r, rs, s, y - 24) + sphere(r, rs, s, y)) / 2;
            const float ty = float(y) + s * float(depth), tz = float(zc + h) - co * float(depth);
            const V3 e = cam.apply(float(x), ty, tz);
            if (e.z > -1.0f) continue;
            const float scale = (c[18] & 32) == 32 ? 1.0f : cam.dist / (160.0f / std::tan(22.5f * deg));
            const float k = cam.focal / -e.z * scale;
            const int px = int(std::lround(120.0f + e.x * cam.focal / -e.z)), py = int(std::lround(160.0f - e.y * cam.focal / -e.z));
            scaled_picture(ch, px, py, k, alpha * 255 / 100);
        }
    }
    void scaled_picture(const Chara& ch, int x, int y, float k, int alpha) {
        const Animation& a = f.records_.at(ch.record);
        if (ch.clock.anim < 0 || std::size_t(ch.clock.anim) >= a.anims.size() || a.anims[std::size_t(ch.clock.anim)].frames.empty()) return;
        const auto& seq = a.anims[std::size_t(ch.clock.anim)];
        const auto& fr = seq.frames[std::size_t(std::clamp(ch.clock.frame, 0, int(seq.frames.size()) - 1))];
        const Image* img = sheet(ch.w[1]);
        if (!img || k <= 0.01f) return;
        for (const auto& p : fr.parts) {
            if (p.kind != 0 || p.sprite < 0 || std::size_t(p.sprite) >= a.sprites.size()) continue;
            const auto& sp = a.sprites[std::size_t(p.sprite)];
            const int ow = (p.attr & 4) ? sp.h : sp.w, oh = (p.attr & 4) ? sp.w : sp.h;
            const int dx0 = int(std::floor(float(x) + float(p.x) * k)), dy0 = int(std::floor(float(y) + float(p.y) * k));
            const int dw = std::max(1, int(std::lround(float(ow) * k))), dh = std::max(1, int(std::lround(float(oh) * k)));
            for (int j = 0; j < dh; ++j) for (int i2 = 0; i2 < dw; ++i2) {
                const int i = i2 * ow / dw, jj = j * oh / dh;
                const bool tr = p.attr & 4;
                int u = tr ? jj : i, v = tr ? i : jj;
                if (p.attr & 1) { if (tr) v = sp.h - 1 - v; else u = sp.w - 1 - u; }
                if (p.attr & 2) { if (tr) u = sp.w - 1 - u; else v = sp.h - 1 - v; }
                const int sxp = sp.x + u, syp = sp.y + v;
                if (sxp < 0 || syp < 0 || unsigned(sxp) >= img->width || unsigned(syp) >= img->height) continue;
                const std::uint32_t c = img->pixels[std::size_t(syp) * img->width + std::size_t(sxp)];
                if ((c >> 24) == 0) continue;
                cv.put(dx0 + i2, dy0 + j, c, alpha * p.alpha / 255);
            }
        }
    }
    void boxes() {                                                          // field_text._box
        for (std::size_t b = 0; b < 5; ++b) {
            const auto& v = f.boxes_[b];
            if (v[0] == 0) continue;
            const auto& lines = f.box_lines_[b];
            const int A[3] = {v[14] >> 16 & 255, v[14] >> 8 & 255, v[14] & 255}, B[3] = {v[15] >> 16 & 255, v[15] >> 8 & 255, v[15] & 255};
            int col[3] = {A[0], A[1], A[2]};
            int y = v[11];
            const int block = std::max(v[13], v[3] * (12 + v[9]) - v[9]);
            const int st = v[0], mode = v[7];
            if (st == 1) {
                if (mode == 0) for (int k = 0; k < 3; ++k) col[k] = B[k] + (A[k] - B[k]) * v[2] / std::max(v[4], 1);
                else if (mode == 1) y = y + v[13] - block * v[2] / std::max(v[4], 1);
            } else if (st == 2) { if (mode == 1) y = y + v[13] - block; }
            else if (st == 3) {
                if (mode == 0) for (int k = 0; k < 3; ++k) col[k] = A[k] + (B[k] - A[k]) * v[2] / std::max(v[6], 1);
                else if (mode == 1) y = y + (v[13] - block) - v[13] * v[2] / std::max(v[6], 1);
            }
            cv.clip(v[10], v[11], v[12], v[13]);
            for (int j = 0; j < v[3] && std::size_t(j) < lines.size(); ++j, y += 12 + v[9]) {
                if (mode == 2 && v[3] > 0) {
                    if (st == 1) {
                        int k = v[2] - j * v[4] / v[3];
                        k = std::min(k, v[4] / v[3]);
                        if (k < 0) continue;
                        for (int i = 0; i < 3; ++i) col[i] = B[i] + (A[i] - B[i]) * k * v[3] / std::max(v[4], 1);
                    } else if (st == 3) for (int i = 0; i < 3; ++i) col[i] = A[i] + (B[i] - A[i]) * v[2] / std::max(v[6], 1);
                }
                if (y + 12 < v[11]) continue;
                if (y >= v[11] + v[13]) break;
                const std::string& s = lines[std::size_t(j)];
                const int w = width(s);
                const int x = v[8] == 0 ? v[10] + v[12] / 2 - w / 2 : v[8] == 1 ? v[10] : v[10] + v[12] - w;
                const std::uint32_t rgb = std::uint32_t(std::clamp(col[0], 0, 255)) << 16 | std::uint32_t(std::clamp(col[1], 0, 255)) << 8 | std::uint32_t(std::clamp(col[2], 0, 255));
                string(s, x, y, rgb);
            }
            cv.reset();
        }
    }
    void message() {                                                        // field_text.draw_message
        const auto& m = f.message_;
        if (m[0] == 0) return;
        const int base = m[10] == 1 ? 264 : 0;
        if (!f.speaker_.empty()) {
            const int w = 16 + width(f.speaker_), h = 16 + 12;
            int y = base;
            if (m[10] == 0) y -= 56; else if (m[10] == 1) y -= h;
            window(cv, 0, y, w, h);
            string(f.speaker_, 8, y + 8);
        }
        window(cv, 0, base, 240, 56);
        const int per = std::max(f.c(111), 1);
        int off = m[0] == 2 ? -48 * m[8] / std::max(f.c(108), 1) : 0;
        cv.clip(4, base + 4, 232, 48);
        int yy = off + 8 + base;
        const int start = m[5] * per, end = std::min(m[5] * per + m[6], m[11]);
        const int flags = m[4];
        if (flags & 96) { const int hh = std::min((end - start) * 14, 40); yy += flags & 32 ? (40 - hh) / 2 : 40 - hh; }
        auto line_x = [&](int w) { return !(flags & 6) ? 8 : 8 + ((flags & 2) ? (224 - w) / 2 : 224 - w); };
        for (int i = start; i < end && std::size_t(i) < f.lines_.size(); ++i, yy += 14)
            string(f.lines_[std::size_t(i)], line_x(width(f.lines_[std::size_t(i)])), yy);
        if (m[0] == 1 && std::size_t(end) < f.lines_.size()) {
            const std::string s = java_prefix(f.lines_[std::size_t(end)], m[7]);
            string(s, line_x(width(f.lines_[std::size_t(end)])), yy);
        }
        cv.reset();
        if (m[0] == 3 && (m[8] & f.c(106) & 255)) cv.fill(226, base + 44, 7, 4, 0xFFFFFFFFu);   // wait mark (ENHANCEMENT)
    }
    void fades() {                                                          // field_screen fade / flash
        const auto& a = f.fade_;
        if (a[0] != 0 && a[6] > 0) {
            if (a[3] == 0) {
                const int alpha = int((std::uint32_t(a[4]) >> 24) & 255) * a[5] / a[6];
                if (alpha > 0) cv.fill(0, 0, 240, 320, 0xFF000000u | std::uint32_t(a[4] & 0xFFFFFF), std::min(alpha, 255));
            } else {
                const int alpha = 255 * a[5] / a[6];
                cv.fill(0, 0, 240, 320, a[3] == 2 ? 0xFFFFFFFFu : 0xFF000000u, std::min(alpha, 255));
            }
        }
        if (a[8] > 0 && (a[8] & f.c(104))) cv.fill(0, 0, 240, 320, std::uint32_t(a[7]));
    }
};

void Field::draw(Image& screen, const field::PanelFont& font) const {
    if (screen.width != 240 || screen.height != 320) screen = Image(240, 320, 0xFF000000u);
    Draw d{*this, font, Canvas{screen}};
    d.cv.reset();
    d.cv.fill(0, 0, 240, 320, 0xFF000000u | std::uint32_t(background_ & 0xFFFFFF));
    if (!loaded()) return;
    d.far();
    if (view_ == 1) {                                                       // method_509 / 365 / 372
        const Camera3D cam = make_camera(tilt_[0], zoom_[0], charas_[std::size_t(camera_)].w[5], c(157));
        d.ground(cam);
        d.billboards(cam);
    } else {
        if (!flag(2048)) d.layer(0);
        if (flag(4) && !flag(2048)) d.layer(1);
        d.charas(1);
        if (!flag(4) && !flag(2048)) d.layer(1);
        d.charas(4);
    }
    if (show_name_ && !map_name_.empty()) {
        window(d.cv, 8, 4, 224, 28);
        std::string name = map_name_;
        std::replace(name.begin(), name.end(), '\n', ' ');
        d.string(name, 120 - d.width(name) / 2, 12);
    }
    d.message();
    d.boxes();
    d.fades();
}
} // namespace trainman::mfield
