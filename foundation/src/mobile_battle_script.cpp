// Battle layer 3b-4 and 3d: the battle-script presentation ops (palette, fades, effects, shakes,
// background, show / hide, movement), action kinds 13 / 21 / 22 / 23 / 29 / 32 / 33, and the
// bottom message (method_595..597). Transcribed from the research decompile (class_16) and
// checked against the jar's own build (CFR of c.class, bytecode where they disagree).
#include "trainman/mobile_battle.hpp"

#include <algorithm>
#include <climits>

namespace trainman::mbattle {
namespace {
std::u32string to_u32(const std::string& s) {                            // Java chars (the BMP)
    std::u32string out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp = c;
        int n = 0;
        if (c >= 0xF0) { cp = c & 7; n = 3; } else if (c >= 0xE0) { cp = c & 15; n = 2; } else if (c >= 0xC0) { cp = c & 31; n = 1; }
        ++i;
        for (int k = 0; k < n && i < s.size(); ++k, ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 63);
        out.push_back(cp);
    }
    return out;
}
std::string to_utf8(char32_t c) {
    std::string out;
    if (c < 0x80) out.push_back(char(c));
    else if (c < 0x800) { out.push_back(char(0xC0 | (c >> 6))); out.push_back(char(0x80 | (c & 63))); }
    else if (c < 0x10000) { out.push_back(char(0xE0 | (c >> 12))); out.push_back(char(0x80 | ((c >> 6) & 63))); out.push_back(char(0x80 | (c & 63))); }
    else { out.push_back(char(0xF0 | (c >> 18))); out.push_back(char(0x80 | ((c >> 12) & 63))); out.push_back(char(0x80 | ((c >> 6) & 63))); out.push_back(char(0x80 | (c & 63))); }
    return out;
}
int parse_int(const std::u32string& s) {                                  // Integer.parseInt (digits and a sign)
    if (s.empty()) throw JavaException("NumberFormatException");
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == U'-' || s[0] == U'+') { neg = s[0] == U'-'; i = 1; if (s.size() == 1) throw JavaException("NumberFormatException"); }
    long long v = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < U'0' || s[i] > U'9') throw JavaException("NumberFormatException");
        v = v * 10 + (s[i] - U'0');
        if (v > 2147483648LL) throw JavaException("NumberFormatException");
    }
    if (neg) v = -v;
    if (v > INT_MAX || v < INT_MIN) throw JavaException("NumberFormatException");
    return int(v);
}
}  // namespace

// ---------------------------------------------------------------------------- the bottom message
void Battle::bottom_open(const std::string& text) {                       // method_595
    f580 = true; f581 = false;
    f582 = to_u32(text); f582_set = true;
    f583 = 0; f585 = 12; f586 = 0; f587 = 0; f588 = 0; f589 = 0;
    f590 = false; f591 = -1;
    list_paints_.push_back({5, {}});                                      // method_990(0, 160, 240, 136); field_584 = 16
}
void Battle::bottom_close() {                                             // method_596
    f580 = false; f581 = true;
    f582.clear(); f582_set = false;
    if (f608 & 65536) {
        if (f608 & 524288) { party_target_window(); return; }             // method_580
        if (f608 & 131072) { list_paints_.push_back({2, {}}); f608 |= 131072; return; }   // method_578
        if (f608 & 262144) {                                              // method_579
            list_paints_.push_back({3, f558 ? f558->f685->name : std::string()});
            if (f558) f608 |= 262144;
        }
    }
}
void Battle::bottom_step() {                                              // method_597
    ++f587;
    const bool done = f582_set && f583 >= int(f582.size());
    if (f590) {
        if (k886_ & 1048608u) {
            f590 = false;
            if (done) { f581 = true; list_paints_.push_back({8, {}}); }
        }
        return;
    }
    if (f589 > 0) { --f589; return; }
    if (done) {
        if (k886_ & 1048608u) { f581 = true; list_paints_.push_back({8, {}}); }
        return;
    }
    if (++f586 < f588) return;
    f586 = 0;
    if (!f582_set) return;
    const int len = int(f582.size());
    while (f583 < len) {
        const char32_t c = f582[std::size_t(f583)];
        ++f583;
        if (c == U';' || c == U'\n') { f585 += 16; list_paints_.push_back({7, {}}); continue; }
        if (c == U'<') {
            bool closed = false;
            std::u32string tag;
            int q = f583;
            for (; q < len; ++q) {
                const char32_t d = f582[std::size_t(q)];
                if (d == U'<') break;
                if (d == U'>') { closed = true; break; }
                tag.push_back(d);
            }
            if (closed && !tag.empty()) {
                const std::u32string rest = tag.substr(1);
                switch (tag[0]) {
                case U'C': { const int n = parse_int(rest); f583 = q; f591 = int(mfx::jar_colour(n)); if (n < 0 || n >= 27) throw JavaException("field_872"); continue; }
                case U'S': { const int n = parse_int(rest); f583 = q; f588 = n; continue; }
                case U'K': f583 = q; f590 = true; return;
                case U'W': { const int n = parse_int(rest); f583 = q; f589 = n; return; }
                case U'E': f581 = true; list_paints_.push_back({8, {}}); f583 = len; return;
                default: break;
                }
            }
        }
        list_paints_.push_back({6, to_utf8(c), 160 + f585, std::uint32_t(f591)});
        if (f588 > 0) return;
    }
}

// ---------------------------------------------------------------------------- helpers
const mdata::Magic* Battle::magic_or_null(int id) const {                // class_20.method_939
    return id >= 0 && std::size_t(id) < t_.magic.size() ? &t_.magic[std::size_t(id)] : nullptr;
}
bool Battle::is_second(const Actor& a, const mfx::Picture* pic) const {
    const ActorGfx& g = gfx[std::size_t(a.f684)];
    return pic && (pic == &g.second) != g.swapped;
}
void Battle::swap_picture(Actor& a) {                                     // field_86 = the other of field_818
    ActorGfx& g = gfx[std::size_t(a.f684)];
    std::swap(g.obj->pic, g.second);
    std::swap(g.body[0], g.body[1]);
    g.swapped = !g.swapped;
}
namespace {
template <class A, class F> void each(std::array<Actor, 13>& actors, Actor* sel, int f634, A& f635, int which, int party_end, F f) {
    int lo = 0, hi = 13;
    switch (which) {
    case 0: f(sel); return;
    case 1: hi = party_end; break;
    case 2: lo = 5; break;
    case 3: for (int k = 0; k < f634; ++k) f(f635[std::size_t(k)]); return;
    default: break;
    }
    for (int k = lo; k < hi; ++k) f(&actors[std::size_t(k)]);
}
}  // namespace
void Battle::palette_flash(Actor* a, int colour) {                        // method_756
    if (!a) throw JavaException("NullPointerException");
    for (int slot : gfx[std::size_t(a->f684)].obj->pic.slots) {
        if (slot < 0) continue;
        mpal::blend(palettes, slot, colour, 128, 0, -1);
        mpal::show(palettes, slot);
        a->f802 = true;
    }
}
void Battle::palette_flash_targets(int colour) {                          // method_757
    for (int k = 0; k < f634; ++k) if (f635[std::size_t(k)]->f723 & 1) palette_flash(f635[std::size_t(k)], colour);
}
void Battle::palette_tint_targets(int colour) {                           // method_759
    for (int k = 0; k < f634; ++k) if (f635[std::size_t(k)]->f723 & 1008) target_tint(*f635[std::size_t(k)], colour, 0);
}
void Battle::palette_fade(Actor* a, int colour, int s, int frames, bool reverse) {   // method_801
    if (!a || !a->f683) return;
    for (int slot : gfx[std::size_t(a->f684)].obj->pic.slots)
        if (slot >= 0) mpal::fx_set(palettes, slot, 1, colour, s, 0, -1, frames, reverse, 0);
}
void Battle::palette_fade_group(int which, int colour, int s, int frames, bool reverse) {   // method_802
    each(actors, which == 0 ? selected() : nullptr, f634, f635, which, 5, [&](Actor* a) { palette_fade(a, colour, s, frames, reverse); });
}
void Battle::tint_group(int which) {                                      // method_803 (the party range ends at 6)
    each(actors, which == 0 ? selected() : nullptr, f634, f635, which, 6, [&](Actor* a) {
        if (!a) throw JavaException("NullPointerException");
        tint(*a);
    });
}
void Battle::show_actor(Actor* a, bool show) {                            // method_804
    if (!a || !a->f683) return;
    if (show) gfx[std::size_t(a->f684)].obj->pic.clear_flag(32); else gfx[std::size_t(a->f684)].obj->pic.set_flag(32);
}
void Battle::show_group(int which, bool show) {                           // method_805
    each(actors, which == 0 ? selected() : nullptr, f634, f635, which, 5, [&](Actor* a) { show_actor(a, show); });
}
void Battle::event_mark(Actor* a, bool on, bool revive) {                 // method_806
    if (!a || !a->f683) return;
    if (on) {
        a->f724 |= 16777216;
        if (revive && a->f687 == 0) {
            bool changed = false;
            if (a->f721 & 128) { a->f721 &= -129; a->f694 = 1; low_hp(*a); party_sprite(*a); changed = true; }   // method_703, 647
            if (a->f721 & 64) { a->f721 &= -65; changed = true; }
            if (changed) tint(*a);
        }
    } else a->f724 &= -16777217;
    pose(*a);                                                             // method_742
}
void Battle::event_group(int which, bool on, bool revive) {               // method_807
    each(actors, which == 0 ? selected() : nullptr, f634, f635, which, 5, [&](Actor* a) { event_mark(a, on, revive); });
}
void Battle::background_tint(int colour, int s, int frames, bool reverse) {   // method_610
    for (int k = 0; k < int(bg_.slots.size()); ++k) mpal::fx_set(palettes, k + 3, 1, colour, s, 0, -1, frames, reverse, 0);
    f529 = true;
}
void Battle::background_step() {                                          // case 1: if (field_529) method_609 ...
    if (!f529) return;
    draw_background(buffer0_);
    f529 = false;
    for (int k = 0; k < int(bg_.slots.size()); ++k) if (mpal::fx_active(palettes, k + 3)) { f529 = true; break; }
}
bool Battle::background_effect(int layer, int bank, int entry, int variant) {   // method_611
    background_effect_stop(layer);
    mfx::Effect* e = fx_->start(bank, entry, nullptr, nullptr, variant, layer == 0 ? 0 : 7, -1);   // method_637
    if (!e) return false;
    e->kept = true;
    e->background = true;
    for (mfx::Obj* o : e->objs) if (!o->actor) o->f55 = true;
    f530.at(std::size_t(layer)) = e;
    return true;
}
void Battle::background_effect_stop(int layer) {                          // method_612
    mfx::Effect* e = f530.at(std::size_t(layer));
    if (!e) return;
    for (mfx::Obj* o : e->objs) if (!o->actor) o->f55 = false;
    e->alive = false;
    e->kept = false;
    fx_->stop(e);                                                         // method_629
    f530.at(std::size_t(layer)) = nullptr;
}
mfx::Effect* Battle::script_effect(int kind, int entry, Actor* a, Actor* t, int variant) {   // method_800
    switch (kind) {
    case 0: return effect(1, entry, a, t, variant, 7);
    case 1:
        if (entry == 4096) {                                              // the weapon's own swing and hit
            if (!a) throw JavaException("NullPointerException");
            a->f750 = a->f780;
            if (a->f780 > 0 && std::size_t(a->f780) < t_.items.size()) {
                const mdata::Item& it = t_.items[std::size_t(a->f780)];
                for (int k = 0; k < f634; ++k) {
                    Actor* tt = f635[std::size_t(k)];
                    if ((tt->f723 & 1008) == 0) continue;
                    mfx::Effect* first = effect(1, it.f275[13], a, tt, it.f275[12], 7);
                    if (!first) break;
                    mfx::Effect* second = effect(1, it.f275[14], a, tt, 0, 7);
                    if (!second) break;
                    first->chain(second);
                }
            }
            return nullptr;
        }
        return effect(2, entry, a, t, variant, 7);
    case 2: return effect(3, entry, a, t, variant, 7);
    case 3: return effect(4, entry, a, t, variant, 7);
    case 4: return effect(5, entry, a, t, variant, 7);
    case 5: return effect(6, entry, a, t, variant, 7);
    default: return nullptr;
    }
}
void Battle::monster_show(Actor& a) {                                     // method_671
    if (a.f687 == 1) { a.f721 &= -129; gfx[std::size_t(a.f684)].obj->pic.clear_flag(32); }
}

// ---------------------------------------------------------------------------- action kinds
void Battle::kind_cover(Actor& a) {                                       // method_769 (13)
    mfx::Obj& o = *gfx[std::size_t(a.f684)].obj;
    auto& r = action_row(a);
    switch (r[2]) {
    case 0: {
        if (!a.f788) throw JavaException("NullPointerException");
        r[3] = o.ax; r[4] = o.ay; r[5] = a.f716;
        a.f716 = a.f788->f716;
        const mfx::Obj& c = *gfx[std::size_t(a.f788->f684)].obj;
        o.anchor(c.px - 16, c.py);
        o.place(o.ax, o.ay);
        o.pic.prio = prio_of(*a.f788);
        o.pic.play(1);
        if (a.f787 && a.f787->f800) { f611 = 5; f610 |= 2; r[2] += 2; return; }   // method_644
        f611 = 15; f610 |= 2;
        ++r[2];
        return;
    }
    case 1:
        o.anchor(r[3], r[4]);
        o.place(o.ax, o.ay);
        o.pic.prio = prio_of(a);
        a.f716 = r[5];
        a.f787 = nullptr; a.f788 = nullptr;
        end_action(a);
        pose(a);
        return;
    case 2:
        if (a.f795) r[2] = 1;
        return;
    default: return;
    }
}
void Battle::kind_transform(Actor& a) {                                   // method_771 (21)
    auto& r = action_row(a);
    ActorGfx& g = gfx[std::size_t(a.f684)];
    switch (r[2]) {
    case 0:
        r[3] = 2; r[4] = 2; r[5] = 3;
        sound_requests.push_back({7, a.f717 != 0 ? 95 : 17});             // class_1.method_38
        ++r[2];
        [[fallthrough]];
    case 1:
        if (--r[4] >= 0) return;
        if (!g.body[0] || !g.body[1]) throw JavaException("NullPointerException");
        swap_picture(a);                                                  // field_86 = the other picture
        if (--r[5] < 0) {
            r[5] = 3;
            if (--r[3] < 0) { r[2] = 100; return; }
        }
        r[4] = r[3];
        return;
    case 100: {
        int slot = 10 + ((a.f684 - 5) << 1);
        if (is_second(a, g.body[0])) ++slot;
        mpal::fx_clear(palettes, slot);                                   // class_2.method_74
        set_slot(slot, std::nullopt);                                     // method_65
        // field_86 = field_818[1]; field_818 = {old [1], old [0]}
        if (g.body[1] != &g.obj->pic) swap_picture(a);                    // old [1] becomes the current picture
        else std::swap(g.body[0], g.body[1]);
        pose(a);
        tint(a);
        end_action(a);
        return;
    }
    default: return;
    }
}
void Battle::kind_appear(Actor& a) {                                      // method_772 (22)
    auto& r = action_row(a);
    mfx::Picture& pic = gfx[std::size_t(a.f684)].obj->pic;
    switch (r[2]) {
    case 0: tint(a); ++r[2]; return;
    case 1: pic.clear_flag(32); pic.tween_alpha(0, 255, 6); ++r[2]; return;
    case 2: if ((pic.flags & 128) == 0) { end_action(a); monster_show(a); } return;
    default: return;
    }
}
void Battle::kind_revive_all(Actor& a) {                                  // method_776 (29)
    auto& r = action_row(a);
    auto matches = [&](const Actor& b) {
        return b.f683 && ((b.f721 & 128) != 0) == ((b.f723 & 67108864) != (a.f723 & 67108864));
    };
    switch (r[2]) {
    case 0:
        r[3] = 2; r[4] = 2; r[5] = 3;
        ++r[2];
        [[fallthrough]];
    case 1:
        if (--r[4] >= 0) return;
        for (int k = 5; k < 13; ++k) {
            Actor& b = actors[std::size_t(k)];
            if (!matches(b)) continue;
            mfx::Picture& pic = gfx[std::size_t(k)].obj->pic;
            if (pic.flags & 32) pic.clear_flag(32); else pic.set_flag(32);
        }
        if (--r[5] < 0) {
            r[5] = 3;
            if (--r[3] < 0) { r[2] = 100; return; }
        }
        r[4] = r[3];
        return;
    case 100:
        for (int k = 5; k < 13; ++k) {
            Actor& b = actors[std::size_t(k)];
            if (!matches(b)) continue;
            if (b.f721 & 128) {
                ++f613;
                b.f694 = b.f693;
                clear_status(b);
                low_hp(b);
                monster_show(b);
            } else {
                --f613;
                b.f694 = 0;
                clear_status(b);
                vanish(b);
            }
            end_action(b);
            reset_turn(b);
            start_turn(b);
        }
        f608 |= 16384;
        return;
    default: return;
    }
}
void Battle::kind_self_destruct(Actor& a) {                               // method_777 (32)
    const mdata::Magic* m = magic_or_null(a.f779);
    auto& r = action_row(a);
    switch (r[2]) {
    case 0:
        if (m) {
            build_targets(a.f687 == 0 ? 0 : 4, &a, &a, 1);
            a.f723 |= 1;
            sync_math(); math_.build_targets(&a); unsync_math();          // method_695
            spell_animation(*m, a, false);
            f610 |= 8;
        } else a.f723 |= 2;
        ++r[2];
        return;
    case 1:
        a.f732 |= 128;
        a.f724 |= 524288;
        if (a.f687 == 1) gfx[std::size_t(a.f684)].obj->pic.set_flag(32);
        end_action(a);
        return;
    default: return;
    }
}
void Battle::kind_pass_on(Actor& a) {                                     // method_778 (33)
    auto& r = action_row(a);
    switch (r[2]) {
    case 0:
        push_action(a, 32);
        ++r[2];
        return;
    case 1: {
        const int lo = a.f687 == 0 ? 0 : 5, hi = a.f687 == 0 ? 5 : 13;
        for (int k = lo; k < hi; ++k) {
            Actor& b = actors[std::size_t(k)];
            if (a.f684 != b.f684 && b.f683 && (b.f721 & 128) == 0 && (b.f732 & 128) == 0) {
                b.f779 = a.f779;
                if (b.f797 <= 0) queue_action(b, 33, false); else push_action(b, 33);
                if (b.f793 && !b.f795) { b.f795 = true; ++f541; }         // method_737
                break;
            }
        }
        end_action(a);
        return;
    }
    default: return;
    }
}

}  // namespace trainman::mbattle
