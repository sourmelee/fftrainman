// The Mobile effect engine (class_12 / class_4 / class_18 / class_16's loop), transcribed from
// FFOracle ffd/mobile/effects.py at the pinned revision (jar-verified with the JVM oracle).
// Field numbers in comments are the research decompile's. Contract trainman/mobile-effects-v1.
#include "trainman/mobile_effects.hpp"
#include <algorithm>
#include <cmath>

namespace trainman::mfx {
namespace {
int s16(const Bytes& b, int o) { const int v = (int(b.at(std::size_t(o))) << 8) | int(b.at(std::size_t(o) + 1)); return v & 0x8000 ? v - 0x10000 : v; }
int s8(int v) { v &= 255; return v & 0x80 ? v - 256 : v; }
int u8(const Bytes& b, int o) { return int(b.at(std::size_t(o))); }
std::uint32_t u32(const Bytes& b, int o) {
    if (o < 0 || std::size_t(o) + 4 > b.size()) return 0;
    return std::uint32_t(b[std::size_t(o)]) << 24 | std::uint32_t(b[std::size_t(o) + 1]) << 16 | std::uint32_t(b[std::size_t(o) + 2]) << 8 | b[std::size_t(o) + 3];
}
int ftoi(float v) {                                    // Java (int) of a float
    if (std::isnan(v)) return 0;
    if (v >= 2147483647.0f) return 2147483647;
    if (v <= -2147483648.0f) return -2147483647 - 1;
    return int(v);
}
constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
float fsin(float deg) { return float(std::sin(double(deg) * kDegToRad)); }
float fcos(float deg) { return float(std::cos(double(deg) * kDegToRad)); }
int half(int mode, int size) { return mode == 1 ? -(size >> 1) : mode == 2 ? size >> 1 : 0; }   // method_531
bool has_entry(const Bytes& pack, int entry) {
    const int p = entry << 2;
    if (entry < 0 || std::size_t(p) + 8 > pack.size()) return false;
    return std::int64_t(u32(pack, p + 4)) - std::int64_t(u32(pack, p)) > 0;
}
constexpr int kFlip[8] = {0, 1, 2, 3, 4, 6, 7, 5};      // class_18 attribute -> stub flip mode
}  // namespace

int jdiv(int a, int b) { return a / b; }                // C++ truncates toward zero, like Java
int jmod(int a, int b) { return a % b; }

int curve(int a, int b, int c, int d, int u) {
    const int u2 = (u * u) >> 8, u3 = (u2 * u) >> 8;
    const int pb = b << 8, pc = c << 8;
    int tb = jdiv((c - a) << 8, 2), tc = jdiv((d - b) << 8, 2);
    if (a == b) tb = (tb << 1) - tc;
    else if (c == d) tc = (tc << 1) - tb;
    return (((u3 << 1) - u2 * 3 + 256) * pb + (u3 * -2 + u2 * 3) * pc + (u3 - (u2 << 1) + u) * tb + (u3 - u2) * tc) >> 8 >> 8;
}

// ---------------------------------------------------------------------------- class_18
void Picture::reset() {
    kind = 0; slots.clear(); ids.clear(); n_images = n_sprites = n_anims = 0;
    loaded = rect_locked = false; rx = ry = rw = rh = 0; special = special_t = 0;
    x = y = ox = oy = 0; align_x = align_y = 2; anim = frame = 0; forced = -1;
    counter = ticks = 0; speed = 16; alpha = 255; color = 0; prio = 0; flags = 0;
    data = nullptr; o_img = o_spr = o_anm = 0;
}
void Picture::bind(int slot, int img) {
    if (kind == 0) { if (slots.empty()) { n_images = 1; slots = {img}; } }
    else if (slot >= 0 && std::size_t(slot) < slots.size()) slots[std::size_t(slot)] = img;
}
void Picture::copy_from(const Picture& o) {
    reset();
    kind = o.kind; n_images = o.n_images;
    if (kind == 1) ids = o.ids;
    if (!o.slots.empty()) slots.assign(o.slots.begin(), o.slots.begin() + std::min<std::ptrdiff_t>(n_images, std::ptrdiff_t(o.slots.size())));
    o_img = o.o_img; o_spr = o.o_spr; o_anm = o.o_anm; n_sprites = o.n_sprites; n_anims = o.n_anims;
    rx = o.rx; ry = o.ry; rw = o.rw; rh = o.rh; data = o.data;
}
void Picture::clone_from(const Picture& o) { copy_from(o); loaded = o.loaded; flags = o.flags & 15; }
void Picture::load(const Bytes& d, int off) {
    reset();
    data = &d; kind = 1;
    o_img = off + s16(d, off); o_spr = off + s16(d, off + 2); o_anm = off + s16(d, off + 4);
    n_images = u8(d, o_img);
    const bool has = u8(d, o_img + 1) != 0;
    for (int k = 0; k < n_images; ++k) ids.push_back(has ? s16(d, o_img + 2 + 2 * k) : -1);
    slots = ids;
    n_sprites = u8(d, o_spr); n_anims = u8(d, o_anm);
}
void Picture::play(int a) {
    if (a < 0 || a >= n_anims) return;
    anim = a; frame = counter = ticks = 0; speed = 16; alpha = 255; flags &= ~16;
}
void Picture::tween_rect(int x0, int y0, int w, int h, int n) {
    if (n <= 0) return;
    tw = {rx, ry, rw, rh, x0, y0, w, h, 0, n};
    set_flag(128);
}
void Picture::tween_size(int w, int h, int n) {
    if (n <= 0) return;
    tw[2] = rw; tw[3] = rh; tw[6] = w; tw[7] = h; tw[8] = 0; tw[9] = n;
    set_flag(128);
}
void Picture::tween_alpha(int a, int b, int n) {
    if (n <= 0) return;
    atw = {a, b, 0, n};
    set_flag(64);
}
void Picture::tick() {
    ++ticks;
    if (flags & 48) return;
    // A monster that changes its form while it fades gives the new picture its flags but not the fade (class_16.method_649, `var3`):
    // the phone's program divides by zero there and stops. Here such a fade is over at once (ENHANCEMENT; formation 11 of the last chapter).
    if ((flags & 128) && tw[9] == 0) clear_flag(128);
    if ((flags & 64) && atw[3] == 0) clear_flag(64);
    if (special != 0) ++special_t;
    if ((kind == 0 || kind == 2 || kind == 3) && (flags & 128)) {
        const int t = tw[8], n = tw[9];
        rx = tw[0] + jdiv((tw[4] - tw[0]) * t, n); ry = tw[1] + jdiv((tw[5] - tw[1]) * t, n);
        rw = tw[2] + jdiv((tw[6] - tw[2]) * t, n); rh = tw[3] + jdiv((tw[7] - tw[3]) * t, n);
        if (++tw[8] > tw[9]) clear_flag(128);
    }
    if (flags & 64) {
        alpha = atw[0] + jdiv((atw[1] - atw[0]) * atw[2], atw[3]);
        if (++atw[2] > atw[3]) clear_flag(64);
    }
    if (kind == 1 && data) {
        const Bytes& d = *data;
        const int pa = o_anm + s16(d, o_anm + 1 + (anim << 1));
        for (int guard = 0; guard < 4096; ++guard) {
            const int pf = pa + s16(d, pa + 3 + (frame << 1));
            const int need = u8(d, pf) << 4;
            if (counter < need) { counter += speed; return; }
            counter -= need;
            const int lf = u8(d, pa + 1), lt = u8(d, pa + 2);
            if (lt - lf > 0 && frame == lt) frame = lf; else ++frame;
            if (frame >= u8(d, pa)) --frame;
        }
    }
}

int Picture::bounds(int which) const {
    if (kind != 1 || !data || slots.empty() || (flags & 32)) return 0;
    const Bytes& d = *data;
    const bool fx = flags & 2, fy = flags & 4, ft = flags & 8;
    const int pa = o_anm + s16(d, o_anm + 1 + (anim << 1));
    int q = pa + s16(d, pa + 3 + (current_frame() << 1));
    const int n = u8(d, q + 1);
    q += 2;
    int x0 = 65535, x1 = -65535, y0 = 65535, y1 = -65535;
    for (int part = 0; part < n; ++part) {
        const int fl = u8(d, q++);
        int spr = u8(d, q++), attr = 0, x, y;
        if (fl & 8) x = s8(u8(d, q++)) << 3; else if (fl & 128) x = s8(u8(d, q++)); else { x = s16(d, q); q += 2; }
        if (fl & 4) y = s8(u8(d, q++)) << 3; else if (fl & 64) y = s8(u8(d, q++)); else { y = s16(d, q); q += 2; }
        if (fl & 32) attr = u8(d, q++);
        if (fl & 16) ++q;
        spr = n_images > 1 ? o_spr + 1 + spr * 5 : o_spr + 1 + (spr << 2);
        const int w = u8(d, spr + 2), h = u8(d, spr + 3);
        if (fx) { x = -x; if (attr & 4) { x -= h; attr ^= 2; } else { x -= w; attr ^= 1; } }
        if (fy) { y = -y; if (attr & 4) { y -= w; attr ^= 1; } else { y -= h; attr ^= 2; } }
        if (ft) { const int t = x; x = y; y = (attr & 4) ? -t - h : -t - w; }
        x0 = std::min(x0, x); x1 = std::max(x1, x + w); y0 = std::min(y0, y); y1 = std::max(y1, y + h);
    }
    switch (which) {
    case 0: return std::abs(x1 - x0);
    case 1: return std::abs(y1 - y0);
    case 2: return y0;
    case 3: return y1;
    case 4: return x0;
    case 5: return x1;
    default: return 0;
    }
}

// ---------------------------------------------------------------------------- class_4
void Obj::reset() {
    const int id = ident;
    Picture p = std::move(pic);
    *this = Obj{};
    ident = id;
    pic = std::move(p);
    pic.reset();
}
void Obj::place(int x, int y) { px = sx = tx = x; py = sy = ty = y; mt = mn = 0; }
void Obj::move(int x, int y, int n, int after) {
    flags &= ~257; flags |= 1;
    sx = px; sy = py; tx = x; ty = y; mt = 0; mn = n; after_anim = after;
}
void Obj::curve_to(int x1, int y1, int x2, int y2, int x3, int y3, int n) {
    flags &= ~257; flags |= 256;
    sx = px; sy = py; cx1 = x1; cy1 = y1; cx2 = x2; cy2 = y2; tx = x3; ty = y3; mt = 0; mn = n;
}
void Obj::wobble(int axis, int amp, int n) { flags &= ~14; flags |= 2; wk = axis; wa = amp; wt = 0; wn = n; }
void Obj::update() {
    if (flags & 128) return;
    bool mirror = (flags & 16) != 0;
    if (flags & 4096) mirror = !mirror;
    if (flags & 1) {
        if (mt >= mn) {
            px = tx; py = ty;
            if (after_anim >= 0) { pic.play(after_anim); after_anim = -1; }
            flags &= ~1;
        } else {
            px = sx + jdiv((tx - sx) * mt, mn); py = sy + jdiv((ty - sy) * mt, mn); ++mt;
        }
    } else if (flags & 256) {
        if (mt >= mn) { px = cx2; py = cy2; flags &= ~256; }
        else {
            const int u = jdiv(mt << 8, mn);
            px = curve(sx, cx1, cx2, tx, u); py = curve(sy, cy1, cy2, ty, u); ++mt;
        }
    }
    int x = px, y = py;
    if (flags & 6) {
        if (wt >= wn) { wa = wt = wn = 0; flags &= ~6; }
        else {
            int a = jdiv(wt * 180, wn);
            if (flags & 4) a <<= 1;
            const float s = fsin(float(jmod(a, 360))) * float(wa);
            if (wk == 0) y = ftoi(float(y) - s);
            else if (wk == 1) x = ftoi(float(x) - (mirror ? -s : s));
            else if (wk == 2) {
                float vx = float(tx - sx), vy = float(ty - sy);
                float d = vx * vx + vy * vy;
                if (d != 0.0f) {
                    d = float(std::sqrt(double(d)));
                    vx = (vx * s) / d;
                    const float ny = (vy * s) / d;
                    x = ftoi(float(x) - (mirror ? -ny : ny));
                    y = ftoi(float(y) + vx);
                }
            }
            ++wt;
        }
    }
    if (flags & 8) {
        if (ot >= on) { ot = on = 0; flags &= ~8; }
        else {
            const int r = or0 + jdiv((or1 - or0) * ot, on);
            const int ang = oa + os * ot;
            const float s = fsin(float(ang)) * float(r);
            x = ftoi(float(x) + (mirror ? -s : s));
            y = ftoi(float(y) - fcos(float(ang)) * float(r));
            ++ot;
        }
    }
    dx = x - sx; dy = y - sy;
    pic.x = x; pic.y = y;
    if (mirror) pic.set_flag(2); else pic.clear_flag(2);
    if (flags & 32) pic.set_flag(4); else pic.clear_flag(4);
    if (flags & 64) pic.set_flag(8); else pic.clear_flag(8);
    pic.tick();
}

// ---------------------------------------------------------------------------- class_12 record
int Record::param(int k) const { return s16(*data, params + (k << 1)) + params; }
int Record::motion(int k) const { return s16(*data, motions + (k << 1)) + motions; }
int Record::event(int k) const { return events_wide ? s16(*data, events + (k << 1)) + events : u8(*data, events + k) + events; }
int Record::variant_palette(int variant, int layer, int image) const {
    const Bytes& d = *data;
    int p = variants_wide ? s16(d, variants + (variant << 1)) + variants : u8(d, variants + variant) + variants;
    p += u8(d, p + layer);
    return u8(d, p + image);
}

int record_offset(const Bytes& btlefc, int bank, int entry) {
    if (bank < 0 || bank >= int(u32(btlefc, 0) / 4) - 1) return -1;
    const int b = int(u32(btlefc, bank << 2));
    if (entry < 0 || entry >= int(u32(btlefc, b) / 4) - 1) return -1;
    const int a = int(u32(btlefc, b + (entry << 2))), next = int(u32(btlefc, b + ((entry + 1) << 2)));
    if (next - a <= 0) return -1;
    return a + b;
}

std::optional<Record> parse_record(const Bytes& d, int bank, int entry) {
    const int off = record_offset(d, bank, entry);
    if (off < 0) return std::nullopt;
    Record r;
    r.data = &d; r.base = off; r.bank = bank; r.entry = entry;
    r.duration = s16(d, off);
    int p = off + 2;
    r.params = s16(d, p) + off; r.n_params = s16(d, r.params); r.params += 2; p += 2;
    r.motions = s16(d, p) + off; r.n_motions = s16(d, r.motions); r.motions += 2; p += 2;
    r.events = s16(d, p) + off;
    int v = u8(d, r.events); r.n_events = v & 127; r.events_wide = (v & 128) != 0; r.events += 1; p += 2;
    r.variants = s16(d, p) + off;
    v = u8(d, r.variants); r.n_variants = v & 127; r.variants_wide = (v & 128) != 0; r.variants += 1; p += 2;
    const int n_layers = u8(d, p++);
    for (int l = 0; l < n_layers; ++l) {
        Layer L;
        const int flag = u8(d, p);
        L.type = flag & 3;
        L.ident = s16(d, p + 1) & 0xFFFF;
        p += 3;
        for (int t = 0; t < 2; ++t)
            if (flag & (1 << (7 - t))) { L.loops[std::size_t(t)] = {u8(d, p), u8(d, p + 1)}; p += 2; }
        for (int t = 0; t < 2; ++t) {
            const int n = u8(d, p);
            for (int k = 0; k < n; ++k) L.keys[std::size_t(t)].emplace_back(u8(d, p + 1 + 2 * k), u8(d, p + 2 + 2 * k));
            p += 1 + 2 * n;
        }
        r.layers.push_back(std::move(L));
    }
    return r;
}

// ---------------------------------------------------------------------------- class_12 running
Effect::Effect(Record r, Engine& engine) : rec(std::move(r)), engine_(engine) {
    const std::size_t n = rec.layers.size();
    objs.assign(n, nullptr); lflags.assign(n, 0); prio0.assign(n, -1);
    cursor.assign(2 * n, 0); mstate.assign(3 * n, 0);
}
void Effect::start() {
    alive = true; wait = 0; eflags = 0; t = 0; ev = 0;
    for (std::size_t i = 0; i < objs.size(); ++i) {
        cursor[2 * i] = cursor[2 * i + 1] = 0;
        mstate[3 * i] = mstate[3 * i + 1] = mstate[3 * i + 2] = 0;
        prio0[i] = objs[i] ? objs[i]->pic.prio : -1;
    }
    if (base) { bx = base->pic.x; by = base->pic.y; }
    if (target) { tx = target->pic.x; ty = target->pic.y; }
}
std::pair<int, int> Effect::point(int src, int ha, int va, int x, int y, int lf) const {
    const bool mx = (eflags & 2) != 0, my = (eflags & 4) != 0;
    int ox = x, oy = y, px = 0, py = 0;
    const Obj* o = src == 1 ? base : src == 2 ? target : nullptr;
    if (o) {
        if (lf & 1) {
            if (src == 1 ? (lf & 512) : (lf & 1024)) { px = src == 1 ? bx : tx; py = src == 1 ? by : ty; }
            else { px = o->pic.x; py = o->pic.y; }
        } else { px = o->ax; py = o->ay; }
        ox = x + half(ha, o->pic.rw); oy = y + half(va, o->pic.rh);
    }
    if (src != 0) { px = mx ? px - ox : px + ox; py = my ? py - oy : py + oy; }
    else { px += ox; py += oy; }
    if (eflags & 512) {
        const int ax = mx ? px + x : px - x, ay = my ? py + y : py - y;
        bool cx = false, cy = false;
        if (ax < margin_x) { px = margin_x; cx = true; } else if (ax > 240 - margin_x) { px = 240 - margin_x; cx = true; }
        if (ay < margin_y) { py = margin_y; cy = true; } else if (ay > 184 - margin_y) { py = 184 - margin_y; cy = true; }
        if (cx) px = mx ? px - x : px + x;
        if (cy) py = my ? py - y : py + y;
    }
    return {px, py};
}
int Effect::key(int track, int idx) const {
    const auto& keys = rec.layers[std::size_t(track / 2)].keys[std::size_t(track % 2)];
    return idx >= 0 && std::size_t(idx) < keys.size() ? keys[std::size_t(idx)].second : -1;
}
int Effect::loop(int track, int time) {
    const auto& L = rec.layers[std::size_t(track / 2)];
    const auto [start, end] = L.loops[std::size_t(track % 2)];
    int v = time;
    if (end - start > 0 && time > start) {
        v = start + jmod(time - start, end - start);
        if (v == start) {
            const auto& keys = L.keys[std::size_t(track % 2)];
            for (std::size_t i = 0; i < keys.size(); ++i) if (keys[i].first == v) { cursor[std::size_t(track)] = int(i); break; }
        }
    }
    return v;
}
void Effect::update() {
    if (eflags & 1) return;
    if (--wait + 1 > 0) return;
    const Bytes& d = *rec.data;
    if (ev < rec.n_events) {
        int p = rec.event(ev);
        if (t == u8(d, p)) {
            const int fl = u8(d, p + 1);
            p += 2;
            if (fl & 120) {
                const std::uint32_t col = u32(d, p);
                if (fl & 8) engine_.flash_fade(col, col, 0);
                if (fl & 16) engine_.flash_off();
                if (fl & 32) {
                    const int nxt = next_event_with(t + 1, 64);
                    if (nxt >= 0) engine_.flash_fade(col, u32(d, nxt + 1), u8(d, nxt) - t);
                }
                if (fl & 64) engine_.flash_fade(col, col, 0);
                p += 4;
            }
            if (fl & 1) { if (!(eflags & 256)) engine_.sound(u8(d, p)); p += 1; }
            if (fl & 2) { engine_.flash_burst(u32(d, p)); p += 4; }
            if (fl & 4) { if (u8(d, p) == 1) release_queued(); }   // 2 = method_726 (battle side)
            ++ev;
        }
    }
    for (std::size_t li = 0; li < rec.layers.size(); ++li) { param_track(int(li)); motion_track(int(li)); }
    if (++t >= rec.duration) {
        if (!queued.empty()) release_queued();
        alive = false;
    }
}
int Effect::next_event_with(int from, int bit) const {
    const Bytes& d = *rec.data;
    for (int k = 0; k < rec.n_events; ++k) {
        const int p = rec.event(k);
        if (u8(d, p) >= from && (u8(d, p + 1) & bit)) return p;
    }
    return -1;
}
void Effect::release_queued() {
    for (Effect* e : queued) {
        e->eflags &= ~1;
        for (Obj* o : e->objs) if (o) o->clear_flag(128);
    }
    queued.clear();
}
void Effect::param_track(int li) {
    const int tr = li << 1;
    const auto& keys = rec.layers[std::size_t(li)].keys[0];
    const int time = loop(tr, t);
    const int cur = cursor[std::size_t(tr)];
    if (cur >= int(keys.size())) return;
    const auto [fr, ri] = keys[std::size_t(cur)];
    if (time != fr) return;
    int dt = 0, nri = -1;
    if (std::size_t(cur) + 1 < keys.size()) { dt = keys[std::size_t(cur) + 1].first - time; nri = keys[std::size_t(cur) + 1].second; }
    if (ri >= 0 && ri < rec.n_params) apply_param(li, ri, nri, dt);
    ++cursor[std::size_t(tr)];
}
void Effect::apply_param(int li, int ri, int nri, int dt) {
    const Bytes& d = *rec.data;
    const int ltype = rec.layers[std::size_t(li)].type;
    const int lf = lflags[std::size_t(li)];
    Obj* o = objs[std::size_t(li)];
    if (!o) return;
    Picture& pic = o->pic;
    int q = rec.param(ri);
    const int a = u8(d, q), b = u8(d, q + 1);
    q += 2;
    const int vis = a & 3;
    if (!(lf & 4)) {
        bool fx = (a & 128) != 0, fy = (a & 64) != 0;
        const bool ft = (a & 32) != 0;
        if (eflags & 8) fx = !fx;
        if (eflags & 16) fy = !fy;
        if (fx) o->set_flag(16); else o->clear_flag(16);
        if (fy) o->set_flag(32); else o->clear_flag(32);
        if (ft) o->set_flag(64); else o->clear_flag(64);
    }
    if (vis == 1) { pic.set_flag(32); return; }
    pic.clear_flag(32);
    if (ltype == 0) {
        if (!pic.rect_locked) pic.set_rect(u8(d, q), u8(d, q + 1), u8(d, q + 2), u8(d, q + 3));
        q += 4;
    } else if (ltype == 1) {
        pic.play(u8(d, q)); q += 1;
        if (vis == 0) { if (a & 16) { pic.speed = u8(d, q); q += 1; } }
        else if (vis == 2) { pic.frame = u8(d, q); pic.set_flag(16); q += 1; }
    } else if (ltype == 2) {
        pic.color = ((std::uint32_t(u8(d, q)) << 16 | std::uint32_t(u8(d, q + 1)) << 8 | std::uint32_t(u8(d, q + 2))) << 8);
        q += 3;
        pic.rw = u8(d, q); pic.rh = u8(d, q + 1); q += 2;
    } else if (ltype == 3) {
        q += 1; pic.rw = u8(d, q); pic.rh = u8(d, q + 1); q += 2;
    }
    if (b & 64) {
        int al = u8(d, q++);
        if (base && (lf & 2048)) al = jdiv(base->pic.alpha * al, 255);
        if (target && (lf & 4096)) al = jdiv(target->pic.alpha * al, 255);
        pic.alpha = al;
    } else if (b & 32) {
        int al = 255;
        if (base && (lf & 2048)) al = jdiv(base->pic.alpha * 255, 255);
        if (target && (lf & 4096)) al = jdiv(target->pic.alpha * al, 255);
        pic.alpha = al;
    }
    if (b & 128) pic.prio = u8(d, q++);
    else if (prio0[std::size_t(li)] >= 0) pic.prio = prio0[std::size_t(li)];
    if (b & 16) { pic.align_x = 1 << ((b >> 2) & 3); pic.align_y = 1 << (b & 3); }
    else pic.align_x = pic.align_y = 2;
    if (nri < 0 || nri >= rec.n_params) return;
    int q2 = rec.param(nri);
    const int na = u8(d, q2), nb = u8(d, q2 + 1);
    q2 += 2;
    const int nvis = na & 3;
    if (ltype == 0) { if (!pic.rect_locked && (a & 16)) pic.tween_rect(u8(d, q2), u8(d, q2 + 1), u8(d, q2 + 2), u8(d, q2 + 3), dt); q2 += 4; }
    else if (ltype == 1) { q2 += 1; if (nvis == 0) { if (na & 16) q2 += 1; } else if (nvis == 2) q2 += 1; }
    else if (ltype == 2) { if (a & 16) pic.tween_size(u8(d, q2 + 3), u8(d, q2 + 4), dt); q2 += 5; }
    else if (ltype == 3) { if (a & 16) pic.tween_size(u8(d, q2 + 1), u8(d, q2 + 2), dt); q2 += 3; }
    if (b & 32) {
        int al = 255;
        if (nb & 64) al = u8(d, q2);
        if (base && (lf & 2048)) al = jdiv(base->pic.alpha * al, 255);
        if (target && (lf & 4096)) al = jdiv(target->pic.alpha * al, 255);
        pic.tween_alpha(pic.alpha, al, dt);
    }
}
void Effect::motion_track(int li) {
    const int tr = (li << 1) + 1;
    const Bytes& d = *rec.data;
    const auto& keys = rec.layers[std::size_t(li)].keys[1];
    const int time = loop(tr, t);
    const int cur = cursor[std::size_t(tr)];
    if (cur >= int(keys.size()) || time != keys[std::size_t(cur)].first) return;
    const int prev = key(tr, cur - 1), self = key(tr, cur), nxt = key(tr, cur + 1), nxt2 = key(tr, cur + 2);
    ++cursor[std::size_t(tr)];
    Obj* o = objs[std::size_t(li)];
    if (!o) return;
    int q = rec.motion(self);
    const int m = u8(d, q), mx = s16(d, q + 1), my = s16(d, q + 3);
    mstate[std::size_t(li) * 3] = m; mstate[std::size_t(li) * 3 + 1] = mx; mstate[std::size_t(li) * 3 + 2] = my;
    q += 5;
    const int fl = u8(d, q++);
    int& lfl = lflags[std::size_t(li)];
    lfl = (lfl & ~3) | ((m >> 2) & 3);
    const auto [x0, y0] = point(m & 3, (m >> 4) & 3, (m >> 6) & 3, mx, my, lfl);
    o->place(x0, y0);
    int amp = 0, axis = 0, oa = 0, os = 0, or0 = 0, or1 = 0;
    if (fl & 6) { amp = s8(u8(d, q)); axis = u8(d, q + 1); q += 2; }
    if (fl & 8) { oa = s16(d, q); os = s16(d, q + 2); or0 = u8(d, q + 4); or1 = u8(d, q + 5); }
    if (cursor[std::size_t(tr)] >= int(keys.size())) return;
    const int n = keys[std::size_t(cur) + 1].first - time;
    auto at = [&](int rec_index) {
        const int qq = rec.motion(rec_index);
        const int mm = u8(d, qq);
        const int lf2 = (lfl & ~3) | ((mm >> 2) & 3);
        return point(mm & 3, (mm >> 4) & 3, (mm >> 6) & 3, s16(d, qq + 1), s16(d, qq + 3), lf2);
    };
    const int q2 = rec.motion(nxt);
    if (fl & 1) {
        const auto [x1, y1] = at(nxt);
        o->move(x1, y1, n, -1);
    } else if (fl & 16) {
        const auto [xb, yb] = at(nxt);
        if ((u8(d, q2 + 5) & 16) && nxt2 >= 0) {
            const auto [xc, yc] = at(nxt2);
            o->curve_to(x0, y0, xb, yb, xc, yc, n);
        } else if (prev >= 0 && (u8(d, rec.motion(prev) + 5) & 16)) {
            const auto [xc, yc] = at(nxt2);
            o->place(xc, yc);
            o->curve_to(x0, y0, xb, yb, xb, yb, n);
        } else o->move(xb, yb, n, -1);
    }
    if (fl & 2) o->wobble(axis, amp, n);
    else if (fl & 4) { o->flags = (o->flags & ~14) | 4; o->wk = axis; o->wa = amp; o->wt = 0; o->wn = n; }
    if (fl & 8) { o->flags = (o->flags & ~14) | 8; o->oa = oa; o->os = os; o->or0 = or0; o->or1 = or1; o->ot = 0; o->on = n; }
}
void Effect::follow() {
    for (std::size_t li = 0; li < objs.size(); ++li) {
        Obj* o = objs[li];
        if (!(lflags[li] & 2) || !o) continue;
        const int m = mstate[3 * li];
        const auto [px, py] = point(m & 3, (m >> 4) & 3, (m >> 6) & 3, mstate[3 * li + 1], mstate[3 * li + 2], lflags[li]);
        o->pic.x = px + o->dx; o->pic.y = py + o->dy;
    }
}

// ---------------------------------------------------------------------------- class_16 pools
Engine::Engine(Bytes fx, Bytes anm, bool left) : btlefc(std::move(fx)), btlanm(std::move(anm)), party_left(left) {}
Obj* Engine::new_obj() {
    storage_.push_back(std::make_unique<Obj>());
    Obj* o = storage_.back().get();
    o->ident = next_obj_++;
    o->active = true;
    objects_.push_back(o);
    return o;
}
Obj* Engine::actor(int x, int y) {
    Obj* o = new_obj();
    o->actor = true; o->place(x, y); o->anchor(x, y);
    return o;
}
void Engine::free_obj(Obj* o) {
    if (!o || o->actor) return;
    const auto it = std::find(objects_.begin(), objects_.end(), o);
    if (it == objects_.end()) return;
    objects_.erase(it);
    storage_.erase(std::remove_if(storage_.begin(), storage_.end(), [&](const auto& p) { return p.get() == o; }), storage_.end());
}
int Engine::slot(const ImageRef& ref) {
    const auto it = slot_of_.find(ref);
    if (it != slot_of_.end()) return it->second;
    const int s = 26 + int(slot_of_.size());
    slot_of_[ref] = s; slots[s] = ref;
    return s;
}
int Engine::image(int kind, int entry, int palette) {
    if (kind == 3) {
        const ImageRef ref{Pack::img_etc, entry, palette};
        if (exists && !exists(ref)) throw Unavailable("img_etc.dat entry " + std::to_string(entry) + " is not in this chapter");
        return slot(ref);
    }
    const Pack p = kind == 0 ? Pack::bip0 : kind == 1 ? Pack::bip1 : Pack::bip2;
    return slot({p, entry, palette});
}
void Engine::anim(Picture& pic, int bank, int entry) {
    const int b = int(u32(btlanm, bank << 2));
    pic.load(btlanm, b + int(u32(btlanm, b + (entry << 2))));
}
void Engine::layout(Obj& o, int prio) {
    o.pic.prio = prio; o.pic.set_flag(32); o.pic.set_rect(0, 0, 0, 0);
    if (party_left) o.pic.set_flag(1);
    o.place(-2048, -2048);
}
Effect* Engine::start(int bank, int entry, Obj* base, Obj* target, int variant, int prio, int weapon, int eflags) {
    auto rec = parse_record(btlefc, bank, entry);
    if (!rec) return nullptr;
    auto ef = std::make_unique<Effect>(std::move(*rec), *this);
    ef->base = base; ef->target = target;
    const bool use_var = variant >= 0 && variant < ef->rec.n_variants;
    int nb = 0, nt = 0;
    for (std::size_t li = 0; li < ef->rec.layers.size(); ++li) {
        const Layer& L = ef->rec.layers[li];
        const int kind = L.kind(), ent = L.entry();
        if (L.type == 0) {
            Obj* o = ef->objs[li] = new_obj();
            if (!(ent & 2048)) o->pic.bind(0, image(kind, ent, use_var ? ef->rec.variant_palette(variant, int(li), 0) : 0));
            layout(*o, prio);
        } else if (L.type == 1) {
            if (kind == 0 || kind == 1) {
                Obj* act = kind == 0 ? base : target;
                const bool first = kind == 0 ? nb == 0 : nt == 0;
                if (first) {
                    ef->objs[li] = act;
                    ef->lflags[li] |= kind == 0 ? 768 : 1280;
                    (kind == 0 ? nb : nt) += 1;
                    continue;
                }
                if (!act) continue;
                Obj* o = ef->objs[li] = new_obj();
                layout(*o, act->pic.prio - 1);
                ef->lflags[li] |= 2816;
                o->pic.clone_from(act->pic);
                o->clone = true;
            } else if (kind == 5) {
                Obj* o = ef->objs[li] = new_obj();
                anim(o->pic, kind, ent);
                for (std::size_t k = 0; k < o->pic.ids.size(); ++k) {
                    const int id = o->pic.ids[k];
                    if (id >= 0) o->pic.bind(int(k), slot(id >= 512 ? ImageRef{Pack::chpk, id - 512, 0} : ImageRef{Pack::ene, id, 0}));
                }
                layout(*o, prio);
            } else if (kind == 2) {                                       // a weapon swing: the item's bip0 picture
                Obj* o = ef->objs[li] = new_obj();
                anim(o->pic, kind, ent);
                const auto w = this->weapon ? this->weapon(weapon, ent) : std::nullopt;
                const int img = w ? slot(ImageRef{Pack::bip0, w->first, w->second}) : -1;
                for (int k = 0; k < o->pic.n_images; ++k) o->pic.bind(k, img);
                layout(*o, prio);
            } else {
                Obj* o = ef->objs[li] = new_obj();
                anim(o->pic, kind, ent);
                for (std::size_t k = 0; k < o->pic.ids.size(); ++k) {
                    const int id = o->pic.ids[k];
                    const int ik = (id >> 12) & 15, ie = id & 4095;
                    if (!(ie & 2048)) o->pic.bind(int(k), image(ik, ie, use_var ? ef->rec.variant_palette(variant, int(li), int(k)) : 0));
                }
                layout(*o, prio);
            }
        } else if (L.type == 2) {
            Obj* o = ef->objs[li] = new_obj();
            layout(*o, prio);
            o->pic.kind = 2;
        }
    }
    ef->start();
    ef->eflags |= eflags;
    effects_.push_back(std::move(ef));
    return effects_.back().get();
}
void Engine::step() {
    for (std::size_t i = 0; i < effects_.size();) {
        Effect& ef = *effects_[i];
        if (!ef.alive && !ef.kept) {
            for (Obj* o : ef.objs)
                if (o && !o->actor && o != ef.base && o != ef.target) free_obj(o);
            effects_.erase(effects_.begin() + std::ptrdiff_t(i));
            continue;
        }
        ef.update();
        ++i;
    }
    for (Obj* o : objects_) if (o->active) o->update();
    for (auto& ef : effects_) ef->follow();
    flash_tick();
    ++frame;
}
bool Engine::running() const {
    return std::any_of(effects_.begin(), effects_.end(), [](const auto& e) { return e->alive && !e->background; });
}
void Engine::stop(Effect* ef) {
    const auto it = std::find_if(effects_.begin(), effects_.end(), [&](const auto& e) { return e.get() == ef; });
    if (it == effects_.end()) return;
    for (Obj* o : ef->objs) if (o && !o->actor) free_obj(o);
    effects_.erase(it);
}
bool Engine::live(const Effect* ef) const {
    return ef && std::any_of(effects_.begin(), effects_.end(), [&](const auto& e) { return e.get() == ef; });
}
void Effect::chain(Effect* next) {
    if (!next) return;
    next->eflags |= 1;
    for (Obj* o : next->objs) if (o) o->set_flag(128);
    queued.push_back(next);
}
bool Engine::any_moving() const {
    return std::any_of(objects_.begin(), objects_.end(), [](const Obj* o) { return o->active && !o->f55 && (o->flags & 271); });
}
std::vector<const Picture*> Engine::draw_list() const {
    std::vector<const Picture*> out;
    for (int prio = 0; prio < 12; ++prio)
        for (const Obj* o : objects_)
            if (o->active && !(o->flags & 128) && o->pic.prio == prio) out.push_back(&o->pic);
    return out;
}
void Engine::flash_fade(std::uint32_t c0, std::uint32_t c1, int n) {
    flash[0] |= 3;
    flash[1] = int(c0 & 0xFFFFFF); flash[2] = int(c1 & 0xFFFFFF);
    flash[3] = int((c0 >> 24) & 255); flash[4] = int((c1 >> 24) & 255);
    flash[5] = flash[6] = n;
    flash[0] &= ~12;
}
void Engine::flash_off() { flash[0] &= ~51; }
void Engine::flash_burst(std::uint32_t col) { flash[0] |= 48; flash[7] = int(col); flash[8] = flash[9] = 1; flash[10] = 0; }
void Engine::flash_tick() { fade_tick(flash); }
std::optional<std::array<int, 4>> Engine::flash_fill() const { return fade_fill(flash); }
void fade_tick(std::array<int, 11>& f) {                                  // class_16.method_598
    if (f[0] & 32) {
        if (f[8] > 0) --f[8];
        else if (f[10] != 0) {
            --f[10]; f[8] = f[9];
            if (f[10] <= 0) { f[0] &= ~16; if (f[10] == 0) f[0] &= ~32; }
        } else f[0] &= ~48;
    }
    if (f[0] & 2) {
        if (f[5] > 0) { --f[5]; return; }
        if (f[0] & 4) { f[5] = f[6]; if (f[0] & 8) f[0] &= ~1; f[0] ^= 8; return; }
        f[0] &= ~1;
    }
}
std::optional<std::array<int, 4>> fade_fill(const std::array<int, 11>& f) {   // class_16.method_599
    if ((f[0] & 32) && f[8] == 0) { const int c = f[7]; return std::array<int, 4>{(c >> 16) & 255, (c >> 8) & 255, c & 255, 192}; }
    if (!(f[0] & 2)) return std::nullopt;
    const int c0 = f[1], c1 = f[2];
    int r = (c0 >> 16) & 255, g = (c0 >> 8) & 255, b = c0 & 255, a = f[3];
    int t = f[5] >= 0 ? f[5] : 0;
    if (!(f[0] & 8)) t = f[6] - t;
    if (f[6] > 0) {
        r += jdiv((((c1 >> 16) & 255) - r) * t, f[6]);
        g += jdiv((((c1 >> 8) & 255) - g) * t, f[6]);
        b += jdiv(((c1 & 255) - b) * t, f[6]);
        a = f[3] + jdiv((f[4] - f[3]) * t, f[6]);
    }
    return std::array<int, 4>{r, g, b, a};
}

// ---------------------------------------------------------------------------- drawing
void Canvas::fill(int x, int y, int w, int h, int r, int g, int b, int a) {
    if (a == 0 || w <= 0 || h <= 0) return;
    const int x0 = std::max(x, 0), y0 = std::max(y, 0);
    const int x1 = std::min(x + w, int(img.width)), y1 = std::min(y + h, int(img.height));
    const int c[3] = {r & 255, g & 255, b & 255};
    for (int j = y0; j < y1; ++j) for (int i = x0; i < x1; ++i) {
        std::uint32_t& p = img.pixels[std::size_t(j) * img.width + std::size_t(i)];
        if (a >= 255) { p = 0xFF000000u | std::uint32_t(c[0]) << 16 | std::uint32_t(c[1]) << 8 | std::uint32_t(c[2]); continue; }
        std::uint32_t out = 0xFF000000u;
        for (int k = 0; k < 3; ++k) {
            const int d = int((p >> (16 - 8 * k)) & 255);
            out |= std::uint32_t((c[k] * a + d * (255 - a)) / 255) << (16 - 8 * k);
        }
        p = out;
    }
}
void Canvas::blit(const Image& src, int dx, int dy, int sx, int sy, int w, int h, int attr, int alpha) {
    if (w <= 0 || h <= 0 || alpha <= 0) return;
    const int mode = kFlip[attr & 7];
    const bool tr = mode >= 4;
    const int fw = tr ? h : w, fh = tr ? w : h;            // output size
    for (int y = 0; y < fh; ++y) {
        const int oy = dy + y;
        if (oy < 0 || oy >= int(img.height)) continue;
        for (int x = 0; x < fw; ++x) {
            const int ox = dx + x;
            if (ox < 0 || ox >= int(img.width)) continue;
            int u, v;                                       // texel in the (w x h) source block
            switch (mode) {
            case 1: u = w - 1 - x; v = y; break;
            case 2: u = x; v = h - 1 - y; break;
            case 3: u = w - 1 - x; v = h - 1 - y; break;
            case 7: u = y; v = x; break;                    // transpose
            case 4: u = w - 1 - y; v = x; break;            // S.T[::-1, :]
            case 6: u = y; v = h - 1 - x; break;            // S.T[:, ::-1]
            case 5: u = w - 1 - y; v = h - 1 - x; break;    // S.T[::-1, ::-1]
            default: u = x; v = y; break;
            }
            const int px = sx + u, py = sy + v;
            if (px < 0 || py < 0 || px >= int(src.width) || py >= int(src.height)) continue;
            const std::uint32_t c = src.pixels[std::size_t(py) * src.width + std::size_t(px)];
            const int sa = int(c >> 24);
            if (sa == 0) continue;
            const int ea = alpha >= 255 ? sa : alpha;
            std::uint32_t& p = img.pixels[std::size_t(oy) * img.width + std::size_t(ox)];
            std::uint32_t out = 0xFF000000u;
            for (int k = 0; k < 3; ++k) {
                const int sh = 16 - 8 * k;
                out |= std::uint32_t((int((c >> sh) & 255) * ea + int((p >> sh) & 255) * (255 - ea)) / 255) << sh;
            }
            p = out;
        }
    }
}

void draw_picture(Canvas& cv, const Picture& p, const Images& images) {
    if (p.slots.empty() && p.kind != 2 && p.kind != 3) return;
    if (p.flags & 32) return;
    bool mirror_screen = false, fx = false, fy = false, ft = false;
    if (p.flags & 1) { mirror_screen = true; fx = true; }
    if (p.flags & 2) fx = !fx;
    if (p.flags & 4) fy = true;
    if (p.flags & 8) { ft = true; if (mirror_screen) { fx = !fx; fy = !fy; } }
    const int alpha = p.alpha;
    if (alpha <= 0) return;
    int x0 = p.x + p.ox;
    const int y0 = p.y + p.oy;
    if (mirror_screen) x0 = 240 - x0;
    auto aligned = [&](int& x, int& y, int w, int h) {
        if (p.align_x & 2) x -= w >> 1; else if (p.align_x & 4) x -= w;
        if (p.align_y & 2) y -= h >> 1; else if (p.align_y & 4) y -= h;
    };
    if (p.kind == 0) {
        if (p.slots[0] < 0) return;
        const Image* img = images(p.slots[0]);
        if (!img) return;
        int x = x0, y = y0;
        const int w = p.rw, attr = (fx ? 1 : 0) ^ (fy ? 2 : 0) ^ (ft ? 4 : 0);
        int h = p.rh;
        aligned(x, y, w, h);
        if (w <= 0 || h <= 0) return;
        if (p.special == 4) {                                             // a boss falls: it trembles and sinks, two rows a frame
            const int gone = std::min(std::max(1, p.special_t << 1), h);
            x += (p.special_t & 1) == 0 ? -1 : 1; y += gone; h -= gone;
        }
        if (!(x + w >= 0 && x <= 240 && y + h >= 0 && y <= 320)) return;
        if (p.special == 1) {                                             // three strips move apart
            int off = w >> 1;
            if (p.special_t < 20) off = off * p.special_t / 20;
            const int third = h / 3;
            for (int k = 0; k < 3; ++k, off = -off) cv.blit(*img, x - off, y + third * k, p.rx, p.ry + third * k, w, third, attr, alpha);
            return;
        }
        cv.blit(*img, x, y, p.rx, p.ry, w, h, attr, alpha);
        return;
    }
    if (p.kind == 1) {
        if (!p.data) return;
        const Bytes& d = *p.data;
        const int pa = p.o_anm + s16(d, p.o_anm + 1 + (p.anim << 1));
        const int pf = pa + s16(d, pa + 3 + (p.current_frame() << 1));
        const int n = u8(d, pf + 1);
        int q = pf + 2;
        for (int part = 0; part < n; ++part) {
            const int fl = u8(d, q++);
            const int kind = fl & 3;
            int attr = 0, pa_ = 255, x = 0, y = 0, sx = 0, sy = 0, w = 0, h = 0;
            int rgb[3] = {0, 0, 0};
            const Image* img = nullptr;
            if (kind == 0) {
                const int spr = u8(d, q++);
                if (fl & 8) x = s8(u8(d, q++)) << 3; else if (fl & 128) x = s8(u8(d, q++)); else { x = s16(d, q); q += 2; }
                if (fl & 4) y = s8(u8(d, q++)) << 3; else if (fl & 64) y = s8(u8(d, q++)); else { y = s16(d, q); q += 2; }
                if (fl & 32) attr = u8(d, q++);
                if (fl & 16) pa_ = u8(d, q++);
                int r, slot_i = 0;
                if (p.n_images > 1) { r = p.o_spr + 1 + spr * 5; slot_i = u8(d, r + 4); }
                else r = p.o_spr + 1 + (spr << 2);
                sx = u8(d, r); sy = u8(d, r + 1); w = u8(d, r + 2); h = u8(d, r + 3);
                if (slot_i < 0 || std::size_t(slot_i) >= p.slots.size() || p.slots[std::size_t(slot_i)] < 0) continue;
                img = images(p.slots[std::size_t(slot_i)]);
                if (!img) continue;
            } else if (kind == 1) {
                x = s16(d, q); y = s16(d, q + 2); w = u8(d, q + 4); h = u8(d, q + 5);
                rgb[0] = u8(d, q + 6); rgb[1] = u8(d, q + 7); rgb[2] = u8(d, q + 8);
                q += 9;
            } else continue;
            if (fx) { x = -x; if (attr & 4) { x -= h; attr ^= 2; } else { x -= w; attr ^= 1; } }
            if (fy) { y = -y; if (attr & 4) { y -= w; attr ^= 1; } else { y -= h; attr ^= 2; } }
            if (ft) { const int t = x; x = y; y = (attr & 4) ? -t - h : -t - w; attr ^= 4; }
            x += x0; y += y0;
            const int a2 = jdiv(alpha * pa_, 255);
            const bool vis = (attr & 4) ? (x + h >= 0 && y + w >= 0) : (x + w >= 0 && y + h >= 0);
            if (!(vis && x <= 240 && y <= 320)) continue;
            if (kind == 0 && (p.special == 2 || p.special == 3)) {        // the images of a member who is hard to hit take turns
                int off = (p.flags & 4096) == 0 ? (w << 1) / 3 : -w / 3;
                if (p.flags & 1) off = -off;
                for (int k = p.special - 1; k >= 0; --k)
                    if ((p.special_t + k) % 2 == 0) cv.blit(*img, x + off * k, y, sx, sy, w, h, attr & 7, k > 0 ? (a2 << 7) / 255 : a2 * 216 / 255);
            }
            else if (kind == 0) cv.blit(*img, x, y, sx, sy, w, h, attr & 7, a2);
            else { if (attr & 4) std::swap(w, h); cv.fill(x, y, w, h, rgb[0], rgb[1], rgb[2], a2); }
        }
        return;
    }
    if (p.kind == 2) {
        int x = x0, y = y0;
        aligned(x, y, p.rw, p.rh);
        const std::uint32_t c = p.color;
        cv.fill(x, y, p.rw, p.rh, int((c >> 24) & 255), int((c >> 16) & 255), int((c >> 8) & 255), alpha);
    }
}

void draw(const Engine& engine, const Images& images, Canvas& cv, bool flash) {
    // The flash fill is enqueued first at priority 0, so it precedes priority-0 pictures.
    if (flash) if (const auto f = engine.flash_fill()) cv.fill(0, 0, 240, 184, (*f)[0], (*f)[1], (*f)[2], (*f)[3]);
    for (const Picture* p : engine.draw_list()) draw_picture(cv, *p, images);
}

// ---------------------------------------------------------------------------- chapter images
int jar_entry(const Bytes& pack, int entry) {
    const int n = int(u32(pack, 0) / 4) - 1;
    int e = entry;
    while (e >= 0 && e < n && !has_entry(pack, e)) ++e;
    return e >= 0 && e < n ? e : entry;
}
ChapterImages::ChapterImages(const doja::assets::Chapter& chapter, const Engine& engine) : chapter_(chapter), engine_(engine) {
    if (const Bytes* bip = chapter.find("bip.dat")) {                // images.bip_groups
        std::array<std::uint32_t, 4> offs{};
        for (int k = 0; k < 4; ++k) offs[std::size_t(k)] = u32(*bip, 4 * k);
        const std::size_t end = offs[3] > offs[2] ? offs[3] : bip->size();
        const std::array<std::size_t, 4> bounds{offs[0], offs[1], offs[2], end};
        for (std::size_t k = 0; k < 3; ++k)
            if (bounds[k] <= bounds[k + 1] && bounds[k + 1] <= bip->size())
                bip_[k].assign(bip->begin() + std::ptrdiff_t(bounds[k]), bip->begin() + std::ptrdiff_t(bounds[k + 1]));
    }
}
const Image* ChapterImages::load(const ImageRef& ref) {
    const auto it = cache_.find(ref);
    if (it != cache_.end()) return it->second ? &*it->second : nullptr;
    const Bytes* pack = nullptr;
    int entry = ref.entry;
    switch (ref.pack) {
    case Pack::bip0: case Pack::bip1: case Pack::bip2: {
        const Bytes& b = bip_[std::size_t(int(ref.pack) - int(Pack::bip0))];
        pack = b.empty() ? nullptr : &b;
        break;
    }
    case Pack::img_etc: pack = chapter_.find("img_etc.dat"); break;
    case Pack::ene: pack = chapter_.find("ene.dat"); break;
    case Pack::chpk:
        pack = chapter_.find("chpk.dat");
        if (pack && !has_entry(*pack, entry)) entry = 2;             // method_646
        break;
    }
    std::optional<Image> image;
    if (pack) {
        try { image = doja::assets::pack_entry_image(*pack, jar_entry(*pack, entry), ref.palette); }
        catch (const std::exception&) { image.reset(); }
    }
    auto& slot = cache_[ref] = std::move(image);
    return slot ? &*slot : nullptr;
}
const Image* ChapterImages::operator()(int slot) {
    const auto it = engine_.slots.find(slot);
    return it == engine_.slots.end() ? nullptr : load(it->second);
}
bool ChapterImages::exists(const ImageRef& ref) { return load(ref) != nullptr; }

// ---------------------------------------------------------------------------- title
std::uint32_t jar_colour(int index) {
    static constexpr std::int32_t table[27] = {-1, -16777216, -65536, -16711936, -16776961, -256, -65281, -16711681,
        -8355712, -32640, -8323200, -8355585, -128, -32513, -8323073, -8388608, -16744448, -16777088, -8355840,
        -8388480, -16744320, -947316, -16711808, -32768, -8372224, -6926270, -14933462};
    return index >= 0 && index < 27 ? std::uint32_t(table[index]) : 0xFFFFFFFFu;
}
Image compose_title(const doja::assets::Chapter& chapter, const std::array<int, 3>& effects,
                    const std::array<std::array<int, 2>, 3>& positions, std::uint32_t background) {
    Image out(256, 336, background | 0xFF000000u);
    const Bytes* fx = chapter.find("btlefc.dat");
    const Bytes* anm = chapter.find("btlanm.dat");
    if (!fx) return out;
    Engine engine(*fx, anm ? *anm : Bytes{});
    ChapterImages images(chapter, engine);
    engine.exists = [&](const ImageRef& r) { return images.exists(r); };
    std::array<Obj, 3> bases{};
    for (std::size_t k = 0; k < 3; ++k) {                           // j.java case 1
        if (effects[k] == 0) continue;
        bases[k].anchor(positions[k][0], positions[k][1]);
        try {
            if (Effect* e = engine.start(7, effects[k], &bases[k], nullptr, 0, 0, -1)) e->kept = true;
        } catch (const Engine::Unavailable&) {}                       // the jar would throw here
    }
    for (int guard = 0; guard < 4096; ++guard) {                      // do { ... } while (c.a())
        engine.step();
        if (!engine.running()) break;
    }
    Canvas cv{out};
    draw(engine, [&](int s) { return images(s); }, cv, false);
    return out;
}
}  // namespace trainman::mfx
