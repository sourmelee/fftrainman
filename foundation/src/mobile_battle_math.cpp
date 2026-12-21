// Battle resolution routines (class_16), ported from FFOracle ffd/mobile/battle.py (jar-verified).
// Each function names its Python model; the comments there carry the Mobile/Android notes.
#include "trainman/mobile_battle_math.hpp"
#include <algorithm>
#include <cstdlib>

namespace trainman::mbattle {
namespace {
constexpr int element_factors[5] = {16, 24, 8, 0, -16};   // c.a (class_16.field_520)

int s32(long long v) { return std::int32_t(std::uint32_t(v)); }
int jdiv(long long a, long long b) {
    if (b == 0) throw JavaException("ArithmeticException: / by zero");
    return s32(a / b);                                    // C++ truncates toward zero like Java
}
int mul(long long a, long long b) { return s32(a * b); }
int asr(int v, int n) { return v >> n; }                  // arithmetic shift on int32
int iabs(int v) { return v == INT32_MIN ? v : std::abs(v); }
mparty::MemberStatus& member(const Actor& a) {
    if (!a.f685) throw JavaException("NullPointerException: b.field_685");
    return *a.f685;
}
}  // namespace

int Math::rand(int n) {
    if (!rng_) throw std::logic_error("battle_without_rng");
    return rng_->rand(n);
}
const mdata::Item* Math::item(int id) const {             // j.a(I)Lk;
    if (!t_ || id < 0 || id >= 640 || std::size_t(id) >= t_->items.size()) return nullptr;
    return &t_->items[std::size_t(id)];
}
const mdata::Magic& Math::spell(int id) const {           // j.a(I)Ln; (unchecked array access)
    const auto* list = magic_override ? magic_override : (t_ ? &t_->magic : nullptr);
    if (!list || id < 0 || std::size_t(id) >= list->size()) throw JavaException("ArrayIndexOutOfBoundsException: magic");
    return (*list)[std::size_t(id)];
}
namespace {
const mdata::Item& deref(const mdata::Item* it) {
    if (!it) throw JavaException("NullPointerException: item");
    return *it;
}
}  // namespace

int Math::stat(const Actor& a, int k, int which) {        // battle.stat
    int v = 0, boost = 0, n = 0;
    const int st = a.f722, act = a.f724;
    const auto& t = a.f761;
    switch (which) {
    case 0: v = a.f692; break;
    case 1:
        v = a.f697;
        if (st & 0x4000000) { boost = t[36]; ++n; }
        if (act & 4) { boost = s32(boost + static_cast<long long>(t[22])); ++n; }
        break;
    case 2: v = a.f701; break;
    case 3:
        v = a.f699;
        if (act & 8) { boost = t[24]; ++n; }
        if (st & 0x4000000) { boost = s32(boost + static_cast<long long>(t[38])); ++n; }
        if (act & 4) { boost = s32(boost + static_cast<long long>(t[22])); ++n; }
        break;
    case 4:
        v = a.f700;
        if (act & 16) { boost = t[26]; ++n; }
        if (st & 0x4000000) { boost = s32(boost + static_cast<long long>(t[39])); ++n; }
        if (act & 4) { boost = s32(boost + static_cast<long long>(t[22])); ++n; }
        break;
    case 5: v = a.f737; break;
    case 6:
        v = a.f708;
        if (st & 0x4000000) { boost = t[40]; ++n; }
        if (act & 4) { boost = s32(boost + static_cast<long long>(t[22])); ++n; }
        break;
    case 7:
        v = a.f698;
        if (st & 0x4000000) { boost = t[37]; ++n; }
        if (act & 4) { boost = s32(boost + static_cast<long long>(t[22])); ++n; }
        break;
    default: break;
    }
    if (boost > 0) {
        if (n > 1) boost = s32(boost - static_cast<long long>(n - 1) * 100);
        v = jdiv(mul(v, boost), 100);
    }
    if (k >= 0) {
        const int idx = k + a.f687 * 6;
        if (idx < 0 || idx >= 17) throw JavaException("ArrayIndexOutOfBoundsException: side");
        return std::max(0, s32(v + static_cast<long long>(jdiv(mul(v, side[std::size_t(idx)]), 100))));
    }
    return std::max(0, v);
}

int Math::element_point(Actor& t, int elem) {             // battle.element_point
    int e = 16;
    if (side[16] > 0 && (elem & side[14])) e = jdiv(16LL * side[15], 100);
    for (int k = 1; k < 5; ++k) {
        if ((t.f722 & 0x400000) && t.f761[28] == k && (t.f761[29] & elem)) {
            t.f723 = s32(t.f723 | 0x1000);
            e = jdiv(mul(e, element_factors[k]), 16);
        } else if (t.f709[std::size_t(k)] & elem) {
            e = jdiv(mul(e, element_factors[k]), 16);
        }
    }
    return e;
}

int Math::race_point(const Actor& t, int race) {          // battle.race_point
    int r = 16;
    if (race & t.f710[1]) r += 8;
    if (race & t.f710[2]) r >>= 1;
    return r;
}
int Math::mod_up(const Actor& a, int v, int k) {
    if (a.f683 && a.f687 == 0) {
        const auto& m = member(a);
        return std::max(0, jdiv(mul(v, std::min(200, std::max(0, 100 + m.mods[std::size_t(k)]))), 100));
    }
    return v;
}
int Math::mod_down(const Actor& a, int v, int k) {
    if (a.f683 && a.f687 == 0) {
        const auto& m = member(a);
        return std::max(0, jdiv(mul(v, std::min(100, std::max(0, 100 - m.mods[std::size_t(k)]))), 100));
    }
    return v;
}

int Math::revision(Actor& a, int v, bool phys) {          // battle.revision
    const int st = a.f721;
    int r = v;
    if (phys) {
        if (st & 512) r = s32(v + static_cast<long long>(v >> 1));
        if (st & 16384) r >>= 1;
        if (st & 48) r = 0;
        r = mod_up(a, r, 19);
    } else {
        if (st & 8) r = v >> 1;
        if (st & 16384) r >>= 1;
        if (st & 32) r = 0;
        r = mod_up(a, r, 20);
    }
    if (a.f722 & 0x80000) {
        r = jdiv(mul(r, a.f761[20]), 100);
        a.f724 = s32(static_cast<std::uint32_t>(a.f724) | 0x80000000u);
    }
    return jdiv(mul(r, a.f718), 100);
}

bool Math::equip_flag(const Actor& a, int mask) {         // battle.equip_flag (global member array)
    if (a.f683 && a.f687 == 0) {
        if (!members || a.f686 < 0 || std::size_t(a.f686) >= members->size())
            throw JavaException("ArrayIndexOutOfBoundsException: members");
        const auto& m = (*members)[std::size_t(a.f686)];
        for (int s = 0; s < 5; ++s) {
            const int iid = m.equip[std::size_t(s)];
            if (iid > 0) if (const auto* it = item(iid)) if (it->f269 & mask) return true;
        }
    }
    return false;
}

int Math::phys_damage(Actor& a, Actor& t, int pct) {      // battle.phys_damage
    if (a.f809) return s32(t.f694 - 1LL);
    int w, power;
    if (a.f687 == 0) {
        const int lv = stat(a, 0, 0), st = stat(a, 3, 1);
        w = a.f701;
        const auto& m = member(a);
        auto hp_pct = [&] { return jdiv(mul(a.f694, 100), a.f693); };
        if (m.mods[26] > 0) { const int p = hp_pct(); w = s32(w + static_cast<long long>(jdiv(mul(jdiv(mul(w, m.mods[26]), 100), p), 100))); }
        if (m.mods[27] > 0) { const int p = s32(100 - static_cast<long long>(hp_pct())); w = s32(w + static_cast<long long>(jdiv(mul(jdiv(mul(w, m.mods[27]), 100), p), 100))); }
        power = std::max(64, s32(static_cast<long long>(s32(static_cast<long long>(lv) + st + st + st)) << 2));
    } else {
        w = stat(a, 3, 2);
        power = s32(static_cast<long long>(a.f702) << 6);
    }
    if (pct > 0) power = jdiv(mul(power, pct), 100);
    int elem = a.f719, race = a.f720;
    if ((a.f724 & 0x40000) == 0 || a.f687 == 1) {
        if (a.f719 == 0) elem |= a.f709[0];
        if (a.f720 == 0) race |= a.f710[0];
    }
    int e = element_point(t, elem);
    const bool neg = e < 0;
    e = iabs(e);
    const int rp = race_point(t, race);
    int d = s32(static_cast<long long>(w) << 6);
    const int spread = std::max(128, jdiv(d, 20));
    int df = s32(static_cast<long long>(t.f704) << 6);
    if (t.f721 & 0x4000) df >>= 1;
    if (t.f722 & 0x80000) df >>= 1;
    if (t.f721 & 48) { d = s32(static_cast<long long>(d) << 1); df = 0; }
    d = jdiv(mul(d, a.f739), 32);
    if (a.f724 & 0x10000000) d = jdiv(mul(d, a.f761[42]), 100);
    if ((a.f724 & 0x2000000) == 0) d = s32(d + static_cast<long long>(rand(spread)));
    if ((a.f722 & 0x4000) == 0) {
        d = jdiv(mul(std::max(0, s32(d - static_cast<long long>(df))), t.f740), 32);
        if (!neg || t.f741 > 100) d = jdiv(mul(d, t.f741), 100);
        if (t.f687 == 0) {
            const int v = stat(t, -1, 7);
            d = jdiv(mul(d, std::max(0, 256 - v)), 256);
        }
        if (t.f724 & 0x10000000) d = jdiv(mul(d, t.f761[43]), 100);
    }
    if (a.f724 & 1024) d = jdiv(mul(d, 150), 100);
    d = jdiv(mul(jdiv(mul(d, e), 16), rp), 16);
    d = revision(a, d, true);
    int penalty = -1;                                     // -1 = undecided (IsAtkRangeBack)
    if (a.f687 == 0) {
        if (a.f748 == -1) {
            int n = 0;
            for (int h = 0; h < 2; ++h)
                if (a.f746[std::size_t(h)] > 0 && a.f747[std::size_t(h)] > 0 && (deref(item(a.f746[std::size_t(h)])).f269 & 32)) ++n;
            if ((a.f744 && n == 2) || (!a.f744 && n > 0)) penalty = 0;
        } else if (a.f750 != 0 && (deref(item(a.f750)).f269 & 32)) {
            penalty = 0;
        }
        if (penalty == -1 && (member(a).f206 & 16)) penalty = 0;
    }
    if (penalty == -1) penalty = (a.f723 & 8192) == 0 && (a.f722 & 33792) == 0 && !equip_flag(a, 8192) ? 1 : 0;
    if (penalty) {
        if (a.f716 == 1) d >>= 1;
        if (t.f716 == 1) d >>= 1;
    }
    if (t.f722 & 0x100000) d >>= 1;
    d = mul(d, power) >> 12;
    if (a.f721 & 32) d = 1;
    if (d <= 0) d = 0;
    return neg ? -d : d;
}

void Math::clamp_hp_delta(Actor& a) {                     // battle.clamp_hp_delta
    long long v = std::llabs(static_cast<long long>(a.f726));
    const int sign = a.f726 < 0 ? -1 : 1;
    if (flags & 0x10000) {
        if (v > 9999) v = 9999 + jdiv(v - 9999, 2);
        if (v > 99999) v = 99999;
    } else if (v > 9999) {
        v = 9999;
    }
    a.f726 = s32(v * sign);
}
void Math::add_hp(Actor* a, int v) {                      // battle.add_hp
    if (!a) return;
    a->f723 = s32(a->f723 | 17);
    if (v < 0) a->f723 = s32(a->f723 | 8);
    a->f726 = s32(a->f726 + static_cast<long long>(v));
    clamp_hp_delta(*a);
}
void Math::add_mp(Actor* a, int v) {                      // battle.add_mp (clamps the HP delta: original slip)
    if (!a) return;
    a->f723 = s32(a->f723 | 33);
    if (v < 0) a->f723 = s32(a->f723 | 8);
    a->f728 = s32(a->f728 + static_cast<long long>(v));
    if (a->f726 < -9999) a->f726 = -9999;
    if (a->f726 > 9999) a->f726 = 9999;
}

void Math::build_targets(Actor* a) {                      // battle.build_targets
    targets.clear();
    for (std::size_t i = 0; i < selected.size(); ++i) {
        Actor* x = selected[i];
        if (!x) throw JavaException("NullPointerException: selected target");
        targets.push_back((x->f723 & 4) ? cover[i] : x);
    }
    if ((flags & 512) == 0 && a)
        for (Actor* x : targets) {
            if (!x) throw JavaException("NullPointerException: cover target");
            x->f789 = a;
            x->f790 = a->f772;
            x->f791 = a->f779;
        }
}
int Math::live_targets() const {                          // battle.live_targets
    int n = 0;
    for (const Actor* x : selected)
        if (x && (x->f721 & 192) == 0 && (x->f722 & 3072) == 0) ++n;
    return n;
}
int Math::split_damage(int side_, int v, int n) {         // battle.split_damage
    if (n <= 1) return v;
    const int f = side_ == 0 ? 500 : 300 + jdiv(700, n);
    return jdiv(mul(v, f), 1000);
}

namespace {
bool evades(Actor& t) {                                   // battle._evades
    if (t.f722 & 2056) return true;
    if (t.f722 & 4) {
        t.f761[11] = s32(t.f761[11] - 1LL);
        if (t.f761[11] <= 0) t.f722 = s32(t.f722 & -5);
        return true;
    }
    return false;
}
void mark_hit(Actor& t, const Actor& a, int bit) {        // battle._mark_hit
    t.f758 = s32(t.f758 | bit);
    if (a.f687 == 0) t.f758 = s32(t.f758 | 128);
    else if (a.f687 == 1) t.f758 = s32(t.f758 | 256);
}
}  // namespace

bool Math::physical_hit(Actor& a, Actor& t) {             // battle.physical_hit
    if (((a.f724 & 8192) && t.f717 != 0) || ((a.f724 & 16384) && (t.f721 & 8192))) return false;
    if (a.f722 & 8192) return true;
    if ((t.f721 & 48) || (t.f721 & 0x2000000)) return true;
    int eva = t.f705;
    if (t.f721 & 4) eva = jdiv(eva, 2);
    int hit = jdiv(mul(s32(static_cast<long long>(a.f703) - eva + 148), 10000), 255);
    if (a.f721 & 4) hit >>= 1;
    return hit >= rand(10000);
}

void Math::normal_attack(Actor& a, bool heal) {           // battle.normal_attack
    build_targets(&a);
    const auto list = targets;
    for (Actor* tp : list) {
        Actor& t = *tp;
        if (evades(t)) { t.f723 = s32(t.f723 | 2); continue; }
        if (a.f722 & 1024) t.f758 = s32(t.f758 | 64);
        if (!physical_hit(a, t)) { t.f723 = s32(t.f723 | 2); continue; }
        mark_hit(t, a, 1);
        int dmg = phys_damage(a, t, 100);
        if ((heal || (a.f724 & 0x20040)) && (t.f710[1] & 128) == 0) dmg = s32(-static_cast<long long>(dmg));
        Actor* drainer = nullptr;
        Actor* recv = nullptr;
        int elem = a.f719 != 0 ? a.f719 : a.f709[0];
        if (a.f724 & 65664) elem |= 256;
        if ((elem & 256) == 0) {
            recv = &t;
        } else {
            if (t.f710[1] & 128) { drainer = &t; recv = &a; }
            else { drainer = &a; recv = &t; }
            if (a.f724 & 32) {
                const int v = std::min(iabs(dmg), std::max(0, s32(recv->f696 + static_cast<long long>(recv->f729))));
                dmg = dmg < 0 ? -v : v;
            }
        }
        if (recv->f722 & 0x1000000) dmg = 0;
        if ((a.f724 & 32) == 0) {
            int v;
            if (dmg < 0) v = std::max(0, iabs(dmg));
            else v = std::min(std::max(0, s32(recv->f694 + static_cast<long long>(recv->f727))), iabs(dmg));
            v = s32(static_cast<long long>(v) * (dmg < 0 ? -1 : 1));
            add_hp(drainer, v);
            add_hp(recv, s32(-static_cast<long long>(dmg)));
            if ((a.f723 & 0x8000000) == 0 && a.f684 != recv->f684 && a.f687 != recv->f687) {
                if (a.f687 == 0 && (a.f724 & 32768) && v != 0 && member(a).mods[3] > 0) {
                    const int k = member(a).mods[3];
                    v = s32(static_cast<long long>(std::min(recv->f694, iabs(jdiv(mul(dmg, k), 100)))) * (dmg < 0 ? -1 : 1));
                    if (&a != recv) add_hp(&a, v);
                    else if (&a != drainer) add_hp(&a, s32(-static_cast<long long>(v)));
                }
                if (recv->f687 == 0 && dmg > 0 && member(*recv).mods[4] > 0) {
                    const int k = member(*recv).mods[4];
                    add_mp(recv, std::max(1, jdiv(mul(dmg, k), 100)));
                }
            }
        } else {
            add_mp(drainer, dmg);
            add_mp(recv, s32(-static_cast<long long>(dmg)));
        }
        if ((t.f723 & 16) && (t.f721 & 3072)) t.f730 = s32(t.f730 | 3072);
        if ((a.f724 & 4096) && s32(t.f694 + static_cast<long long>(t.f726)) > 0 && (a.f722 & 0x40000000) == 0) {
            if ((t.f721 & 192) == 0 && (t.f722 & 3072) == 0 && t.f717 == 0 && (a.f711 & t.f713) == 0 &&
                (a.f711 & -257 & t.f721) == 0 && a.f712 > 0 && rand(99) < a.f712 &&
                (t.f687 == 1 || (t.f723 & 0x300000) == 0)) {
                t.f723 = s32(t.f723 | 129);
                int mask = a.f711;
                if (recv->f687 == 1) mask &= -8193;
                t.f732 = s32(t.f732 | mask);
                a.f725 = s32(a.f725 | mask);
            }
        }
        if (!a.f808)
            for (Actor* x : {recv, drainer})
                if (x) x->f723 = s32(static_cast<std::uint32_t>(x->f723) | 0x20000000u);
    }
}

int Math::magic_power(Actor& a, bool use_int) {          // battle.magic_power
    const int x = stat(a, 4, use_int ? 3 : 4);
    if (a.f687 == 0)
        return s32(jdiv(s32(static_cast<long long>(s32(static_cast<long long>(stat(a, 0, 0)) + x + x)) << 6), 9) + 64LL);
    return s32(static_cast<long long>(std::max(x, 1)) << 4);
}
int Math::mdef_reduce(Actor& t, int d, bool neg) {        // battle._mdef_reduce
    const int mdef = (t.f721 & 32) ? 0 : t.f706;
    d = jdiv(mul(d, 255 - std::min(255, mdef)), 255);
    if (!neg || t.f742 > 100) d = jdiv(mul(d, t.f742), 32);
    if (t.f687 == 0) {
        const int v = s32(static_cast<long long>(stat(t, 4, 3)) + stat(t, 4, 4));
        d = jdiv(mul(d, std::max(0, 512 - v)), 512);
    }
    return d;
}

void Math::spell_attack(Actor& a, bool use_int, bool heal, int power) {   // battle.spell_attack
    build_targets(&a);
    const auto list = targets;
    for (Actor* tp : list) {
        Actor& t = *tp;
        if (((a.f724 & 8192) && t.f717 != 0) || ((a.f724 & 16384) && (t.f721 & 8192)) || (t.f722 & 3072)) {
            t.f723 = s32(t.f723 | 2);
            continue;
        }
        mark_hit(t, a, 2);
        int d;
        if (a.f809) {
            d = s32(t.f694 - 1LL);
        } else {
            const int mp = magic_power(a, use_int);
            int e = element_point(t, a.f719);
            const bool neg = e < 0;
            e = iabs(e);
            const int rp = race_point(t, a.f720);
            int v = s32(static_cast<long long>(power) << 6);
            if ((a.f724 & 0x2000000) == 0) v = s32(v + static_cast<long long>(rand(std::max(128, jdiv(v, 20)))));
            v = asr(mul(jdiv(mul(jdiv(mul(v, e), 16), rp), 16), mp), 6);
            if (a.f687 != t.f687 && (a.f722 & 16384) == 0) v = mdef_reduce(t, v, neg);
            v = asr(revision(a, v, false), 6);
            if (v <= 0) v = 0;
            v = jdiv(mul(v, t.f743), 100);
            d = neg ? v : s32(-static_cast<long long>(v));
        }
        if ((heal || (a.f724 & 64)) && (t.f710[1] & 128) == 0) d = s32(-static_cast<long long>(d));
        Actor* drainer = nullptr;
        Actor* recv = &t;
        if (a.f719 & 256) {
            if (t.f710[1] & 128) { drainer = &t; recv = &a; }
            else drainer = &a;
        }
        add_hp(drainer, s32(-static_cast<long long>(d)));
        add_hp(recv, d);
        if (!a.f808)
            for (Actor* x : {recv, drainer})
                if (x) x->f723 = s32(static_cast<std::uint32_t>(x->f723) | 0x20000000u);
    }
}

bool Math::magic_hit(Actor& a, Actor& t, bool retry) {    // battle.magic_hit
    const auto& m = spell(a.f779);
    if ((a.f724 & 8192) && t.f717 != 0) return false;
    if ((a.f724 & 16384) && (t.f721 & 8192)) return false;
    if ((t.f722 & 3088) && (m.f164 & 128) == 0) return false;
    if ((t.f721 & 128) && !(m.f162 == 2 && (m.f163 & 128))) return false;
    if ((t.f721 & 64) && !(m.f162 == 2 && (m.f163 & 64))) return false;
    if (t.f717 != 0 && (m.f158 & 8) == 0) return false;
    if ((m.f164 & 8) && (t.f721 & 8192)) return false;
    if (m.f159[9] == 5) return true;
    if ((m.f164 & 4) || (a.f722 & 8192) || a.f687 == t.f687) return true;
    if (!retry && (t.f722 & 32) && (m.f164 & 1)) return true;
    int x = stat(a, 0, 0);
    if (m.f159[3] == 1) x = stat(a, 4, 3);
    else if (m.f159[3] == 2) x = stat(a, 4, 4);
    int meva = t.f707;
    if (t.f721 & 4) meva >>= 1;
    const int d = s32(static_cast<long long>(m.f155) - meva);
    return s32(static_cast<long long>(mul(d, 100)) + jdiv(mul(d, x), 2)) >= rand(9999);
}

void Math::select_hand(Actor* a, int hand) {              // battle.select_hand
    if (!a) return;
    int h = hand;
    a->f724 = s32(a->f724 & -196609);
    a->f748 = hand;
    if (hand == -1) {
        h = 0;
        const int other = ((a->f745 + 1) & 1) ? 0 : 1;
        if (a->f747[std::size_t(other)] != 0) h = 1;
    }
    a->f749 = ((a->f745 + h) & 1) ? 0 : 1;
    if (a->f721 & 48) {
        a->f750 = 0;
    } else {
        const int k = a->f749;
        a->f750 = a->f747[std::size_t(k)] != 0 ? a->f746[std::size_t(k)] : 0;
        if (a->f750 != 0 && (a->f724 & 32768)) {
            const auto& it = deref(item(a->f750));
            if (it.f269 & 2048) a->f724 = s32(a->f724 | 131072);
            if (it.f269 & 4096) a->f724 = s32(a->f724 | 65536);
        }
    }
    const int k = a->f749;
    if (a->f687 == 0) {
        const auto& m = member(*a);
        if (hand == -1 || (k != 0 && k != 1)) {
            a->f701 = m.totals[7]; a->f703 = m.totals[8];
            a->f711 = m.f223; a->f712 = 0;
            a->f709[0] = m.f221[0]; a->f710[0] = m.f222[0];
            return;
        }
        a->f701 = m.f213[std::size_t(k)]; a->f703 = m.f214[std::size_t(k)];
        a->f711 = m.f217[std::size_t(k)]; a->f712 = m.f218[std::size_t(k)];
        a->f709[0] = m.f215[std::size_t(k)]; a->f710[0] = m.f216[std::size_t(k)];
    }
}

int Math::ability_damage(Actor& a, Actor& t) {            // battle.ability_damage
    const auto& m = spell(a.f779);
    if (a.f809) return s32(-(static_cast<long long>(t.f694) - 1));
    const int f164 = m.f164;
    if (f164 & 1024) a.f722 = s32(a.f722 | 32768);
    if (f164 & 16) a.f722 = s32(a.f722 | 16384);
    if (f164 & 32) a.f724 = s32(a.f724 | 33554432);
    int e = element_point(t, m.f161);
    const bool neg = e < 0;
    e = iabs(e);
    const Actor& src = m.f159[2] == 2 ? t : a;
    const int kind = m.f159[3], p = m.f159[4], q = m.f159[5];
    int v = 0;
    switch (kind) {
    case 1: case 2: v = p; if (q > 0) v = mul(v, q); break;
    case 3: v = jdiv(mul(src.f693, p), 100); break;
    case 4: v = jdiv(mul(src.f694, p), 100); break;
    case 5: v = jdiv(mul(s32(static_cast<long long>(src.f693) - src.f694), p), 100); break;
    case 6: v = mul(p, q); break;
    case 7: v = s32(static_cast<long long>(rand(std::max(p, 0))) + q); break;
    case 8:
        select_hand(&a, a.f748);
        v = iabs(phys_damage(a, t, p));
        if (q > 0) v = jdiv(mul(v, q), 100);
        break;
    default: break;
    }
    int pw = 64;
    if (kind == 1 || kind == 2) {
        if (a.f778 == 2) pw = s32(static_cast<long long>(std::max(1, deref(item(a.f780)).f264)) << 4);
        else pw = magic_power(a, kind == 1);
    }
    v = s32(static_cast<long long>(v) << 6);
    if (kind != 8 && (f164 & 32) == 0 && (a.f724 & 33554432) == 0) v = s32(v + static_cast<long long>(rand(std::max(128, jdiv(v, 20)))));
    int d = asr(mul(jdiv(mul(v, e), 16), pw), 6);
    if (a.f687 != t.f687 && (f164 & 16) == 0 && (a.f722 & 16384) == 0 && kind != 6 && kind != 8 && m.f159[1] != 3)
        d = mdef_reduce(t, d, neg);
    if (m.f150 != 0 && (kind == 1 || kind == 2) && a.f778 != 2) {
        d = revision(a, d, false);
        if (m.f150 == 1 || m.f150 == 2) d = mod_up(a, d, 24);
    }
    if (kind != 8 && a.f687 != t.f687 && (t.f722 & 0x100000)) d >>= 1;
    d >>= 6;
    if ((f164 & 256) == 0) {
        const int n = live_targets();
        if (n > 0) d = split_damage(t.f687, d, n);
    }
    if (d < 0) d = 0;
    d = jdiv(mul(d, t.f743), 100);
    return neg ? d : s32(-static_cast<long long>(d));
}

bool Math::add_status(int mask, Actor& t, bool force) {   // battle.add_status
    if (force) {
        t.f732 = s32(t.f732 | mask);
        t.f723 = s32(t.f723 | 129);
        return true;
    }
    if (t.f722 & 65536) { t.f723 = s32(t.f723 | 2); return false; }
    if (t.f687 == 1) mask &= -8193;
    mask &= ~t.f713;
    if (mask) {
        t.f732 = s32(t.f732 | mask);
        t.f723 = s32(t.f723 | 129);
        return true;
    }
    t.f723 = s32(t.f723 | 2);
    return false;
}
void Math::dispel(Actor& t) {                             // battle.dispel
    t.f721 = s32(t.f721 & -513);
    t.f722 = s32(t.f722 & -189);
    for (int k : {6, 7, 8, 9, 11, 12, 13, 14, 1, 2, 3, 4}) t.f761[std::size_t(k)] = 0;
    t.f737 = 16; t.f739 = 32; t.f740 = 32; t.f742 = 32;
}

void Math::rebuild_side_mods() {                          // battle.rebuild_side_mods
    for (int i = 0; i < 12; ++i) { side[std::size_t(i)] = 0; side2[std::size_t(i)] = 0; }
    for (Actor* x : actors) {
        if (!x || !x->f683 || !(x->f722 & 0x200000)) continue;
        const auto& m = spell(x->f792);
        const int mask = m.f159[6], p = m.f159[4], q = m.f159[5], neg = m.f159[1], whose = m.f159[2];
        for (int k = 0; k < 6; ++k) {
            if (!(mask & (1 << k))) continue;
            int sd = x->f687;
            if (whose == 2) sd = (sd + 1) & 1;
            const int idx = k + sd * 6;
            auto& arr = (m.f164 & 2048) ? side2 : side;
            const int v = (q > 0 && (k == 1 || k == 2)) ? q : p;
            if (v > iabs(arr[std::size_t(idx)])) arr[std::size_t(idx)] = neg == 1 ? s32(-static_cast<long long>(v)) : v;
        }
    }
    for (int i = 0; i < 12; ++i) side[std::size_t(i)] = s32(side[std::size_t(i)] + static_cast<long long>(side2[std::size_t(i)]));
    if (side[1] == 0 && side[7] == 0) side[12] = jdiv(s32(static_cast<long long>(speed) << 4), 4);
    if (side[2] == 0 && side[8] == 0) side[13] = jdiv(s32(static_cast<long long>(speed) << 4), 4);
}

void Math::hp_effect(Actor& a, Actor& t, const mdata::Magic& m) {   // battle._hp_effect
    int d = ability_damage(a, t);
    Actor* drainer = nullptr;
    Actor* recv = &t;
    if (m.f164 & 2) {
        if (t.f710[1] & 128) { drainer = &t; recv = &a; }
        else drainer = &a;
        if (d < 0) d = std::max(d, s32(-static_cast<long long>(std::max(0, s32(recv->f694 + static_cast<long long>(recv->f727))))));
    }
    int r1 = 0, r2 = 0;
    const int mode = m.f159[1];
    if (mode == 1) { r1 = r2 = 25; }
    else if (mode == 2) { std::swap(recv, drainer); r1 = r2 = 25; }
    else if (mode == 3) {
        d = std::max(iabs(d), 1);
        if (d < recv->f694) {
            recv->f810 = true;
            recv->f811 = d;
            d = s32(-(static_cast<long long>(recv->f694) - d));
        } else {
            d = 0;
        }
        r1 = r2 = 536870937;
    } else if (mode == 4) {
        if (!drainer) drainer = &a;
        a.f723 = s32(a.f723 | 2049);
        t.f723 = s32(t.f723 | 25);
    }
    if (recv) {
        recv->f726 = s32(recv->f726 + static_cast<long long>(d));
        recv->f723 = s32(recv->f723 | r1);
        clamp_hp_delta(*recv);
    }
    if (drainer) {
        if ((m.f164 & 2) || ((drainer->f710[1] & 128) == 0 && mode != 4)) drainer->f726 = s32(drainer->f726 - static_cast<long long>(d));
        else drainer->f726 = s32(drainer->f726 + static_cast<long long>(d));
        drainer->f723 = s32(drainer->f723 | r2);
        clamp_hp_delta(*drainer);
    }
    if (!a.f808)
        for (Actor* x : {recv, drainer})
            if (x) x->f723 = s32(static_cast<std::uint32_t>(x->f723) | 0x20000000u);
}

void Math::mp_effect(Actor& a, Actor& t, const mdata::Magic& m) {   // battle._mp_effect
    int d = ability_damage(a, t);
    Actor* drainer = nullptr;
    Actor* recv = &t;
    if (m.f164 & 2) {
        if (t.f710[1] & 128) { drainer = &t; recv = &a; }
        else drainer = &a;
        if (d < 0) d = std::max(d, s32(-static_cast<long long>(std::max(0, s32(recv->f696 + static_cast<long long>(recv->f729))))));
    }
    int r1 = 0, r2 = 0;
    const int mode = m.f159[1];
    auto clamp999 = [](Actor& x) { x.f726 = std::min(999, std::max(-999, x.f726)); };
    if (mode == 1) { r1 = r2 = 41; }
    else if (mode == 2) { std::swap(recv, drainer); r1 = r2 = 41; }
    else if (mode == 3) {
        d = std::max(iabs(d), 1);
        d = d < recv->f696 ? s32(-(static_cast<long long>(recv->f696) - d)) : 0;
        r1 = r2 = 536870953;
    } else if (mode == 4) {
        if (!drainer) drainer = &a;
        a.f723 = s32(a.f723 | 1);
        t.f723 = s32(t.f723 | 41);
    }
    if (recv) {
        recv->f728 = s32(recv->f728 + static_cast<long long>(d));
        recv->f723 = s32(recv->f723 | r1);
        clamp999(*recv);
    }
    if (drainer) {
        if (((m.f164 & 2) || (drainer->f710[1] & 128) == 0) && mode != 4) drainer->f728 = s32(drainer->f728 - static_cast<long long>(d));
        else drainer->f728 = s32(drainer->f728 + static_cast<long long>(d));
        drainer->f723 = s32(drainer->f723 | r2);
        clamp999(*drainer);
    }
    if (!a.f808)
        for (Actor* x : {recv, drainer})
            if (x) x->f723 = s32(static_cast<std::uint32_t>(x->f723) | 0x20000000u);
}

bool Math::timed_status(Actor& t, int k, int time, int n) {   // battle.timed_status
    if (t.f714 & (1 << k)) return false;
    int d = time;
    if (n >= 2) d = jdiv(time, 2);
    if (k == 0) {
        if (t.f687 == 1 || (t.f713 & 8192)) return false;
    } else if (k == 16) {
        if (time < rand(100)) return false;
        t.f723 = s32(t.f723 | 0x40000000);
    } else if (k == 17) {
        d = time;
    }
    t.f734 = s32(t.f734 | (1 << k));
    t.f735[std::size_t(k)] = d;
    return true;
}

void Math::magic_damage(Actor& a, Actor& t) {             // battle.magic_damage
    const auto& m = spell(a.f779);
    if (m.f164 & 64) flags = s32(flags | 65536);
    if (a.f778 == 1 && (m.f164 & 512) && (t.f724 & 1048576)) {
        t.f728 = m.f154;
        t.f723 = s32((t.f723 | 41) & -2049);
        if (!t.has_sprite) throw JavaException("NullPointerException: b.field_816");
        t.f724 = s32(t.f724 | 1048576);
        return;
    }
    t.f758 = s32(t.f758 | 2);
    if (m.f150 == 3) t.f758 = s32(t.f758 | 4);
    if (a.f687 == 0) t.f758 = s32(t.f758 | 128);
    else if (a.f687 == 1) t.f758 = s32(t.f758 | 256);
    if (m.f170 & 1024) t.f723 = s32(t.f723 | 512);
    t.f759 = m.f161;
    const int sp = m.f159[9];
    if (sp == 1) { t.f726 = 9999; t.f723 = s32(t.f723 | 25); }
    else if (sp == 2) { t.f728 = 999; t.f723 = s32(t.f723 | 41); }
    else if (sp == 3) { t.f726 = 9999; t.f728 = 999; t.f723 = s32(t.f723 | 57); }
    else if (sp == 4) { dispel(t); t.f723 = s32(t.f723 | 257); }
    switch (m.f159[0]) {
    case 1: hp_effect(a, t, m); break;
    case 2: mp_effect(a, t, m); break;
    case 3:
        a.f792 = a.f779;
        a.f722 = s32(a.f722 | 2097152);
        a.f723 = s32(a.f723 | 2048);
        rebuild_side_mods();
        break;
    case 4: t.f736 = a.f779; break;
    case 5: field_magic = a.f779; flags = s32(flags | 2); break;
    default: break;
    }
    const int mode = m.f162;
    if (mode == 1) {
        add_status(m.f163, t, sp == 5);
    } else if (mode == 2) {
        t.f730 = s32(t.f730 | m.f163);
        t.f723 = s32(t.f723 | 65);
    } else if (mode == 3) {
        std::vector<int> bits;
        for (int b = 0; b < 16; ++b) if (m.f163 & (1 << b)) bits.push_back(b);
        if (!bits.empty()) {
            const int pick = rand(int(bits.size()));
            add_status(m.f163 & (1 << bits[std::size_t(pick)]), t, sp == 5);
        }
    }
    int n = 1;
    if ((m.f164 & 256) == 0) n = live_targets();
    for (int k = 0; k < 18; ++k) {
        if (!(m.f159[7] & (1 << k))) continue;
        if (timed_status(t, k, m.f159[8], n)) t.f723 = s32((t.f723 | 257) & -3);
        else t.f723 = s32(t.f723 | 2);
    }
}

void Math::magic_attack(Actor& a) {                       // battle.magic_attack
    build_targets(&a);
    const auto list = selected;
    for (Actor* t : list) {
        if (!t) throw JavaException("NullPointerException: selected target");
        if (magic_hit(a, *t, false)) {
            t->f723 = s32(t->f723 | 1);
            magic_damage(a, *t);
        } else {
            t->f723 = s32(t->f723 | 2);
        }
    }
}

int* actor_int(Actor& a, int n) {
    switch (n) {
#define F(x) case x: return &a.f##x;
    F(684) F(686) F(687) F(688) F(689) F(690) F(691) F(692) F(693) F(694) F(695) F(696) F(697) F(698) F(699) F(700)
    F(701) F(702) F(703) F(704) F(705) F(706) F(707) F(708) F(711) F(712) F(713) F(714) F(715) F(716) F(717) F(718)
    F(719) F(720) F(721) F(722) F(723) F(724) F(725) F(726) F(727) F(728) F(729) F(730) F(731) F(732) F(733) F(734)
    F(736) F(737) F(738) F(739) F(740) F(741) F(742) F(743) F(745) F(748) F(749) F(750) F(753) F(754) F(755) F(756)
    F(757) F(758) F(759) F(760) F(766) F(768) F(769) F(770) F(771) F(772) F(773) F(774) F(778) F(779) F(780) F(781)
    F(782) F(786) F(790) F(791) F(792) F(797) F(811) F(812) F(813) F(814) F(815)
#undef F
    default: return nullptr;
    }
}
bool* actor_bool(Actor& a, int n) {
    switch (n) {
#define F(x) case x: return &a.f##x;
    F(683) F(744) F(793) F(794) F(795) F(800) F(801) F(802) F(803) F(804) F(805) F(806) F(807) F(808) F(809) F(810)
#undef F
    default: return nullptr;
    }
}
}  // namespace trainman::mbattle
