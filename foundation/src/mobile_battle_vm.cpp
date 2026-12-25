// The Mobile battle runtime, layer 2: the battle-script VM (bsc.dat, method_782..799), targets
// (method_687..694), the action queue entry points (method_733 / 734 / 736), the ATB phase
// (method_565 and its helpers) and the top message (method_592 / 594). Reimplemented from the
// research decompile, cross-checked against the jar's own decompile where they disagree
// (method_788 bank 2 keeps the key: the research decompile overwrote it), and compared with the
// original jar under the JVM oracle (docs/trainman/BATTLE.md). Java int semantics throughout.
#include "trainman/mobile_battle.hpp"
#include <algorithm>
#include <cstdlib>

namespace trainman::mbattle {
namespace {
int u8(const doja::Bytes& b, int o) { return o >= 0 && std::size_t(o) < b.size() ? b[std::size_t(o)] : throw JavaException("bsc_index"); }
int s16(const doja::Bytes& b, int o) { const int v = (u8(b, o) << 8) | u8(b, o + 1); return v & 0x8000 ? v - 0x10000 : v; }
int s32(const doja::Bytes& b, int o) {
    return int(std::uint32_t(u8(b, o)) << 24 | std::uint32_t(u8(b, o + 1)) << 16 | std::uint32_t(u8(b, o + 2)) << 8 | std::uint32_t(u8(b, o + 3)));
}
}  // namespace

// ---------------------------------------------------------------------------- strings
std::string Battle::sys(int index) const {
    const auto* s = jar_.sysmes;
    return s && index >= 0 && std::size_t(index) < s->size() ? (*s)[std::size_t(index)] : std::string();
}
std::string Battle::bem(int index) const {
    if (index < 0 || std::size_t(index) >= bem_.size()) throw JavaException("bem_index");
    return expand(bem_[std::size_t(index)]);                             // class_20.method_1052
}
void Battle::top_message(const std::string& text, int time) {             // method_592
    top_icon_ = 0;
    f578 = true;
    f579 = time > 0 ? std::max(1, time * f606 / 16) : time;
    top_text_ = text;
    top_dirty_ = true;                                                    // window (0, 136, 240, 24) into buffer 1
}
void Battle::top_tick() {                                                 // method_594
    if (f579 == -1) return;
    if (f579 == -2) {                                                     // closed by select / key 5
        if (k888_ & 1048608u) { sound_requests.push_back({1, 1}); f578 = false; }
        return;
    }
    if (f579 < -2) { ++f579; return; }
    if (f579 > 0 && --f579 <= 0) f578 = false;
}

// ---------------------------------------------------------------------------- targets
bool Battle::add_target(Actor* a, int flags) {                            // method_690
    if (!a || !a->f683) return false;
    for (int k = 0; k < 13; ++k) if (f635[std::size_t(k)] && f635[std::size_t(k)]->f684 == a->f684) return false;
    if (a->f722 & 132096) return false;
    if ((flags & 2) == 0 && (a->f721 & 64)) return false;
    if ((flags & 4) == 0 && (a->f721 & 128)) return false;
    if (a->f687 == 0 && (a->f722 & 2048)) return false;
    f635[std::size_t(f634++)] = a;
    return true;
}
bool Battle::dead_targets(int side, int flags) {                          // method_691
    clear_targets();
    for (int k = side == 0 ? 0 : 5; k < (side == 0 ? 5 : 13); ++k) {
        Actor& a = actors[std::size_t(k)];
        if (a.f683 && (a.f721 & 128)) add_target(&a, flags | 4);
    }
    return f634 != 0;
}
bool Battle::random_target(int side, int flags) {                         // method_692
    clear_targets();
    const int lo = side == 0 ? 0 : 5, hi = side == 0 ? 5 : 13;     // any side but 0 is the enemies (mode 10 too)
    int weight = 0;
    for (int k = lo; k < hi; ++k) {
        Actor& a = actors[std::size_t(k)];
        if ((a.f687 != 1 || (a.f721 & 128) == 0) && ((flags & 8) == 0 || !f632 || f632->f684 != a.f684) && add_target(&a, flags)) {
            if ((a.f722 & 33554432) && (a.f721 & 7872) == 0 && (a.f722 & 3074) == 0) {   // a decoy
                clear_targets(); f635[std::size_t(f634++)] = &a;
                return true;
            }
            weight += a.f716 == 0 ? 3 : 2;
        }
    }
    if (f634 == 0) return false;
    for (int k = 0; k < f634; ++k)
        if (wears(*f635[std::size_t(k)], 16384) && math_.rand(100) < 50) {
            Actor* t = f635[std::size_t(k)]; clear_targets(); f635[std::size_t(f634++)] = t;
            return true;
        }
    int r = math_.rand(weight);
    for (int k = 0; k < f634; ++k) {
        r -= f635[std::size_t(k)]->f716 == 0 ? 3 : 2;
        if (r <= 0) { Actor* t = f635[std::size_t(k)]; clear_targets(); f635[std::size_t(f634++)] = t; return true; }
    }
    return false;
}
void Battle::build_targets(int mode, Actor* self, Actor* preset, int flags) {   // method_693
    clear_targets(); f636 = 0; f637.fill(nullptr); f638 = 0; f639.fill(nullptr);
    if (mode == 9) add_target(preset, flags);
    else if (mode == 0) {
        if (preset && preset->f687 == 0) add_target(preset, flags);
        if (f634 == 0 && (flags & 1) == 0) mode = 2;
    }
    if (mode == 1) for (int k = 0; k < 5; ++k) add_target(&actors[std::size_t(k)], flags);
    if (mode == 4) {
        if (preset && preset->f687 == 1) add_target(preset, flags);
        if (f634 == 0 && (flags & 1) == 0) mode = 6;
    }
    if (mode == 5) for (int k = 5; k < 13; ++k) add_target(&actors[std::size_t(k)], flags);
    if (mode == 3) dead_targets(0, flags);
    if (mode == 7) dead_targets(1, flags);
    if (mode == 2) random_target(0, flags);
    if (mode == 6) random_target(1, flags);
    if (mode == 11) {
        const int lo = self->f687 == 1 ? 5 : 0, hi = self->f687 == 1 ? 13 : 5;
        for (int k = lo; k < hi; ++k) if (self != &actors[std::size_t(k)]) add_target(&actors[std::size_t(k)], flags);
    }
    if (mode == 12) { f632 = self; random_target(self->f687 == 0 ? 0 : 1, flags | 8); f632 = nullptr; }
    if (mode == 10) random_target(2, flags);
    if (mode == 8) for (int k = 0; k < 13; ++k) add_target(&actors[std::size_t(k)], flags);
    f633 = flags;
    for (int k = 0; k < f634; ++k) f637[std::size_t(k)] = f635[std::size_t(k)];
    f636 = f634;
    clear_targets();
}
void Battle::restore_targets() {                                          // method_694
    clear_targets();
    for (int k = 0; k < f636; ++k) f635[std::size_t(f634++)] = f637[std::size_t(k)];
}
bool Battle::wears(const Actor& a, int bits) const {                      // method_680
    if (!a.f683 || a.f687 != 0) return false;
    const mparty::MemberStatus& m = g_.members[std::size_t(a.f686)];   // field_993[f686]
    for (int k = 0; k < 5; ++k) {
        const mdata::Item* it = m.equip[std::size_t(k)] > 0 ? const_cast<Math&>(math_).item(m.equip[std::size_t(k)]) : nullptr;
        if (it && (it->f269 & bits)) return true;                         // the jar build reads f269 (k.l), the research decompile f266
    }
    return false;
}
Actor* Battle::find(int id, int side) {                                   // method_780
    for (int k = side == 0 ? 0 : 5; k < (side == 0 ? 5 : 13); ++k)
        if (actors[std::size_t(k)].f683 && actors[std::size_t(k)].f686 == id) return &actors[std::size_t(k)];
    return nullptr;
}

// ---------------------------------------------------------------------------- actions
int Battle::action_index(const Actor& a) const {                          // method_733
    for (int k = 0; k < 13; ++k) if (f649[std::size_t(k)] == a.f684) return k;
    return -1;
}
void Battle::queue_action(Actor& a, int kind, bool keep_overlay) {        // method_734
    f610 |= 8;
    int at = action_index(a);
    if (at < 0) for (int k = 0; k < 13; ++k) if (f649[std::size_t(k)] == -1) { at = k; ++f648; break; }
    if (at < 0) return;
    f649[std::size_t(at)] = a.f684;
    if (kind == 10 && wears(a, 32768)) f609 |= 65536;                     // only the main action (the jar build)
    a.f797 = 0;
    a.f796[0].fill(0);
    a.f796[0][0] = kind;
    a.f796[0][1] = ++f647;
    a.f793 = true;
    if (!keep_overlay) { gfx[std::size_t(a.f684)].overlay.set_flag(32); a.f794 = false; }   // method_660
}
void Battle::push_action(Actor& a, int kind) {                            // method_736
    if (action_index(a) < 0) { queue_action(a, kind, false); return; }
    ++a.f797;
    if (a.f797 >= 8) throw JavaException("action_stack_index");
    a.f796[std::size_t(a.f797)].fill(0);
    a.f796[std::size_t(a.f797)][0] = kind;
    a.f796[std::size_t(a.f797)][1] = ++f647;
}
void Battle::attack_bits(Actor* a, int b) {                               // method_797
    if (!a) return;
    if (b & 1) a->f722 |= 8192;
    if (b & 2) a->f722 |= 16384;
    if (b & 4) a->f722 |= 32768;
    if (b & 8) a->f724 |= 32;
    if (b & 16) a->f724 |= 64;
    if (b & 32) a->f724 |= 128;
    if (b & 64) a->f724 |= 2048;
    if (b & 128) a->f724 |= 4096;
    if (b & 256) a->f724 |= 8192;
    if (b & 512) a->f724 |= 16384;
    if (b & 1024) a->f724 |= 32768;
    if (b & 2048) a->f724 |= 262144;
    if (b & 4096) a->f724 &= -2049;
}
void Battle::clear_attack_bits(Actor* a) {                                // method_798
    if (!a) return;
    a->f722 &= -57345;
    a->f724 &= -325857;
}

// ---------------------------------------------------------------------------- VM helpers
Actor* Battle::selected() {                                               // method_793
    const int k = f673[std::size_t(f670)].v[4];
    return k >= 0 && k < 13 ? &actors[std::size_t(k)] : nullptr;
}
Actor* Battle::search(int kind, int id) {                                 // method_794
    switch (kind) {
    case 0: return &actors.at(std::size_t(f673[std::size_t(f670)].v[3]));
    case 1: return find(id, 0);
    case 2: return find(id, 1);
    case 3: return id >= 0 && id < f634 ? f635[std::size_t(id)] : nullptr;
    default: return nullptr;
    }
}
Actor* Battle::free_place() {                                             // method_779
    for (int k = 0; k < 5; ++k) if (!actors[std::size_t(k)].f683) return &actors[std::size_t(k)];
    return nullptr;
}
void Battle::join(int slot, int member) {                                 // class_10.method_286 / 288
    if (slot < 0 || slot >= 5 || member < 0 || member >= 20 || g_.slot_of(member) != -1) return;
    const auto* held = g_.at(slot);
    const int row = held ? held->row : 0;
    g_.slots[std::size_t(g_.side)][std::size_t(slot)] = member;
    g_.members[std::size_t(member)].row = row;
}
void Battle::set_flag(int bank, int key, bool on) {                       // method_786
    Actor* a = selected();
    switch (bank) {
    case 0: if (a) a->f762.at(std::size_t(key)) = on; break;
    case 1:
        if (!a) break;
        if ((key & 61440) < 32768) {
            const int bit = 1 << (key & 4095);
            int* w = (key & 61440) == 4096 ? &a->f722 : (key & 61440) == 8192 ? &a->f723 : (key & 61440) == 12288 ? &a->f724 : nullptr;
            if (w) { if (on) *w |= bit; else *w &= ~bit; }
        } else {
            switch (key & 4095) { case 0: a->f807 = on; break; case 1: a->f808 = on; break; case 2: a->f809 = on; break; default: break; }
        }
        break;
    case 2: f674.at(std::size_t(key)) = on; break;
    case 3: case 4: unported("field flag"); break;                      // class_10.method_393 (the field's flag banks 2 / 4)
    case 5: {
        const int group = key & 61440, bit = 1 << (key & 4095);
        if (group < 32768) {
            int* w = group == 0 ? &f607 : group == 4096 ? &f608 : nullptr;
            if (w) { if (on) *w |= bit; else *w &= ~bit; }
        } else {
            switch (key & 4095) { case 0: f553 = on; f564 = on; break; case 1: f564 = on; break; default: break; }   // case 0 falls through
        }
        break;
    }
    default: break;
    }
}
bool Battle::flag(int bank, int key) {                                    // method_787
    Actor* a = selected();
    switch (bank) {
    case 0: return a ? a->f762.at(std::size_t(key)) : false;
    case 1:
        if (!a) return false;
        if ((key & 61440) < 32768) {
            const int bit = 1 << (key & 4095);
            switch (key & 61440) { case 4096: return (a->f722 & bit) != 0; case 8192: return (a->f723 & bit) != 0; case 12288: return (a->f724 & bit) != 0; default: return false; }
        }
        switch (key & 4095) { case 0: return a->f807; case 1: return a->f808; case 2: return a->f809; case 3: return a->f744; default: return false; }
    case 2: return f674.at(std::size_t(key));
    case 3: case 4: unported("field flag"); return false;
    case 5: {
        const int bit = 1 << (key & 4095);
        switch (key & 61440) {
        case 0: return (f607 & bit) != 0;
        case 4096: return (f608 & bit) != 0;
        case 32768: return (key & 4095) == 0 ? f553 : (key & 4095) == 1 ? f564 : false;
        default: return false;
        }
    }
    default: return false;
    }
}
int Battle::param(const Actor* a, int key) {                              // method_790
    if (!a) return 0;
    const mdata::Monster* r = a->f687 != 0 && a->f686 >= 0 && std::size_t(a->f686) < t_.monsters.size() && t_.monsters[std::size_t(a->f686)] ? &*t_.monsters[std::size_t(a->f686)] : nullptr;
    switch (key) {
    case 0: return a->f756; case 1: return a->f757; case 2: return a->f692; case 3: return a->f693; case 4: return a->f695;
    case 5: return a->f694; case 6: return a->f696; case 7: return a->f693 - a->f694; case 8: return a->f695 - a->f696;
    case 9: if (a->f693 == 0) throw JavaException("divide_by_zero"); return a->f694 * 100 / a->f693;
    case 10: if (a->f695 == 0) throw JavaException("divide_by_zero"); return a->f696 * 100 / a->f695;
    case 11: return a->f701; case 12: return a->f703; case 13: return a->f704; case 14: return a->f705; case 15: return a->f706;
    case 16: return a->f707; case 17: return a->f697; case 18: return a->f698; case 19: return a->f700; case 20: return a->f699;
    case 21: return a->f708; case 22: return a->f741; case 23: return a->f743; case 24: return a->f737; case 25: return a->f739;
    case 26: return a->f740; case 27: return a->f742; case 50: return a->f716; case 51: return a->f687;
    case 52: return a->f687 == 0 ? a->f685->job : (r ? r->f481 : 0);
    case 53: return a->f748; case 54: return a->f717; case 55: return a->f684;
    case 56: return a->f687 == 0 ? a->f685->id : a->f686;
    case 100: return a->f726; case 101: return a->f728; case 102: return a->f727; case 103: return a->f729;
    case 110: return r ? r->f494[2] : 0;
    case 111: return r ? r->f493[2] : 0;
    case 112: return r ? r->f485 : 0;
    default:
        if (key >= 200 && key <= 243) return a->f761.at(std::size_t(key - 200));
        if (key >= 250 && key <= 281 && a->f687 == 0) return a->f685->mods.at(std::size_t(key - 250));
        return 0;
    }
}
void Battle::set_value(int bank, int key, int v) {                        // method_788
    Actor* a = selected();
    switch (bank) {
    case 1: if (a) a->f763.at(std::size_t(key)) = v; break;
    case 2: {
        if (!a) break;
        if (key < 100 && v < 0) v = 0;
        switch (key) {
        case 0: a->f756 = v; break; case 1: a->f757 = v; break; case 2: a->f692 = v; break; case 3: a->f693 = v; break;
        case 4: a->f695 = v; break;
        case 5: a->f694 = v; if (low_hp(*a)) pose(*a); break;
        case 6: a->f696 = v; break;
        case 7: a->f694 = std::max(0, a->f693 - v); break;
        case 8: a->f696 = std::max(0, a->f695 - v); break;
        case 9: a->f694 = std::max(0, a->f693 * v / 100); break;
        case 10: a->f696 = std::max(0, a->f695 * v / 100); break;
        case 11: a->f701 = v; break; case 12: a->f703 = v; break; case 13: a->f704 = v; break; case 14: a->f705 = v; break;
        case 15: a->f706 = v; break; case 16: a->f707 = v; break; case 17: a->f697 = v; break; case 18: a->f698 = v; break;
        case 19: a->f700 = v; break; case 20: a->f699 = v; break; case 21: a->f708 = v; break; case 22: a->f741 = v; break;
        case 23: a->f743 = v; break; case 24: a->f737 = v; break; case 25: a->f739 = v; break; case 26: a->f740 = v; break;
        case 27: a->f742 = v; break;
        case 50: a->f716 = v & 1; if (a->f687 != 1) a->f813 = a->f716 == 0 ? 200 : 220; break;   // method_656
        case 53: a->f748 = v; break; case 54: a->f717 = v; break;
        case 100: a->f726 = v; break; case 101: a->f728 = v; break; case 102: a->f727 = v; break; case 103: a->f729 = v; break;
        default: break;
        }
        if (key >= 200 && key <= 243) a->f761.at(std::size_t(key - 200)) = v;
        break;
    }
    case 3: f675.at(std::size_t(key)) = v; break;
    case 4: unported("item count"); break;                               // class_20.method_888 (the bag)
    case 6:
        switch (key) {
        case 0: unported("gil"); break;                                   // class_20.method_892
        case 1: f614 = v; break; case 2: f615 = v; break; case 3: f616 = v; break; case 4: f618 = v; break; case 5: f617 = v; break;
        case 51: f599 = v; break; case 100: f682 = v; break;
        default: break;
        }
        break;
    default: break;
    }
}
int Battle::value(int bank, int key) {                                    // method_789
    switch (bank) {
    case 0: return key;
    case 3: return f675.at(std::size_t(key));
    case 4: {
        int item = (key >> 16) & 65535;
        if (item == 4096) { Actor* a = selected(); if (!a) throw JavaException("null_actor"); item = a->f780; }
        const mdata::Item* it = math_.item(item);
        if (!it) return 0;
        if ((key & 65535) == 0) return g_.items.at(std::size_t(g_.item_side)).at(std::size_t(item));   // field_1009 = field_1007[field_1006]
        if ((key & 65535) == 1) return it->f275[0];
        return 0;
    }
    case 5: {
        const int lo = (key >> 16) & 65535, n = (key & 65535) - lo + 1;
        return n <= 0 ? lo : math_.rand(n) + lo;
    }
    case 6:
        switch (key) {
        case 0: return g_.gil.at(std::size_t(g_.side));                 // class_20.method_891
        case 1: return f614; case 2: return f615; case 3: return f616; case 4: return f618; case 5: return f617;
        case 50: return f605; case 51: return f599; case 52: return f599 / f605;
        case 100: return f682; case 101: return f634;
        case 102: case 103: {                                             // method_808(0, 6) / (5, 13): actor 5 counts in both
            int n = 0, sum = 0;
            for (int k = key == 102 ? 0 : 5; k < (key == 102 ? 6 : 13); ++k) {
                const Actor& a = actors[std::size_t(k)];
                if (a.f683 && (a.f721 & 192) == 0) { ++n; sum += param(&a, 2); }
            }
            return n > 0 ? sum / n : 0;
        }
        case 104: return f612; case 105: return f613;
        default: return 0;
        }
    default: {                                                            // 1, 2 and anything else
        Actor* a = selected();
        if (!a) return 0;
        if (bank == 1) return a->f763.at(std::size_t(key));
        if (bank == 2) return param(a, key);
        return 0;
    }
    }
}
void Battle::set_status(int field, int v) {                               // method_791
    Actor* a = selected();
    if (!a) return;
    switch (field) {
    case 0: a->f721 = v; break; case 1: a->f722 = v; break;
    case 2: case 3: case 4: case 5: a->f709[std::size_t(field - 1)] = v; break;
    case 6: a->f710[1] = v; break; case 7: a->f758 = v; break; case 8: a->f759 = v; break; case 9: a->f713 = v; break;
    default: break;
    }
}
int Battle::status(int field) {                                           // method_792
    Actor* a = selected();
    if (!a) return 0;
    switch (field) {
    case 0: return a->f721; case 1: return a->f722;
    case 2: case 3: case 4: case 5: return a->f709[std::size_t(field - 1)];
    case 6: return a->f710[1]; case 7: return a->f758; case 8: return a->f759; case 9: return a->f713;
    default: return 0;
    }
}
bool Battle::target(int mode) {                                           // method_795
    Actor* a = selected();
    if (!a) return false;
    Actor* t = a->f777.at(std::size_t(a->f773));
    bool side = false;
    int m = 6;
    switch (mode) {
    case 250: t = a->f789; side = true; break;
    case 251: m = a->f776.at(std::size_t(a->f773)); break;
    case 252: t = a; side = true; break;
    case 253: t = a->f798; side = true; break;
    case 254: clear_targets(); f636 = 0; f637.fill(nullptr); f638 = 0; f639.fill(nullptr); f636 = 0; f634 = 0; return true;
    case 255: t = a; side = true; break;
    default: m = mode; break;
    }
    if (side) { if (!t) throw JavaException("null_target"); m = t->f687 == 0 ? 0 : 4; }
    build_targets(m, a, t, 0);
    restore_targets();
    if (f634 <= 0) t = nullptr;
    else if (t != f635[0]) t = f635[0];
    f673[std::size_t(f670)].v[9] = m;
    f673[std::size_t(f670)].v[10] = t ? t->f684 : -1;
    return true;
}
void Battle::load_targets(int slot) {                                     // method_796
    if (slot < 0 || slot > 8) return;
    f634 = f677[std::size_t(slot)];
    for (int k = 0; k < f634; ++k) {
        const int s = f676[std::size_t(slot)][std::size_t(k)];
        f635[std::size_t(k)] = s < 0 ? nullptr : &actors[std::size_t(s)];
    }
}
bool Battle::set_action(int type, int id) {                               // method_799
    Actor* a = selected();
    if (!a || type == 3) return false;
    const bool party = a->f687 == 0;
    if (!party && (a->f721 & 128)) return false;
    Frame& fr = f673[std::size_t(f670)];
    if (fr.v[9] == -1) {
        int kind = 4;
        if (type == 0) kind = t_.commands.at(std::size_t(id)).f508 & 255;
        else if (type == 1) kind = t_.magic.at(std::size_t(id)).f165;
        else if (type == 2) { const mdata::Item* it = math_.item(id); if (!it) throw JavaException("item_null"); kind = it->f265; }
        if (kind == 8) kind = party ? 5 : 1;
        else if (kind == 2) kind = party ? 1 : 5;
        else kind = party ? 4 : 0;
        target(kind);
    } else {
        a->f776.at(std::size_t(a->f773)) = fr.v[9];
        a->f777.at(std::size_t(a->f773)) = fr.v[10] >= 0 ? &actors[std::size_t(fr.v[10])] : nullptr;
    }
    a->f798 = a->f777.at(std::size_t(a->f773));
    clear_attack_bits(a);
    attack_bits(a, f672);
    if (party) {
        switch (type) {
        case 0: a->f772 = id; a->f778 = 0; push_action(*a, t_.commands.at(std::size_t(id)).f512); break;
        case 1: case 2: a->f779 = id; a->f778 = type; a->f775.at(std::size_t(a->f773)) = id; push_action(*a, 2); break;
        default: break;
        }
    } else {
        switch (type) {
        case 0: {
            const mdata::Command& c = t_.commands.at(std::size_t(id));
            a->f772 = id; a->f778 = 0; f671 = c.f512;
            if (c.f511 & 4096) a->f724 |= 2048;
            if (c.f511 & 8192) a->f724 |= 4096;
            queue_action(*a, 18, false);
            break;
        }
        case 1: case 2: a->f779 = id; a->f778 = type; f671 = 2; queue_action(*a, 18, false); break;
        default: break;
        }
    }
    overlap();
    return true;
}

// ---------------------------------------------------------------------------- method_782 / 785
bool Battle::script_hook(int hook, int id) const {                        // method_781 (bank 0)
    if (id == -1 || bsc_.empty()) return false;
    const int section = s32(bsc_, 0);
    const int record = s32(bsc_, (id << 2) + section) + section;
    return s16(bsc_, record + (hook << 1)) >= 0;
}
bool Battle::script_start(int bank, Actor* a, int mode, int id) {
    if (f670 >= 31 || !a || id == -1 || bsc_.empty()) return false;
    const int section = s32(bsc_, bank << 2);
    int pc = s32(bsc_, (id << 2) + section) + section;
    const int entry = mode == 4 && (a->f721 & 1024) ? 2 : mode;
    if (entry != 4 && entry != 100) {
        const int hook = s16(bsc_, pc + (entry << 1));
        if (hook < 0) return false;
        pc += hook + (entry << 1);
    } else {
        pc += 8;
        if (mode == 4 && bank == 0) ++a->f756;
    }
    Frame& f = f673[std::size_t(++f670)];
    f.v = {bank, mode, ++f647, a->f684, a->f684, pc, 255, a->f684, a->f684, -1, -1};
    f672 = 0;
    a->f748 = -1;
    return true;
}

bool Battle::script_run() {
    if (!scripting() || f673[std::size_t(f670)].v[2] < f647) return false;
    Frame* fr = &f673[std::size_t(f670)];
    int pc = fr->v[5];
    bool go = true, yield = false;
    const doja::Bytes& b = bsc_;
    auto end_frame = [&]() { script_pop(); return false; };
    while (pc != 0) {
        const int op = u8(b, pc);
        fr->v[6] = op;
        ++ops_run[std::size_t(op)];
        ++pc;
        switch (op) {
        case 1: pc += s16(b, pc); break;                                 // JMP (relative to the rel word)
        case 2: f611 = u8(b, pc); f610 |= 2; ++pc; yield = true; go = false; break;   // WAIT
        case 3: sound_requests.push_back({0, u8(b, pc)}); ++pc; break;
        case 4: sound_requests.push_back({0, 0}); break;
        case 5: sound_requests.push_back({7, u8(b, pc)}); ++pc; break;
        case 6: sound_requests.push_back({7, 0}); break;
        case 7: {                                                         // FLAG
            const int bank = u8(b, pc), key = s16(b, pc + 1), mode = u8(b, pc + 3);
            pc += 4;
            bool on = flag(bank, key);
            if (mode == 0) on = true; else if (mode == 1) on = false; else if (mode == 2) on = !on;
            set_flag(bank, key, on);
            break;
        }
        case 8: {                                                         // CALC
            const int db = u8(b, pc), dk = s32(b, pc + 1), opn = u8(b, pc + 5), sb = u8(b, pc + 6), sk = s32(b, pc + 7);
            const int x = value(db, dk), y = value(sb, sk);
            pc += 11;
            int r = x;
            switch (opn) {
            case 0: r = y; break;
            case 1: r = int(std::uint32_t(x) + std::uint32_t(y)); break;
            case 2: r = int(std::uint32_t(x) - std::uint32_t(y)); break;
            case 3: r = int(std::uint32_t(x) * std::uint32_t(y)); break;
            case 4: r = y == 0 ? 0 : (x == INT32_MIN && y == -1 ? x : x / y); break;
            case 5: r = y == 0 ? 0 : (y == -1 ? 0 : x % y); break;
            case 6: r = std::min(x, y); break;
            case 7: r = std::max(x, y); break;
            case 8: r = y == INT32_MIN ? y : std::abs(y); break;
            default: break;
            }
            set_value(db, dk, r);
            break;
        }
        case 9: {                                                         // IF
            bool ok = false;
            const int sub = u8(b, pc++);
            switch (sub) {
            case 0: {
                const int bank = u8(b, pc), key = s16(b, pc + 1), inv = u8(b, pc + 3);
                const bool clear = u8(b, pc + 4) != 0;
                pc += 5;
                ok = flag(bank, key) == (inv == 0);
                if (clear) set_flag(bank, key, false);
                break;
            }
            case 1: {
                const int ab = u8(b, pc), ak = s32(b, pc + 1), cmp = u8(b, pc + 5), bb = u8(b, pc + 6), bk = s32(b, pc + 7);
                const int x = value(ab, ak), y = value(bb, bk);
                pc += 11;
                switch (cmp) { case 0: ok = x == y; break; case 1: ok = x != y; break; case 2: ok = x < y; break; case 3: ok = x <= y; break; case 4: ok = x > y; break; case 5: ok = x >= y; break; default: break; }
                break;
            }
            case 2: {
                const int field = u8(b, pc), mask = s32(b, pc + 1), mode = u8(b, pc + 5);
                const bool clear = u8(b, pc + 6) != 0;
                const int v = status(field);
                pc += 7;
                if (mode == 0) ok = (v & mask) == mask; else if (mode == 1) ok = (v & mask) != 0; else if (mode == 2) ok = (v & mask) == 0;
                if (clear) set_status(field, v & ~mask);
                break;
            }
            case 3: {
                const int kind = u8(b, pc), id = s16(b, pc + 1);
                pc += 3;
                if (Actor* a = selected()) {
                    if (kind == 0) ok = id == a->f790;
                    else if (kind == 1) ok = id == a->f791;
                    else if (kind == 2) ok = a->f790 == 2 && id == a->f791;
                }
                break;
            }
            case 4: {
                const int kind = u8(b, pc), ind = u8(b, pc + 1), id = s16(b, pc + 2);
                pc += 4;
                Actor* a = search(kind, ind == 0 ? id : value(3, id));
                ok = a && a->f683;
                break;
            }
            case 5: {
                const int kind = u8(b, pc), id = s16(b, pc + 1);
                pc += 3;
                Actor* a = selected();
                if (a && a->f687 == 0) {
                    const mparty::Progression pr(t_, g_);
                    const mparty::MemberStatus& m = g_.members.at(std::size_t(a->f685->id));   // field_993[member id]
                    if (kind == 0) ok = pr.ability_learned(m, id);                            // class_20.method_1008
                    else if (kind == 1) ok = pr.magic_learned(m, id);                         // method_1000
                }
                break;
            }
            default: break;
            }
            pc += ok ? 2 : s16(b, pc);
            break;
        }
        case 10: target(u8(b, pc++)); break;                             // TARGET
        case 11: {                                                        // SELECT
            const int kind = u8(b, pc), ind = u8(b, pc + 1), id = s16(b, pc + 2);
            Actor* a = search(kind, ind == 0 ? id : value(3, id));   // the jar's own decompile (the research one reuses the kind)
            fr->v[4] = a ? a->f684 : -1;
            pc += 4;
            break;
        }
        case 12: {                                                        // MSG
            const int msg = s16(b, pc);
            const int hold = u8(b, pc + 2);
            pc += 3;
            top_message(bem(msg), hold == 0 ? 24 : -1);
            break;
        }
        case 13: f578 = false; break;
        case 14: f610 |= 256; yield = true; go = false; break;
        case 15: bottom_open(bem(s16(b, pc))); pc += 2; break;            // method_595 (story dialogue)
        case 16: bottom_close(); break;                                   // method_596
        case 17: f610 |= 512; yield = true; go = false; break;
        case 21: {                                                        // ANIM
            const int id = u8(b, pc);
            const bool hold = u8(b, pc + 1) != 0;
            pc += 2;
            if (Actor* a = selected()) {
                mfx::Obj& o = *gfx[std::size_t(a->f684)].obj;
                if (id == 255) pose(*a); else o.pic.play(id);
                if (hold) o.set_flag(16); else o.clear_flag(16);
            }
            break;
        }
        case 28: f610 |= 8; yield = true; go = false; break;            // EFFECT_WAIT
        case 29: {
            const int k = u8(b, pc), v = s16(b, pc + 1), w = u8(b, pc + 3);
            pc += 4;
            if (Actor* a = selected()) { a->f753 = k + 1; a->f754 = v; a->f755 = w; }
            break;
        }
        case 30: {                                                        // SET_ROLE
            const int which = u8(b, pc), kind = u8(b, pc + 1), ind = u8(b, pc + 2), id = s16(b, pc + 3);
            if (Actor* a = search(kind, ind == 0 ? id : value(3, id))) fr->v[which == 0 ? 7 : 8] = a->f684;
            pc += 5;
            break;
        }
        case 55: {                                                        // STATUS_BITS
            const int field = u8(b, pc), mask = s32(b, pc + 1), mode = u8(b, pc + 5);
            pc += 6;
            int v = status(field);
            if (mode == 0) v |= mask; else if (mode == 1) v &= ~mask;
            set_status(field, v);
            break;
        }
        case 71: {                                                        // TARGET_SAVE
            const int slot = u8(b, pc++);
            if (slot <= 8) {
                f677[std::size_t(slot)] = f634;
                for (int k = 0; k < f634; ++k) f676[std::size_t(slot)][std::size_t(k)] = f635[std::size_t(k)] ? f635[std::size_t(k)]->f684 : -1;
            }
            break;
        }
        case 72: load_targets(u8(b, pc++)); break;                       // TARGET_LOAD
        case 81: {                                                        // WOBBLE
            const int axis = u8(b, pc), amp = u8(b, pc + 1), n = u8(b, pc + 2);
            pc += 3;
            if (Actor* a = selected()) gfx[std::size_t(a->f684)].obj->wobble(axis, amp, n);
            break;
        }
        case 80: {                                                        // MOVE
            const int mode = u8(b, pc), x = s16(b, pc + 1), y = s16(b, pc + 3), frames = u8(b, pc + 5);
            pc += 6;
            if (Actor* a = selected()) {
                mfx::Obj& o = *gfx[std::size_t(a->f684)].obj;
                switch (mode) {
                case 0: case 3:
                    if (mode == 0) o.anchor(o.ax + x, o.ay + y); else o.anchor(x, y);
                    walk_to(*a, o.ax, o.ay, -1, -1);                      // method_744
                    if (a->f687 == 1) { a->f813 = o.ax; a->f814 = o.ay; }
                    break;
                case 1: home(*a, frames, true); break;                    // method_745
                case 2: step_forward(*a, frames); break;                  // method_746
                default: break;
                }
            }
            break;
        }
        case 82: f610 |= 4; yield = true; go = false; break;            // MOVE_WAIT
        case 83: {                                                        // SET_POS
            const int mode = u8(b, pc), x = s16(b, pc + 1), y = s16(b, pc + 3);
            pc += 5;
            if (Actor* a = selected()) {
                mfx::Obj& o = *gfx[std::size_t(a->f684)].obj;
                if (mode == 0) { a->f813 = o.px + x; a->f814 = o.py + y; }
                else if (mode == 1) { a->f814 = 70 + a->f684 * 25; if (a->f687 != 1) a->f813 = a->f716 == 0 ? 200 : 220; a->f813 += x; a->f814 += y; }
                else if (mode == 2) { a->f813 = x; a->f814 = y; }
                o.anchor(a->f813, a->f814);
            }
            break;
        }
        case 100: {                                                       // ACTION
            const int type = u8(b, pc), id = s16(b, pc + 1);
            pc += 3;
            if (set_action(type, id)) { yield = true; go = false; }
            break;
        }
        case 101: {                                                       // ACTION_RANDOM
            const int n = u8(b, pc++);
            if (n != 0) {
                int total = 0;
                for (int k = 0; k < n; ++k) total += u8(b, pc + (k << 2));
                int r = math_.rand(total), type = -1, id = -1;
                for (int k = 0; k < n; ++k) {
                    if ((r -= u8(b, pc + (k << 2))) <= 0) { type = u8(b, pc + (k << 2) + 1); id = s16(b, pc + (k << 2) + 2); break; }
                }
                pc += n << 2;
                if (set_action(type, id)) { yield = true; go = false; }
            }
            break;
        }
        case 102:                                                         // IMPACT: the effect the next hits show
            f665 = true; f666 = u8(b, pc) + 1; f667 = s16(b, pc + 1); f668 = u8(b, pc + 3);
            pc += 4;
            break;
        case 103: f665 = false; break;
        case 111: {                                                       // POWER
            const int ind = u8(b, pc);
            int v = s16(b, pc + 1);
            pc += 3;
            if (ind == 1) v = value(3, v);
            if (Actor* a = selected()) a->f718 = v;
            break;
        }
        case 112: if (Actor* a = selected()) a->f718 = 100; break;
        case 113: {                                                       // ATTACK_MODS
            const int el = u8(b, pc), race = u8(b, pc + 1), st = s16(b, pc + 2);
            pc += 4;
            if (Actor* a = selected()) { a->f719 = el; a->f720 = race; attack_bits(a, st); f672 = st; }
            break;
        }
        case 114:
            if (Actor* a = selected()) { a->f719 = 0; a->f720 = 0; clear_attack_bits(a); }
            f672 = 0;
            break;
        case 230: {                                                       // ACTOR_ORDER
            const int v = u8(b, pc++);
            if (Actor* a = selected()) gfx[std::size_t(a->f684)].obj->pic.prio = v == 255 ? prio_of(*a) : v;
            break;
        }
        case 240: set_phase(6); go = false; break;                       // BATTLE_END
        case 241: f546 = 3; go = false; break;
        case 242: set_phase(5); go = false; break;
        case 247: f594 = true; break;
        case 253: {                                                       // OPEN_MENU
            Actor& a = actors.at(std::size_t(fr->v[3]));
            command_queue(a);                                             // method_677
            a.f723 |= 524288;
            go = false;
            break;
        }
        case 254: actors.at(std::size_t(fr->v[3])).f756 = 0; [[fallthrough]];
        case 255: {
            if (fr->v[1] != 100) {
                Actor& o = actors.at(std::size_t(fr->v[3]));
                if (fr->v[0] == 0 && fr->v[1] != 1 && fr->v[1] != 0 && (o.f722 & 1024) == 0 && (f609 & 512) == 0) start_turn(o);
                if (fr->v[1] == 3) { kill(o, false); o.f724 &= -513; }             // the death script is over: method_667
            }
            return end_frame();
        }
        case 22: {                                                        // PALETTE
            const int who = u8(b, pc), mode = u8(b, pc + 1), c = int(mfx::jar_colour(u8(b, pc + 2)));
            if (u8(b, pc + 2) >= 27) throw JavaException("field_872");
            pc += 3;
            if (mode == 0) {
                if (who == 0) { if (Actor* a = selected()) palette_flash(a, c); }   // method_756
                else if (who == 1) palette_flash_targets(c);                  // method_757
            } else if (mode == 1) {
                if (who == 0) { if (Actor* a = selected()) target_tint(*a, c, 0); }   // method_758
                else if (who == 1) palette_tint_targets(c);                   // method_759
            }
            break;
        }
        case 23: tint_group(u8(b, pc++)); break;                         // PALETTE_RESET (method_803)
        case 210: {                                                       // PALETTE_FADE (method_802)
            const int which = u8(b, pc), ci = u8(b, pc + 1), s = u8(b, pc + 2), n = u8(b, pc + 3);
            const bool rev = u8(b, pc + 4) != 0;
            pc += 5;
            if (ci >= 27) throw JavaException("field_872");
            palette_fade_group(which, int(mfx::jar_colour(ci)), s, n, rev);
            break;
        }
        case 24: {                                                        // FADE
            const int which = u8(b, pc), ci = u8(b, pc + 1), a0 = u8(b, pc + 2), a1 = u8(b, pc + 3), n = u8(b, pc + 4);
            const bool rev = u8(b, pc + 5) != 0;
            pc += 6;
            if (ci >= 27) throw JavaException("field_872");
            const int c = int(mfx::jar_colour(ci));
            if (which == 0) fade_to(fx_->flash, c, a0, a1, n, rev);       // method_602(field_534)
            else if (which == 1) fade_to(f536, c, a0, a1, n, rev);        // method_602(field_536)
            else if (which == 2) background_tint(c, a1, n, false);        // method_610
            break;
        }
        case 25: {                                                        // FADE_OFF
            const int which = u8(b, pc++);
            if (which == 0) fx_->flash[0] &= -64;                         // method_604
            else if (which == 1) f536[0] &= -64;
            else if (which == 2) background_tint(-1, 0, 1, true);
            break;
        }
        case 26: {                                                        // FADE_WAIT
            const int which = u8(b, pc++);
            if (which == 0) f610 |= 16; else if (which == 1) f610 |= 32; else if (which == 2) f610 |= 1024;
            yield = true; go = false;
            break;
        }
        case 27: {                                                        // EFFECT
            const int spread = u8(b, pc), hit_only = u8(b, pc + 1), kind = u8(b, pc + 2), entry = s16(b, pc + 3), variant = u8(b, pc + 5);
            pc += 6;
            Actor& a = actors.at(std::size_t(fr->v[7]));
            math_.select_hand(&a, a.f748);                                // method_749
            if (spread == 0) {
                Actor* t = &actors.at(std::size_t(fr->v[8]));
                if (hit_only == 0 || (t->f723 & 1008) != 0) script_effect(kind, entry, &a, t, variant);
            } else if (spread == 1) {
                for (int k = 0; k < f634; ++k)
                    if (hit_only == 0 || (f635[std::size_t(k)]->f723 & 1008) != 0) script_effect(kind, entry, &a, f635[std::size_t(k)], variant);
            }
            break;
        }
        case 50: {                                                        // SHAKE
            const int x = u8(b, pc), y = u8(b, pc + 1), n = u8(b, pc + 2);
            pc += 3;
            shake_start(f537, x, y, n);
            break;
        }
        case 51: shake_stop(f537); break;
        case 52: {                                                        // BACKGROUND
            const int bg = u8(b, pc), pal = u8(b, pc + 1);
            pc += 2;
            load_background(bg, pal);
            draw_background(buffer0_);                                    // method_609(method_1062(0))
            break;
        }
        case 53: {                                                        // TRANSFORM
            const int model = s16(b, pc), pal = u8(b, pc + 2);
            const bool restart = u8(b, pc + 3) != 0;
            pc += 4;
            Actor* a = selected();
            if (a && a->f687 == 1) { a->f723 |= 16384; reshape(*a, model, pal, restart); yield = true; go = false; }
            break;
        }
        case 54: {                                                        // BACKGROUND_EFFECT
            const int on = u8(b, pc), layer = u8(b, pc + 1), bank = u8(b, pc + 2), entry = s16(b, pc + 3), variant = u8(b, pc + 5);
            pc += 6;
            static constexpr int banks[6] = {1, 2, 3, 4, 5, 6};          // field_526
            if (on == 0) { if (bank >= 6) throw JavaException("field_526"); background_effect(layer, banks[bank], entry, variant); }
            else background_effect_stop(layer);
            break;
        }
        case 56: {                                                        // PLAYER_MODEL
            const int sheet = s16(b, pc), pal = u8(b, pc + 2), anim = u8(b, pc + 3);
            pc += 4;
            Actor* a = selected();
            if (a && a->f687 == 0) {
                mparty::MemberStatus& m = *a->f685;                       // field_192..195
                m.custom_gfx = sheet != 0; m.f193 = sheet; m.f194 = pal; m.f195 = anim;
                party_sprite(*a);                                         // method_647
                pose(*a);                                                 // method_742
            }
            break;
        }
        case 60:                                                          // REVIVE_ALL: action 29
            if (Actor* a = selected()) queue_action(*a, 29, false);
            yield = true; go = false;
            break;
        case 61: {                                                        // GUEST_JOIN: a member steps into a free place
            const int member = u8(b, pc++);
            Actor* a = search(1, member) ? nullptr : free_place();
            if (!a) break;
            join(a->f684, member);
            party_actor(*a, member);
            f608 |= 8192; ++f612;
            mfx::Obj& o = *gfx[std::size_t(a->f684)].obj;
            drop_action(*a);
            a->f812 = 0;
            pose(*a);
            hide_overlay(*a);
            a->f813 = a->f716 == 0 ? 200 : 220;                           // method_656
            o.anchor(a->f813, a->f814);
            o.place(a->f813 + 64, a->f814);
            home(*a, 7, true);
            if (f607 & 4) { o.pic.set_flag(1); gfx[std::size_t(a->f684)].overlay.set_flag(1); }
            start_turn(*a);
            break;
        }
        case 104: {                                                       // COMMAND
            const int command = u8(b, pc++);
            if (Actor* a = selected()) {
                f578 = false;
                while (a->f793) end_action(*a);
                queue_command(*a, command);                               // method_684
                a->f723 &= -2097153;
                a->f723 |= 1048576;
                script_pop();
                return false;
            }
            break;
        }
        case 105:                                                         // TURN_RESET
            if (Actor* a = selected()) {
                reset_turn(*a); cancel_charge(*a);
                end_timer663(*a); end_timer664(*a); end_timer665(*a);
                start_turn(*a);
            }
            break;
        case 110: {                                                       // ATTACK
            const int sub = u8(b, pc), heal_flag = u8(b, pc + 1), self_frame = u8(b, pc + 2), ind = u8(b, pc + 3);
            int power = s16(b, pc + 4);
            const bool heal = heal_flag != 0;
            pc += 6;
            if (ind == 1) power = value(3, power);
            Actor* a = selected();
            switch (sub) {
            case 0: {
                const int el = u8(b, pc), race = u8(b, pc + 1), st = s16(b, pc + 2);
                pc += 4;
                if (a) {
                    math_.select_hand(a, a->f748);                        // method_749
                    a->f718 = power; a->f719 = el; a->f720 = race;
                    attack_bits(a, st);
                    sync_math(); math_.normal_attack(*a, heal); unsync_math();   // method_711
                    a->f718 = 100; a->f719 = 0; a->f720 = 0;
                    clear_attack_bits(a);
                }
                break;
            }
            case 1: case 2: {
                const int ind2 = u8(b, pc);
                int pw = s16(b, pc + 1);
                const int el = u8(b, pc + 3), race = u8(b, pc + 4), st = s16(b, pc + 5);
                pc += 7;
                if (ind2 == 1) pw = value(3, pw);
                if (a) {
                    a->f718 = power; a->f719 = el; a->f720 = race;
                    attack_bits(a, st);
                    sync_math(); math_.spell_attack(*a, sub == 1, heal, pw); unsync_math();   // method_712
                    a->f718 = 100; a->f719 = 0; a->f720 = 0;
                    clear_attack_bits(a);
                }
                break;
            }
            case 3: {
                const int spell = s16(b, pc);
                pc += 2;
                if (a && spell > 0) {
                    a->f718 = power; a->f779 = spell;
                    sync_math(); math_.magic_attack(*a); unsync_math();    // method_721
                    a->f718 = 100;
                }
                break;
            }
            case 4: {
                const int which = u8(b, pc);
                const int lo = static_cast<std::int8_t>(b.at(std::size_t(pc + 1)));
                const int span = static_cast<std::int8_t>(b.at(std::size_t(pc + 2))) - lo;
                const int vbank = u8(b, pc + 3), vkey = s32(b, pc + 4);
                pc += 8;
                if (!a) throw JavaException("NullPointerException");
                for (int k = 0; k < f634; ++k) {
                    Actor& t = *f635[std::size_t(k)];
                    if (((a->f724 & 8192) == 0 || t.f717 == 0) && (t.f722 & 3072) == 0 && (t.f721 & 192) == 0) {
                        const int saved = fr->v[4];
                        fr->v[4] = self_frame == 0 ? saved : t.f684;
                        int v = value(vbank, vkey) * power / 100;
                        fr->v[4] = saved;
                        v += v * (math_.rand(span * 100) + lo * 100) / 10000;
                        if (which == 0) {
                            t.f726 -= heal ? -v : v;
                            t.f723 |= 25;
                            sync_math(); math_.clamp_hp_delta(t); unsync_math();   // method_708
                        } else if (which == 1) {
                            t.f728 -= heal ? -v : v;
                            t.f723 |= 41;
                            t.f728 = std::min(std::max(t.f728, -999), 999);
                        }
                    } else t.f723 |= 2;
                }
                break;
            }
            case 5: {
                const int what = s16(b, pc);
                pc += 2;
                if (a && what > 0)
                    for (int k = 0; k < f634; ++k) {
                        Actor& t = *f635[std::size_t(k)];
                        const mdata::Monster* m = t.f686 >= 0 && std::size_t(t.f686) < t_.monsters.size() && t_.monsters[std::size_t(t.f686)] ? &*t_.monsters[std::size_t(t.f686)] : nullptr;
                        if (!m) continue;                                 // class_20.method_937: null
                        if (what == 1) {                                  // method_722: gil
                            f617 = std::max(1, m->f484 / 4);
                            g_.gil[std::size_t(g_.item_side)] = std::min(std::max(g_.gil[std::size_t(g_.item_side)] + f617, 0), g_.f986);   // method_893
                        } else if (what == 2) {                           // method_723: an item
                            f618 = m->f494[2];
                            mparty::Progression(t_, g_).add_item(f618, 1);   // method_888
                        }
                    }
                break;
            }
            default: break;
            }
            break;
        }
        case 220: show_group(u8(b, pc++), true); break;                  // SHOW (method_805)
        case 221: show_group(u8(b, pc++), false); break;                 // HIDE
        case 245:                                                         // method_725(false): show the damage
            sync_math(); math_.build_targets(nullptr); unsync_math();
            f592 = true; f593 = false;
            yield = true; go = false;
            break;
        case 246: f595 = true; f596 = false; yield = true; go = false; break;   // method_728(false): commit it
        case 250: event_group(u8(b, pc++), true, false); break;          // method_807
        case 251: event_group(u8(b, pc++), true, true); break;
        case 252: event_group(u8(b, pc++), false, false); break;
        default: return end_frame();                                      // every op without a handler ends the script
        }
        if (!go) break;
    }
    fr->v[5] = pc;
    return yield;
}

// ---------------------------------------------------------------------------- the ATB phase
int Battle::battle_end() const {                                          // method_560
    int party = 0, enemies = 0;
    for (const Actor& a : actors) if (a.f683 && (a.f721 & 192) == 0) { if (a.f687 == 0) ++party; else ++enemies; }
    if (party <= 0) return 512;
    if (enemies <= 0) return 256;
    return (f608 & 1024) ? 1024 : 0;
}
bool Battle::end_check() {                                                // method_561
    const int end = battle_end();
    if (end == 0) return false;
    if (end == 512) { f573 = false; close_command(false); f553 = false; f608 |= 512; set_phase(4); return true; }
    if (end != 256) return false;
    f573 = false; close_command(false); f553 = false; f608 |= 256; set_phase(3);
    for (int k = 0; k < 5; ++k) hide_overlay(actors[std::size_t(k)]);    // method_660
    return true;
}
bool Battle::party_can_act() const {                                      // method_563
    if (f607 & 16) return false;
    int able = 0, away = 0;
    for (int k = 0; k < 5; ++k) {
        const Actor& a = actors[std::size_t(k)];
        if (a.f683 && (a.f721 & 7872) == 0 && (a.f722 & 2) == 0) { ++able; if (a.f722 & 132096) ++away; }
    }
    return able != away && able > 0;
}
bool Battle::can_act(const Actor& a) {                                    // method_675
    if (a.f721 & 6336) return false;
    return (a.f722 & 2) ? false : a.f761[0] <= 0;
}
void Battle::command_queue(Actor& a) {                                    // method_677
    if (a.f687 == 1) return;
    for (const Actor* q : f642) if (q && q->f684 == a.f684) return;
    f642[std::size_t(f641)] = &a;
    f641 = (f641 + 1) % 13;
}
Actor* Battle::ready_pop() {                                              // method_678
    if (f643 == f644) return nullptr;
    Actor* a = f645[std::size_t(f643)];
    f645[std::size_t(f643)] = nullptr;
    f643 = (f643 + 1) % 13;
    return a;
}
void Battle::ready_push(Actor& a) {                                       // method_679
    for (const Actor* q : f645) if (q && q->f684 == a.f684) return;
    f645[std::size_t(f644)] = &a;
    f644 = (f644 + 1) % 13;
}
bool Battle::auto_command(Actor& a) {                                     // method_564
    if (a.f721 & 1536) {                                                  // confused / berserk: an automatic command
        if (f558 == &a) close_command(false);                             // method_572
        a.f785[0] = &a;
        if (a.f721 & 1024) a.f784[0] = math_.rand(9999) < 7000 ? 2 : 6; else a.f784[0] = 6;
        a.f782 = 1;
        // The jar build: berserk with command 6 takes command 5 when the actor's first command
        // whose field_512 is 1 has field_508 bit 3.
        if ((a.f721 & 512) && a.f784[0] == 6) {
            for (int n = 0; n < 64 && a.f764[std::size_t(n)] >= 0; ++n) {
                const mdata::Command& c = t_.commands.at(std::size_t(a.f764[std::size_t(n)]));
                if (c.f512 == 1) { if (c.f508 & 8) a.f784[0] = 5; break; }
            }
        }
        queue_command(a, 1);                                              // method_684
        return true;
    }
    return script_start(0, &a, 4, a.f688);
}
void Battle::field_status() {                                             // method_816
    for (int k = 0; k < 12; ++k) f539[std::size_t(k)] = 0;
    for (const Actor& a : actors) {
        if (!a.f683 || (a.f722 & 2097152) == 0) continue;
        const mdata::Magic& m = t_.magic.at(std::size_t(a.f792));
        const int bits = m.f159[6], power = m.f159[4], sign = m.f159[1], side = m.f159[2];
        for (int b = 0; b < 6; ++b) {
            if ((bits & (1 << b)) == 0) continue;
            int who = a.f687;
            if (side == 2) who = (who + 1) & 1;
            const int k = b + who * 6;
            if (power > std::abs(f539[std::size_t(k)])) f539[std::size_t(k)] = sign == 1 ? -power : power;
        }
    }
    if (f539[1] == 0 && f539[7] == 0) f539[12] = (f605 << 4) / 4;
    if (f539[2] == 0 && f539[8] == 0) f539[13] = (f605 << 4) / 4;
}
void Battle::atb() {                                                      // method_565
    bool hold = ((f608 & 1) && !party_can_act()) || (f554 && g_.f974 == 0 && (f573 || (f608 & 65536)));
    for (int k = 0; k < 13; ++k) {                                        // each actor's init hook, once
        if (f678[std::size_t(k)]) continue;
        f678[std::size_t(k)] = true;
        Actor& a = actors[std::size_t(k)];
        if (a.f683 && script_start(0, &a, 0, a.f688)) { f609 |= 1; return; }
    }
    if (f681 > 0 && !hold) {                                              // the formation's monitor script
        for (Actor& a : actors) {
            if (!a.f683) continue;
            if (script_start(0, &a, 100, f681)) { f609 |= 4; if (script_run()) return; }
            break;
        }
    }
    f609 &= -5;
    field_status();
    for (Actor& a : actors) {                                             // death hooks
        if (!a.f683 || (a.f723 & 268435456) == 0) continue;
        a.f723 &= -268435457;
        if (script_start(0, &a, 3, a.f688)) { a.f724 |= 512; if (script_run()) return; }
    }
    f609 &= -2;
    for (Actor& a : actors) if (a.f683 && (a.f723 & 16777216)) { a.f718 = 100; a.f723 &= -16777217; }
    for (Actor& a : actors) {                                             // counter hooks
        if (a.f683 && (a.f723 & 8388608)) {
            a.f723 &= -8388609;
            if ((f609 & 1) == 0) {
                if ((a.f721 & 7360) || ((a.f721 & 512) && (a.f722 & 65536) == 0) || ((a.f722 & 2) && (a.f722 & 65536) == 0) ||
                    !a.f789 || a.f687 == a.f789->f687) {
                    a.f758 = 0;
                } else if (script_start(0, &a, 1, a.f688)) {
                    a.f723 |= 16777216;
                    f609 |= 513;
                    if (script_run()) return;
                } else if (a.f687 == 0 && (a.f758 & 1) && a.f685->mods[1] > 0 && math_.rand(100) < a.f685->mods[1] && a.f789 && (a.f789->f721 & 192) == 0) {
                    f609 |= 513;
                    a.f723 |= 16777216;
                    a.f772 = 1; a.f776[0] = a.f789->f687 == 1 ? 4 : 0; a.f777[0] = a.f789; a.f773 = 0; a.f774 = 1; a.f778 = 0; a.f718 = 50;
                    queue_action(a, 10, false);
                    top_message(sys(314), -1);
                    return;
                }
            }
        }
        a.f758 = 0;
    }
    for (Actor& a : actors) if (a.f683) a.f758 = 0;
    f609 &= -514;
    if (end_check()) return;
    if (hold) return;
    bool blocked = false;
    status_ticks(blocked);
    if (blocked) return;
    ++f599;
    Actor* a = ready_pop();
    if (a && can_act(*a) && (a->f723 & 2097152)) {
        f609 &= -2;
        if (a->f687 == 0) {                                               // the chosen command becomes the action (kind 10)
            clear_action(*a);                                             // method_686
            a->f772 = a->f781;
            for (int k = 0; k < 4; ++k) { a->f775[std::size_t(k)] = a->f783[std::size_t(k)]; a->f776[std::size_t(k)] = a->f784[std::size_t(k)]; a->f777[std::size_t(k)] = a->f785[std::size_t(k)]; }
            a->f773 = 0;
            a->f774 = a->f782;
            a->f778 = a->f786;
            queue_action(*a, 10, false);
            ++a->f756;
            a->f723 |= 33554432;
            overlap();
            return;
        }
        bool automatic;
        if ((a->f721 & 512) == 0) {
            if ((a->f721 & 1024) && !script_hook(2, a->f688)) {
                f671 = 1; a->f776[0] = math_.rand(9999) < 7000 ? 6 : 2; a->f777[0] = nullptr; a->f773 = 0; a->f774 = 1;
                automatic = true;
            } else automatic = false;
        } else {
            f671 = 1;
            a->f776[0] = (a->f721 & 1024) && math_.rand(9999) < 7000 ? 6 : 2;
            a->f777[0] = nullptr; a->f773 = 0; a->f774 = 1;
            automatic = true;
        }
        if (!automatic) script_start(0, a, 4, a->f688);
        else queue_action(*a, 18, false);
        --f628;
        a->f723 |= 33554432;
        overlap();
        return;
    }
    for (Actor& b : actors) {                                             // the clocks
        if (!b.f683 || !can_act(b) || (b.f723 & 2097152)) continue;
        if (b.f723 & 1048576) {
            b.f770 += math_.stat(b, 5, 5);
            if (b.f770 >= b.f771) { b.f723 &= -1048577; ready_push(b); b.f723 |= 2097152; }
        } else if ((b.f723 & 524288) == 0) {
            b.f768 += math_.stat(b, 5, 5);
            if (b.f768 >= b.f769) {
                if (b.f687 == 0) {
                    if (b.f722 & 2097152) {                               // method_812, then method_742
                        b.f812 = 0; b.f792 = 0; b.f722 &= -2097153;
                        release_stand(b); b.f753 = b.f754 = b.f755 = 0;
                        pose(b);
                    }
                    if (!auto_command(b)) {                                // the command window opens from the queue
                        command_queue(b);
                        b.f723 |= 524288;
                    }
                } else {
                    b.f771 = f605 / 8;
                    b.f770 = 0;
                    b.f723 |= 1048576;
                }
            }
        }
    }
}
void Battle::status_ticks(bool& blocked) {                                // method_565, label565
    if (f539[16] > 0) {
        f539[16] -= 16;
        if (f539[16] <= 0) {                                              // the field magic ends: method_610 back
            f539[16] = 0;
            static constexpr int colours[8] = {2, 4, 5, 1, 0, 3, 25, 7};  // field_521
            for (int k = 0; k < 8; ++k) if (f539[14] & (1 << k)) background_tint(int(mfx::jar_colour(colours[k])), 128, 8, true);
            f611 = 8; f610 |= 2; blocked = true;
            return;
        }
    }
    bool hp = false, mp = false;
    if (f539[12] > 0) { f539[12] -= 16; if (f539[12] <= 0) { f539[12] = (f605 << 4) / 4; hp = true; } }
    if (f539[13] > 0) { f539[13] -= 16; if (f539[13] <= 0) { f539[13] = (f605 << 4) / 4; mp = true; } }
    for (Actor& a : actors) {
        if (!a.f683 || (a.f721 & 192) || (a.f722 & 3072)) continue;
        bool changed = false;
        if (hp) {
            const int r = f539[std::size_t(1 + a.f687 * 6)];
            if (r < 0) {
                a.f694 += std::min(a.f693 * r / 255, -1);
                if (a.f694 <= 0) { a.f694 = 0; if (!a.f807) { kill(a, true); if (a.f687 == 0) pose(a); blocked = true; continue; } }   // method_667
            } else if (r > 0) { a.f694 += std::max(a.f693 * r / 255, 1); if (a.f694 > a.f693) a.f694 = a.f693; }
            if (low_hp(a)) pose(a);
        }
        if (mp) {
            const int r = f539[std::size_t(2 + a.f687 * 6)];
            if (r < 0) { a.f696 += std::min(a.f695 * r / 255, -1); if (a.f696 <= 0) a.f696 = 0; }
            else if (r > 0) { a.f696 += std::max(a.f695 * r / 255, 1); if (a.f696 >= a.f695) a.f696 = a.f695; }
        }
        auto_status(a);
        for (int k = 0; k < 18; ++k) {
            int r = 0;
            switch (k) {
            case 1: if (a.f761[1] > 0 || a.f737 != 16) { if (--a.f761[1] <= 0) { a.f737 = 16; r = 1; } } break;
            case 3: if (a.f722 & 2) { if (--a.f761[0] <= 0) { a.f722 &= -3; r = 1; } } break;
            case 4:                                                       // regen: heal, show and commit it
                if (a.f722 & 128) {
                    --a.f761[6];
                    if (a.f761[6]-- <= 0) {
                        a.f726 = std::max(a.f693 / 64, 1);
                        a.f723 |= 17;
                        show_damage_flag(false);                          // method_725(false)
                        commit_flag(false);                               // method_728(false)
                        if (--a.f761[7] <= 0) { a.f722 &= -129; r = 1; }
                        else a.f761[6] = f605;
                    }
                }
                break;
            case 5:                                                       // the slow poison of field_722 bit 6
                if (a.f722 & 64) {
                    a.f761[8] -= 16;
                    if (a.f761[8] <= 0) {
                        a.f694 -= std::max(a.f693 / 128, 1);
                        if (a.f694 <= 0) {
                            a.f694 = 0;
                            if (!a.f807) {
                                if (a.f687 == 0) { kill(a, true); pose(a); }
                                else if (a.f687 == 1) { a.f723 |= 131072; kill(a, true); }
                                r = 2;
                                break;
                            }
                        }
                        if (low_hp(a)) pose(a);
                        if (--a.f761[9] <= 0) { a.f722 &= -65; r = 1; }
                        else a.f761[8] = (f605 << 4) / 6;
                    }
                }
                break;
            case 6: if (a.f761[2] > 0 || a.f739 != 32) { if (--a.f761[2] <= 0) { a.f739 = 32; r = 1; } } break;
            case 8: if (a.f761[3] > 0 || a.f740 != 32) { if (--a.f761[3] <= 0) { a.f740 = 32; r = 1; } } break;
            case 10: if (a.f761[4] > 0 || a.f742 != 32) { if (--a.f761[4] <= 0) { a.f742 = 32; r = 1; } } break;
            case 13: if (a.f761[12] > 0) { if (--a.f761[12] <= 0) { a.f722 &= -33; r = 1; } } break;
            case 14: if (a.f761[13] > 0) { if (--a.f761[13] <= 0) { a.f722 &= -9; r = 1; } } break;
            case 15: if (a.f761[14] > 0) { if (--a.f761[14] <= 0) { a.f722 &= -17; r = 1; } } break;
            case 17:
                if ((a.f722 & 2) == 0 && (a.f722 & 1)) {
                    a.f761[15] -= a.f737;
                    if (a.f761[15] <= 0) {
                        if (--a.f761[16] < 0) { a.f722 &= -2; kill(a, true); r = 2; break; }   // doom
                        else a.f761[15] = (f605 << 4 << 1) / 5;
                    }
                }
                break;
            default: break;
            }
            if (r == 1) changed = true;
            else if (r == 2) { blocked = true; changed = true; break; }   // a death ends this actor's statuses (label449)
        }
        if ((a.f722 & 2) == 0) {
            if (a.f721 & 256) {                                           // turning to stone
                a.f761[17] -= a.f737;
                if (a.f761[17] <= 0) {
                    changed = true;
                    if (petrify_step(a, 1)) {                             // method_729
                        if (a.f687 == 1 && a.f793) blocked = true;
                        pose(a);
                        continue;
                    }
                }
            }
            if (a.f721 & 4096) {
                a.f761[5] -= a.f737;
                if (a.f761[5] <= 0) {
                    if (math_.rand(10000) >= a.f761[31] / 8 / 4 && a.f761[31] / 8 < 10000) {
                        a.f761[5] = atb_length(a) / 4;
                        a.f761[31] += (512 + math_.stat(a, -1, 7)) * 100 / 16;
                    } else { a.f721 &= -4097; changed = true; a.f761[5] = 0; a.f761[31] = 0; }
                }
            }
            if (a.f721 & 2048) {
                a.f761[32] -= a.f737;
                if (a.f761[32] <= 0) {
                    if (math_.rand(10000) >= a.f761[33] / 8 / 4 && a.f761[33] / 8 <= 10000) {
                        a.f761[32] = atb_length(a) / 4;
                        a.f761[33] += (512 + a.f700) * 100 / 16;
                    } else { a.f721 &= -2049; changed = true; a.f761[32] = 0; a.f761[33] = 0; }
                }
            }
            if (a.f721 & 3) {                                             // poison
                a.f761[10] -= a.f737;
                if (a.f761[10] <= 0) {
                    int hurt = (a.f721 & 2) ? a.f693 / 8 : a.f693 / 16;
                    hurt -= a.f693 * math_.stat(a, -1, 7) / 3200;
                    a.f726 = -std::max(hurt, 1);
                    a.f723 |= 17;
                    a.f761[10] = atb_length(a) * 5 / 4;                    // method_732(a, 10)
                    show_damage_flag(false);
                    commit_flag(false);
                }
            }
        }
        if (changed) pose(a);
    }
}
}  // namespace trainman::mbattle
