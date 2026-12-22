// FFL Mobile palette effects — see mobile_palette.hpp. Transcribed from FFOracle's
// ffd/mobile/palette_fx.py (jar-verified); comments name the jar's class_2 methods.
#include "trainman/mobile_palette.hpp"

#include <algorithm>

namespace trainman::mpal {
namespace {
int s32(long long v) { return static_cast<int>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(v))); }
int jdiv(long long a, long long b) {
    if (b == 0) throw JavaError("/ by zero");
    if ((a == INT32_MIN) && b == -1) return INT32_MIN;
    return s32(a / b);                                // C++ truncates toward zero like Java
}
[[noreturn]] void null_error(const char* what) { throw JavaError(std::string("null ") + what); }
int at(const Bytes3& a, long long i) {
    if (!a) null_error("palette");
    if (i < 0 || i >= static_cast<long long>(a->size())) throw JavaError("index");
    return (*a)[std::size_t(i)];
}
void put(Bytes3& a, long long i, int v) {
    if (!a) null_error("palette");
    if (i < 0 || i >= static_cast<long long>(a->size())) throw JavaError("index");
    (*a)[std::size_t(i)] = v & 0xFF;
}
void jcopy(const std::vector<int>* src, long long sp, Bytes3& dst, long long dp, long long n) {
    if (!src || !dst) null_error("arraycopy");
    if (n < 0 || sp < 0 || dp < 0 || sp + n > static_cast<long long>(src->size()) || dp + n > static_cast<long long>(dst->size()))
        throw JavaError("arraycopy");
    std::copy_n(src->begin() + sp, n, dst->begin() + dp);
}
void jcopy(const Bytes3& src, long long sp, Bytes3& dst, long long dp, long long n) {
    jcopy(src ? &*src : nullptr, sp, dst, dp, n);
}
int lerp(int a, int b, int t, int n) { return s32(a + static_cast<long long>(jdiv(s32(static_cast<long long>(b - a) * t), n))); }
int span(const Bank& b, int k, int first, int count) {
    const int end = count > 0 ? s32((static_cast<long long>(first) + count) * 3) : b.n3(k);
    return std::min(end, b.n3(k));
}
}  // namespace

std::int32_t rgb(int r, int g, int b) {
    return static_cast<std::int32_t>(0xFF000000u | std::uint32_t(r & 255) << 16 | std::uint32_t(g & 255) << 8 | std::uint32_t(b & 255));
}

int Bank::n3(int k) const { return s32(static_cast<long long>(st[std::size_t(640 + k)]) * 3); }
void Bank::set_entry(int k, int i, std::int32_t colour) {         // Palette.setEntry
    auto& p = pal[std::size_t(k)];
    if (!p) null_error("Palette");
    if (i >= 0 && std::size_t(i) < p->size()) { (*p)[std::size_t(i)] = colour; dirty[std::size_t(k)] = true; }
}
int Bank::t(int k) const {
    return st[std::size_t(512 + k)] == 0 ? st[std::size_t(128 + k)] : s32(static_cast<long long>(st[std::size_t(256 + k)]) - st[std::size_t(128 + k)]);
}
bool Bank::ready(int k) const {
    const auto u = std::size_t(k);
    return pal[u] && base[u] && cur[u] && target[u];
}

// ---------------------------------------------------------------------- fades
bool running(const Bank& b, int k) { return (b.st[std::size_t(k)] & 1) && !(b.st[std::size_t(k)] & 4); }

void step_fades(Bank& b) {                                          // method_53
    auto& st = b.st;
    for (int k = 0; k < slots; ++k) {
        if (!running(b, k)) continue;
        const auto u = std::size_t(k);
        st[128 + u] = s32(static_cast<long long>(st[128 + u]) + 1);
        const int t = b.t(k), frames = st[256 + u];
        for (int i = 3; i < b.n3(k); i += 3) {
            int c[3];
            for (int j = 0; j < 3; ++j) c[j] = lerp(at(b.cur[u], i + j) & 255, at(b.target[u], i + j) & 255, t, frames);
            b.set_entry(k, i / 3, rgb(c[0], c[1], c[2]));
        }
        if (st[128 + u] >= st[256 + u]) {
            if (st[384 + u] != 1) {
                st[128 + u] = 0;
                st[512 + u] ^= 1;
                if (st[384 + u] != 0) st[384 + u] = s32(static_cast<long long>(st[384 + u]) - 1);
            } else {
                st[u] &= -2;
                if (st[512 + u] == 0) jcopy(b.target[u], 0, b.cur[u], 0, b.n3(k));
            }
        }
    }
}

std::vector<int> colours(const Bytes3& src, int mode, int colour, int n) {   // method_56
    const int n3 = s32(static_cast<long long>(n) * 3);
    if (n3 < 0) throw JavaError("NegativeArraySize");
    std::vector<int> out(std::size_t(n3), 0);
    if (mode == 5) { colour = 0; mode = 7; }
    if (mode == 6) { colour = 0xFFFFFF; mode = 7; }
    const int cr = (colour >> 16) & 255, cg = (colour >> 8) & 255, cb = colour & 255;
    if (mode == 7) {
        for (int i = 0; i < n3; i += 3) {
            out[std::size_t(i)] = cr;
            if (i + 1 < n3) out[std::size_t(i + 1)] = cg;
            if (i + 2 < n3) out[std::size_t(i + 2)] = cb;
        }
    } else if (mode >= 0 && mode <= 4) {
        for (int i = 0; i < n3; i += 3) {
            if (mode == 4) {
                for (int j = 0; j < 3; ++j) { const int v = 255 - (at(src, i + j) & 255); if (i + j < n3) out[std::size_t(i + j)] = v; }
                continue;
            }
            const int r = at(src, i) & 255, g = at(src, i + 1) & 255, bb = at(src, i + 2) & 255;
            int y = (r * 30 + g * 59 + bb * 11) / 100;
            if (mode != 1) y = std::min(y, 255);
            int v[3];
            if (mode == 0) { v[0] = v[1] = v[2] = y; }
            else if (mode == 1) {
                v[0] = std::min((r + y) * cr / 255, 255); v[1] = std::min((g + y) * cg / 255, 255); v[2] = std::min((bb + y) * cb / 255, 255);
            } else if (mode == 2) { v[0] = (y * cr / 255) & 255; v[1] = (y * cg / 255) & 255; v[2] = (y * cb / 255) & 255; }
            else { v[0] = std::min(y * 3 / 2, 255); v[1] = y; v[2] = y / 2; }
            for (int j = 0; j < 3; ++j) if (i + j < n3) out[std::size_t(i + j)] = v[j];
        }
    } else {
        Bytes3 o = out;
        jcopy(src, 0, o, 0, n3);
        out = *o;
    }
    return out;
}

void fade_to(Bank& b, int k, const std::vector<int>& data, int frames, int legs) {   // method_55
    auto& st = b.st;
    const auto u = std::size_t(k);
    int n3 = b.n3(k);
    if (!b.ready(k)) return;
    if (st[u] & 1) {
        const int t = b.t(k);
        for (int i = 0; i < b.n3(k); ++i)
            put(b.cur[u], i, lerp(at(b.cur[u], i) & 255, at(b.target[u], i) & 255, t, st[256 + u]));
    }
    if (static_cast<int>(data.size()) < n3) n3 = static_cast<int>(data.size());
    jcopy(&data, 0, b.target[u], 0, n3);
    if (frames > 0) {
        st[u] |= 1;
        st[128 + u] = 0; st[256 + u] = frames; st[384 + u] = legs; st[512 + u] = 0;
    } else {
        for (int i = 3; i < b.n3(k); i += 3)
            b.set_entry(k, i / 3, rgb(at(b.target[u], i), at(b.target[u], i + 1), at(b.target[u], i + 2)));
        jcopy(b.target[u], 0, b.cur[u], 0, b.n3(k));
    }
}

void fade_from_current(Bank& b, int k, int mode, int colour, int frames, int legs) {   // method_54
    if (!b.ready(k)) return;
    const auto u = std::size_t(k);
    std::vector<int> data;
    if (mode == -1) {
        const int n3 = b.n3(k);
        if (n3 < 0) throw JavaError("NegativeArraySize");
        Bytes3 d = std::vector<int>(std::size_t(n3), 0);
        jcopy(b.base[u], 0, d, 0, n3);
        data = *d;
    } else {
        data = colours(b.cur[u], mode, colour, b.st[640 + u]);
    }
    fade_to(b, k, data, frames, legs);
}

int remaining(const Bank& b, int k) {                             // method_59
    const auto& st = b.st;
    const auto u = std::size_t(k);
    if ((st[u] & 1) && st[384 + u] != 0)
        return s32(static_cast<long long>(s32(static_cast<long long>(st[256 + u]) * st[384 + u])) + s32(static_cast<long long>(st[256 + u]) - st[128 + u]));
    return 0;
}

void keep_shown(Bank& b, int k) {                                 // method_60
    auto& st = b.st;
    const auto u = std::size_t(k);
    if (st[u] & 1) {
        const int t = b.t(k);
        for (int i = 0; i < b.n3(k); ++i) {
            if (!b.base[u]) null_error("base");
            put(b.base[u], i, lerp(at(b.cur[u], i) & 255, at(b.target[u], i) & 255, t, st[256 + u]));
        }
    } else {
        jcopy(b.target[u], 0, b.base[u], 0, b.n3(k));
    }
}

void pause(Bank& b, int k) { b.st[std::size_t(k)] |= 4; }
void resume(Bank& b, int k) { b.st[std::size_t(k)] &= -5; }
void finish(Bank& b, int k) {                                     // method_63
    auto& st = b.st;
    const auto u = std::size_t(k);
    if (st[u] & 1) {
        st[u] &= -5;
        st[128 + u] = s32(static_cast<long long>(st[256 + u]) - 1);
        st[384 + u] = 1;
    }
}
void show(Bank& b, int k) {                                       // method_67
    const auto u = std::size_t(k);
    if (!b.cur[u]) return;
    for (int i = 3; i < b.n3(k); i += 3)
        b.set_entry(k, i / 3, rgb(at(b.cur[u], i), at(b.cur[u], i + 1), at(b.cur[u], i + 2)));
}
void base_to_current(Bank& b, int k) {                            // method_69
    const auto u = std::size_t(k);
    jcopy(b.base[u], 0, b.cur[u], 0, b.n3(k));
}

// --------------------------------------------------------------------- blends
void blend(Bank& b, int k, int colour, int s, int first, int count) {   // method_70
    const auto u = std::size_t(k);
    if (!b.base[u]) return;
    const int end = span(b, k, first, count);
    const int ch[3] = {(colour >> 16) & 255, (colour >> 8) & 255, colour & 255};
    for (int i = s32(static_cast<long long>(first) * 3); i < end; i += 3)
        for (int j = 0; j < 3; ++j) {
            const int v = at(b.base[u], i + j) & 255;
            put(b.cur[u], i + j, s32(v + static_cast<long long>(jdiv(s32(static_cast<long long>(ch[j] - v) * s), 255))));
        }
}
void tint(Bank& b, int k, int colour, int s, int first, int count) {    // method_71 (start first * 9)
    const auto u = std::size_t(k);
    if (!b.base[u]) return;
    const int end = span(b, k, first, count);
    const int ch[3] = {(colour >> 16) & 255, (colour >> 8) & 255, colour & 255};
    for (int i = s32(static_cast<long long>(first) * 9); i < end; i += 3) {
        int v[3];
        for (int j = 0; j < 3; ++j) {
            const int c = at(b.base[u], i + j) & 255;
            v[j] = s32(c + static_cast<long long>(jdiv(s32(static_cast<long long>(ch[j] - c) * s), 255)));
        }
        const int y = std::min(255, jdiv(s32(static_cast<long long>(v[0]) + v[1] + v[2]), 3));
        for (int j = 0; j < 3; ++j) put(b.cur[u], i + j, jdiv(s32(static_cast<long long>(ch[j]) * y), 255));
    }
}
void rotate(Bank& b, int k, int first, int count) {               // method_75 kind 3
    const auto u = std::size_t(k);
    if (!b.cur[u]) return;
    const int i0 = s32(static_cast<long long>(first) * 3);
    const int end = span(b, k, first, count);
    int last[3];
    for (int j = 0; j < 3; ++j) last[j] = at(b.cur[u], static_cast<long long>(end) - 3 + j);
    for (long long i = static_cast<long long>(end) - 3; i > i0; i -= 3)
        for (int j = 0; j < 3; ++j) put(b.cur[u], i + j, at(b.cur[u], i - 3 + j));
    for (int j = 0; j < 3; ++j) put(b.cur[u], static_cast<long long>(i0) + j, last[j]);
}
void mix(Bank& b, int k, int s, int first, int count) {           // method_75 kinds 4 / 7
    const auto u = std::size_t(k);
    if (!b.base[u]) return;
    const int end = span(b, k, first, count);
    for (int i = s32(static_cast<long long>(first) * 9); i < end; ++i) {
        const int v = at(b.base[u], i) & 255;
        put(b.cur[u], i, s32(v + static_cast<long long>(jdiv(s32(static_cast<long long>((at(b.target[u], i) & 255) - v) * s), 255))));
    }
}
void fx_set(Bank& b, int k, int kind, int colour, int s, int first, int count, int frames, bool reverse, int delay) {
    const auto o = std::size_t(k) << 3;
    auto& f = b.fx;
    f[o] = kind; f[o + 1] = colour; f[o + 2] = s; f[o + 3] = first; f[o + 4] = count;
    f[o + 6] = 0; f[o + 7] = frames;
    if (reverse) f[o] |= 256;
    f[o + 5] = delay;
}
void fx_clear(Bank& b, int k) {
    const auto o = std::size_t(k) << 3;
    for (std::size_t j : {0, 1, 2, 3, 4, 6, 7}) b.fx[o + j] = 0;
}
bool fx_active(const Bank& b, int k) { return (b.fx[std::size_t(k) << 3] & 0xFF) != 0; }

void step_fx(Bank& b) {                                           // method_75
    auto& f = b.fx;
    for (int k = 0; k < slots; ++k) {
        const auto o = std::size_t(k) << 3;
        const int kind = f[o] & 0xFF;
        if (kind == 0) continue;
        if (f[o + 5] > 0) { --f[o + 5]; continue; }
        bool advance = true;
        int s = f[o + 2];
        if (f[o + 7] > 0) {
            s = jdiv(s32(static_cast<long long>(f[o + 6]) * f[o + 2]), f[o + 7]);
            if (f[o] & 256) s = s32(static_cast<long long>(f[o + 2]) - s);
        }
        if (kind == 1 || kind == 5) blend(b, k, f[o + 1], s, f[o + 3], f[o + 4]);
        else if (kind == 2 || kind == 6) tint(b, k, f[o + 1], s, f[o + 3], f[o + 4]);
        else if (kind == 3) { rotate(b, k, f[o + 3], f[o + 4]); advance = false; }
        else if (kind == 4 || kind == 7) mix(b, k, s, f[o + 3], f[o + 4]);
        show(b, k);
        if (advance) {
            f[o + 6] = s32(static_cast<long long>(f[o + 6]) + 1);
            if (f[o + 6] > f[o + 7]) {
                if (kind >= 5) { f[o + 6] = 0; f[o] ^= 256; }
                else fx_clear(b, k);
            }
        }
    }
}

void load(Bank& b, int k, const std::vector<std::array<std::uint8_t, 3>>& palette, int n) {
    const auto u = std::size_t(k);
    std::vector<std::int32_t> entries;
    for (const auto& c : palette) entries.push_back(rgb(c[0], c[1], c[2]));
    b.pal[u] = entries;
    b.dirty[u] = true;
    b.st[640 + u] = n;
    if (n <= 0) { b.st[640 + u] = 0; b.base[u].reset(); b.cur[u].reset(); b.target[u].reset(); return; }
    std::vector<int> bytes(std::size_t(n) * 3, 0);
    for (std::size_t i = 0; i < std::size_t(n) && i < palette.size(); ++i)
        for (std::size_t j = 0; j < 3; ++j) bytes[i * 3 + j] = palette[i][j];
    b.base[u] = bytes;
    b.cur[u] = bytes;
    b.target[u] = std::vector<int>(bytes.size(), 0);
}
void unload(Bank& b, int k) {
    const auto u = std::size_t(k);
    b.st[u] = 0;                                                // method_66: the fade stops; the colour count stays
    b.base[u].reset(); b.cur[u].reset(); b.target[u].reset(); b.pal[u].reset();
    b.dirty[u] = true;
}

// ------------------------------------------------------------------------ ops
void Selection::mark(int i, bool on) {                            // method_381
    const int w = jdiv(i, 32);
    const std::uint32_t m = 1u << (s32(static_cast<long long>(i) - static_cast<long long>(w) * 32) & 31);
    if (w < 0 || w >= 13) throw JavaError("index");
    auto& word = bits[std::size_t(w)];
    word = on ? static_cast<int>(static_cast<std::uint32_t>(word) | m) : static_cast<int>(static_cast<std::uint32_t>(word) & ~m);
}
bool Selection::marked(int i) const {
    return (static_cast<std::uint32_t>(bits[std::size_t(i / 32)]) >> (i % 32)) & 1u;
}
void Selection::refresh_for(int frames) { refresh = std::max(refresh, frames); }
void Selection::select(int kind, int mask) {                     // method_385
    bits.fill(0);
    if (kind == 0) {
        if (mask & 2)
            for (const Chara& c : charas) if ((c.flags & 2048) == 2048 && c.picture != -1) mark(c.picture, true);
        if (mask & 1) for (int j = 0; j < 2; ++j) mark(32 + j, sheets[std::size_t(j)] != -1);
        if (mask & 4) {
            for (int j = 0; j < 16; ++j) mark(35 + j, true);
            for (int j = 0; j < 50; ++j) {
                const int r = 78 + j - ref_base;
                if (r < 0 || std::size_t(r) >= refs.size()) throw JavaError("index");
                mark(51 + j, refs[std::size_t(r)] + 1 > 1);
            }
        }
    } else if (kind == 1) {
        for (const Chara& c : charas)
            if (c.id == mask) {
                if ((c.flags & 2048) == 2048 && c.picture != -1) mark(c.picture, true);
                return;
            }
        null_error("chara");
    }
}
std::vector<int> Selection::selected() const {
    std::vector<int> out;
    for (int i = 0; i < 101; ++i) if (marked(i)) out.push_back(27 + i);
    return out;
}

int recolour(Bank& b, Selection& sel, int mode, int colour, int frames, int legs, int kind, int mask, bool from_current) {
    sel.select(kind, mask);
    for (int k : sel.selected()) {
        if (from_current) fade_from_current(b, k, mode, colour, frames, legs);
        else if (b.base[std::size_t(k)]) fade_to(b, k, colours(b.base[std::size_t(k)], mode, colour, b.st[std::size_t(640 + k)]), frames, legs);
    }
    if (sel.marked(32) || sel.marked(33)) sel.refresh_for(s32((static_cast<long long>(frames) + 1) * legs));
    const auto s = sel.selected();
    return s.empty() ? -1 : s.front();
}
void control(Bank& b, Selection& sel, int ctl, int kind, int mask) {   // method_384
    sel.select(kind, mask);
    for (int k : sel.selected()) {
        if (ctl == 0) {
            if (running(b, k)) pause(b, k);
            else { resume(b, k); if (kind == 0 && (mask & 1)) sel.refresh_for(remaining(b, k)); }
        } else if (ctl == 1) keep_shown(b, k);
        else if (ctl == 2) { finish(b, k); if (kind == 0 && (mask & 1)) sel.refresh_for(2); }
    }
}
void run_op(Bank& b, Selection& sel, const std::vector<std::uint8_t>& op, std::array<int, 17>& frame) {
    const auto o = [&](std::size_t i) -> int { if (i >= op.size()) throw JavaError("index"); return op[i]; };
    const int code = o(0);
    if (code == 0x27) {
        if (std::size_t(o(1)) >= op_modes.size()) throw JavaError("index");
        const int colour = o(2) << 16 | o(3) << 8 | o(4);
        const int first = recolour(b, sel, op_modes[std::size_t(o(1))], colour, o(5), o(6), o(7), o(8), o(10) != 0);
        if (o(9) && o(6) != 0 && first != -1) {                   // the wait (kind 13), method_476
            frame[11] = 1; frame[12] = 13; frame[13] = first;
            frame[14] = 1; frame[15] = 0x20100; frame[16] = 0;
        }
    } else if (code == 0x28 || code == 0x29) {
        control(b, sel, code == 0x28 ? 0 : 1, o(1), o(2));
    } else {
        throw JavaError("palette op");
    }
}

}  // namespace trainman::mpal
