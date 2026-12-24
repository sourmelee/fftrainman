// Party state and progression. Routines cite the decompile method and, where it applies,
// the FFOracle jar-verified model (ffd/mobile/progression.py) they follow.
#include "trainman/mobile_party.hpp"
#include <algorithm>

namespace trainman::mparty {
namespace {
using doja::assets::fail;
// Java int semantics: wrapping arithmetic, truncating division.
int s32(long long v) { return std::int32_t(std::uint32_t(v)); }
int s8(int v) { return std::int8_t(std::uint8_t(v)); }
int s16(int v) { return std::int16_t(std::uint16_t(v)); }
int jdiv(long long a, long long b) { return s32(a / b); }
template <std::size_t N> bool bit(const std::array<std::uint8_t, N>& a, int i) {
    return i >= 0 && std::size_t(i / 8) < N && (a[std::size_t(i / 8)] >> (i % 8) & 1) != 0;
}

struct Reader {                      // method_1028 .. method_1034 over chara_set.dat
    const doja::Bytes& d;
    std::size_t p;
    void need(std::size_t n) const { if (p > d.size() || d.size() - p < n) fail("truncated_chara_set"); }
    int s8() { need(1); return std::int8_t(d[p++]); }
    int u8() { need(1); return d[p++]; }
    int s16() { need(2); const int v = std::int16_t(std::uint16_t(d[p] << 8 | d[p + 1])); p += 2; return v; }
    std::string pstr() {
        need(1);
        const std::size_t n = d[p];
        need(1 + n);
        auto s = doja::assets::cp932_to_utf8(d.data() + p + 1, n);
        p += 1 + n;
        return s;
    }
};
std::size_t be32_offset(const doja::Bytes& d, std::size_t at) {     // method_1037
    if (at + 4 > d.size()) fail("truncated_chara_set");
    const std::int32_t v = std::int32_t(std::uint32_t(d[at]) << 24 | std::uint32_t(d[at + 1]) << 16 | std::uint32_t(d[at + 2]) << 8 | d[at + 3]);
    if (v < 0 || std::size_t(v) > d.size()) fail("invalid_chara_set_offset");
    return std::size_t(v);
}
}  // namespace

int GameState::slot_of(int member) const {                          // class_10.method_290
    if (member == -1) return -1;
    for (int k = 0; k < 5; ++k) if (slots[std::size_t(side)][std::size_t(k)] == member) return k;
    return -1;
}
int GameState::free_slot() const {                                   // class_10.method_291
    for (int k = 0; k < 5; ++k) if (slots[std::size_t(side)][std::size_t(k)] == -1) return k;
    return -1;
}
int GameState::leader_slot() const {                                 // method_928(0, 1)
    int s = 0;
    for (int k = 0; k < 5 && member_at(s) == -1; ++k) s = (s + 1) % 5;
    return s;
}

int Progression::level_row(int level, int k) const {
    if (level < 0 || std::size_t(level) >= t_.levels.size()) return 0;
    const auto& r = t_.levels[std::size_t(level)];
    return k == 0 ? r.hp : k == 1 ? r.mp : k == 2 ? r.stat : r.exp;
}
int Progression::level_for_exp(int exp) const {                      // progression.level_for_exp
    int lv = 1;
    while (lv < 99 && exp >= level_row(lv, 3)) ++lv;
    return lv - 1;
}
bool Progression::job_unlocked(int job) const {
    return job >= 0 && job < 20 && (g_.unlocked_jobs[std::size_t(job / 8)] >> (job % 8) & 1) != 0;
}
void Progression::unlock_job(int job) {
    if (job >= 0 && job < 20) g_.unlocked_jobs[std::size_t(job / 8)] |= std::uint8_t(1 << job % 8);
}
bool Progression::magic_learned(const MemberStatus& m, int id) const {   // progression.magic_learned
    if (id < 256 && bit(g_.side_magic[std::size_t(g_.item_side)], id)) return true;
    if (id >= 0 && id < 256) {
        if (bit(m.magic_bits, id)) return true;
        if (std::size_t(id) < t_.magic.size()) {
            const auto& rec = t_.magic[std::size_t(id)];
            if (rec.f150 > 0 && rec.f150 <= 13) {
                const auto& tree = t_.magic_tree;
                auto at = [&](std::size_t p) { return p + 2 <= tree.size() ? int(std::int16_t(std::uint16_t(tree[p] << 8 | tree[p + 1]))) : 0; };
                const int n = at(0);
                std::size_t p = 2;
                for (int i = 0; i < n; ++i, p += 4)
                    if (id == at(p) && magic_learned(m, at(p + 2))) return true;
            }
        }
    }
    return false;
}
bool Progression::ability_learned(const MemberStatus& m, int id) const {   // progression.ability_learned
    if (id < 0 || id >= 128) return false;
    return bit(g_.side_abilities[std::size_t(g_.item_side)], id) || bit(m.ability_bits, id);
}
void Progression::learn_magic(MemberStatus& m, int id) {            // method_1001
    if (id >= 0 && id < 256) m.magic_bits[std::size_t(id / 8)] |= std::uint8_t(1 << id % 8);
}
void Progression::learn_ability(MemberStatus& m, int id) {          // method_1009
    if (id >= 0 && id < 128) m.ability_bits[std::size_t(id / 8)] |= std::uint8_t(1 << id % 8);
}

void Progression::modifier(MemberStatus& m, int kind, int value) {
    if (kind < 0 || kind >= int(m.mods.size())) fail("modifier_kind_out_of_range");
    auto& f = m.mods[std::size_t(kind)];
    f = kind == 26 || kind == 27 ? std::max(f, value) : s32(static_cast<long long>(f) + value);
}

void Progression::add_ability(MemberStatus& m, int id) {            // progression.add_ability
    if (id <= 0) return;
    if (std::size_t(id) >= t_.abilities.size()) fail("ability_out_of_range");
    const auto& ab = t_.abilities[std::size_t(id)];
    bool replaced = false, present = false;
    if (ab.f42 != 0) {
        for (int k = 0; k < m.f233; ++k) {
            auto& slot = m.f234[std::size_t(k)];
            if (id == slot) { present = true; break; }
            const auto& other = t_.abilities.at(std::size_t(slot));
            if (ab.f42 == other.f42) {
                replaced = true;
                if (ab.f43 > other.f43) slot = id;
                break;
            }
            if (ab.f40 == other.f40 && ab.f41 > other.f41) { replaced = true; slot = id; }
        }
    }
    if (present) return;
    if (!replaced && m.f233 < 128) {
        m.f234[std::size_t(m.f233)] = id;
        ++m.f233;
        replaced = true;
    }
    if (!replaced) return;
    m.f205 |= ab.f44;
    m.f204 |= ab.f45;
    m.f206 |= ab.f46;
    m.f207 |= ab.f47;
    for (int k = 0; k < 2; ++k)
        if (ab.f48[std::size_t(k)] > 0) modifier(m, ab.f48[std::size_t(k)], ab.f49[std::size_t(k)]);
    if (ab.f42 > 0) {
        const auto& cmd = t_.commands.at(std::size_t(ab.f42));
        for (int c = 0; c < 20; ++c)
            if (cmd.f510 >> c & 1) m.f227[std::size_t(c)] |= ab.f43;
        for (std::size_t a2 = 3; a2 < t_.abilities.size(); ++a2) {
            if (!ability_learned(m, int(a2)) || int(a2) == id) continue;
            const auto& o = t_.abilities[a2];
            if ((o.f47 & 4) == 0 && ab.f42 == o.f42 && ab.f36 == o.f36) {
                const auto& cmd2 = t_.commands.at(std::size_t(o.f42));
                for (int c = 0; c < 20; ++c)
                    if (cmd2.f510 >> c & 1) m.f227[std::size_t(c)] |= o.f43;
            }
        }
    }
}

void Progression::reset_markers(MemberStatus& m) {                  // method_1148
    m.f237 = -1;
    m.f238.fill(-1);
    m.f239.fill(-1);
    m.f240.fill(-1);
}

void Progression::innate_slots(MemberStatus& m, bool clear_selection) {   // progression.innate_slots
    const auto& jr = t_.jobs.at(std::size_t(m.job));
    m.f229 = 0;
    for (int k = 0; k < 6; ++k) {
        m.f230[std::size_t(k)] = 0;
        if (clear_selection) m.f232[std::size_t(k)] = 0;
    }
    for (int k = 0; k < 6; ++k)
        if (jr.f250[std::size_t(k)] > 0) m.f230[std::size_t(m.f229++)] = jr.f250[std::size_t(k)];
    for (std::size_t a = 0; a < t_.abilities.size(); ++a) {
        if (!ability_learned(m, int(a)) || !(t_.abilities[a].f47 & 4)) continue;
        for (int k = 0; k < m.f229; ++k) {
            const auto& cur = t_.abilities.at(std::size_t(m.f230[std::size_t(k)]));
            if (t_.abilities[a].f40 == cur.f40 && t_.abilities[a].f41 > cur.f41) m.f230[std::size_t(k)] = int(a);
        }
    }
    reset_markers(m);
}

void Progression::job_status(MemberStatus& m, bool reset_abilities) {   // progression.job_status
    const int lv = level_for_exp(m.exp);
    m.level = lv;
    const auto& jr = t_.jobs.at(std::size_t(m.job));
    const int jl = jr.f255 & 1 ? m.job_level[std::size_t(m.job)] : 0;
    m.f231 = jr.f249;
    for (int k = 0; k < jl; ++k)
        if (jr.f252[std::size_t(k)] == 3 && jr.f253[std::size_t(k)] == 1 && m.f231 < 6) ++m.f231;
    if (reset_abilities) innate_slots(m, true);
    const int hp = level_row(lv, 0), mp = level_row(lv, 1), st = level_row(lv, 2);
    std::array<int, 7> f211{}, f210{};
    for (int k = 0; k < 7; ++k) {
        const long long base = static_cast<long long>(k == 0 ? hp : k == 1 ? mp : st) << 8;
        f211[std::size_t(k)] = std::max(1, jdiv(s32(base * jr.f248[std::size_t(k)]), 100));
        f210[std::size_t(k)] = f211[std::size_t(k)];
    }
    for (int k = 0; k < 7; ++k) {
        auto& a = f211[std::size_t(k)];
        a = s32(static_cast<long long>(a) + jdiv(s32(static_cast<long long>(a) * jl), 100) + (static_cast<long long>(m.flat[std::size_t(k)]) << 8));
        f210[std::size_t(k)] = s32(static_cast<long long>(f210[std::size_t(k)]) + (static_cast<long long>(m.flat[std::size_t(k)]) << 8));
    }
    f211[0] = s32(f211[0] + (static_cast<long long>(m.hp_bonus) << 8));
    f210[0] = s32(f210[0] + (static_cast<long long>(m.hp_bonus) << 8));
    f211[1] = s32(f211[1] + (static_cast<long long>(m.mp_bonus) << 8));
    f210[1] = s32(f210[1] + (static_cast<long long>(m.mp_bonus) << 8));
    for (int k = 0; k < 7; ++k) {
        const int cap = k == 0 ? 9999 : k == 1 ? 999 : 99;
        f211[std::size_t(k)] = std::max(1, std::min(f211[std::size_t(k)] >> 8, cap));
        f210[std::size_t(k)] = std::max(1, std::min(f210[std::size_t(k)] >> 8, cap));
    }
    m.f211 = f211;
    m.f210 = f210;
    if (reset_abilities) {
        for (int j = 0; j < 20; ++j) {
            if (std::size_t(j) >= t_.jobs.size() || !job_unlocked(j) || !(t_.jobs[std::size_t(j)].f255 & 1)) continue;
            const auto& jj = t_.jobs[std::size_t(j)];
            for (int k = 0; k < m.job_level[std::size_t(j)]; ++k) {
                const int v = jj.f253[std::size_t(k)], kind = jj.f252[std::size_t(k)];
                if (kind == 1 && !ability_learned(m, v) && v < 128) learn_ability(m, v);
                else if (kind == 2 && !magic_learned(m, v) && v < 256) learn_magic(m, v);
            }
        }
    }
    equip_status(m);
}

void Progression::equip_status(MemberStatus& m) {                   // progression.equip_status
    const int lvl1 = m.level + 1;
    bool unarmed = true;
    int hands_active = 0;
    const auto& jr = t_.jobs.at(std::size_t(m.job));
    m.f205 = jr.f246;
    m.f204 = m.f206 = m.f207 = 0;
    m.mods.fill(0);
    m.f233 = 0;
    m.f234.fill(0);
    m.f227.fill(0);
    add_ability(m, 1);
    for (int k = 0; k < m.f229; ++k) add_ability(m, m.f230[std::size_t(k)]);
    for (int k = 0; k < m.f231; ++k) add_ability(m, m.f232[std::size_t(k)]);
    for (int s = 0; s < 5; ++s)
        if (m.equip[std::size_t(s)] != 0) add_ability(m, t_.items.at(std::size_t(m.equip[std::size_t(s)])).f261);
    for (std::size_t a = 0; a < t_.abilities.size(); ++a) {
        const auto& ab = t_.abilities[a];
        if (!(ab.f47 & 1) || ab.f42 <= 0) continue;
        const auto& cmd = t_.commands.at(std::size_t(ab.f42));
        for (std::size_t mg = 0; mg < t_.magic.size(); ++mg)
            if (magic_learned(m, int(mg)) && (cmd.f510 >> t_.magic[mg].f150 & 1)) { add_ability(m, int(a)); break; }
    }
    add_ability(m, 2);
    m.f236.fill(0);
    m.f235 = 0;
    for (int k = 0; k < m.f233; ++k) {
        const auto& ab = t_.abilities.at(std::size_t(m.f234[std::size_t(k)]));
        if (ab.f42 > 0 && m.f235 < 64) m.f236[std::size_t(m.f235++)] = ab.f42;
    }
    auto& f211 = m.f211;
    if (m.f206 & 8)                                              // Recollect: Memory pool
        for (int k = 0; k < 5; ++k) f211[std::size_t(2 + k)] = std::min(99, g_.memory_pool[std::size_t(k)]);
    std::array<int, 13> f212{};
    for (int k = 0; k < 7; ++k) f212[std::size_t(k)] = f211[std::size_t(k)];
    const std::array<int, 7> snap{f212[0], f212[1], f212[2], f212[3], f212[4], f212[5], f212[6]};
    for (int k = 0; k < m.f233; ++k) {
        const auto& ab = t_.abilities.at(std::size_t(m.f234[std::size_t(k)]));
        for (int st = 0; st < 8; ++st) {
            if (!(ab.f37 >> st & 1)) continue;
            f212[std::size_t(st)] = s32(static_cast<long long>(f212[std::size_t(st)]) + ab.f38);
            if (ab.f39 != 0 && st >= 7) fail("ability_percent_bonus_on_stat_7");   // the jar throws
            const long long base = st < 7 ? snap[std::size_t(st)] : 0;
            if (ab.f39 > 0) f212[std::size_t(st)] = s32(f212[std::size_t(st)] + std::max(1, jdiv(s32(base * ab.f39), 100)));
            else if (ab.f39 != 0) f212[std::size_t(st)] = s32(f212[std::size_t(st)] + jdiv(s32(base * ab.f39), 100));
        }
    }
    f212[7] = 0;
    std::array<int, 2> f213{}, f214{}, f215{}, f216{}, f217{}, f219{}, f220{};
    std::array<int, 2> f218 = m.f218;
    f212[9] = f212[10] = f212[11] = f212[12] = 0;
    m.f223 = 0;
    std::array<int, 5> f221{};
    std::array<int, 3> f222{};
    m.f224 = m.f204;
    m.f225 = 0;
    const auto& eq = m.equip;
    for (int s = 0; s < 5; ++s) {
        const int iid = eq[std::size_t(s)];
        if (iid == 0) continue;
        const auto& it = t_.items.at(std::size_t(iid));
        const int t = it.f258;
        if (t == 0 || t == 24 || t == 25) {
        } else if (t >= 16 && t <= 23) {                         // armour
            f212[9] = s32(static_cast<long long>(f212[9]) + it.f275[0]);
            f212[11] = s32(static_cast<long long>(f212[11]) + it.f275[2]);
            f212[10] = s32(static_cast<long long>(f212[10]) + it.f275[1]);
            f212[12] = s32(static_cast<long long>(f212[12]) + it.f275[3]);
            for (int e = 1; e < 5; ++e) f221[std::size_t(e)] |= it.f270[std::size_t(e)];
            f222[2] |= it.f273;
            m.f224 |= it.f271;
        } else {                                                 // weapons and anything else
            if (s < 2) {
                f213[std::size_t(s)] = s32(static_cast<long long>(f213[std::size_t(s)]) + it.f275[0]);
                f214[std::size_t(s)] = s32(static_cast<long long>(f214[std::size_t(s)]) + it.f275[1]);
                f215[std::size_t(s)] |= it.f270[0];
                f216[std::size_t(s)] |= it.f273;
                f217[std::size_t(s)] |= it.f271;
                f218[std::size_t(s)] = it.f272;
                f219[std::size_t(s)] = iid;
            }
            unarmed = false;
        }
        if (s < 2) f220[std::size_t(s)] = t;
        for (int k = 0; k < 5; ++k) {
            auto& v = f212[std::size_t(k + 2)];
            v = std::max(1, s32(static_cast<long long>(v) + it.f275[std::size_t(k + 4)]));
            v = std::min(99, v);                                 // per item (jar build)
        }
        m.f225 |= it.f274;
        if (it.f275[9] > 0) modifier(m, it.f275[9], it.f275[10]);
    }
    int hit_sum = 0;
    for (int h = 0; h < 2; ++h) {
        bool active = false;
        const int this_id = h == 0 ? eq[0] : eq[1];
        const int other_id = h == 0 ? eq[1] : eq[0];
        auto& atk = f213[std::size_t(h)];
        auto& hit = f214[std::size_t(h)];
        if (f220[std::size_t(h)] > 0 && f220[std::size_t(h)] <= 15) {
            atk = s32(static_cast<long long>(atk) + jdiv(lvl1 + f212[2], 8) + 2);
            hit = s32(static_cast<long long>(hit) + jdiv(lvl1 + f212[3], 16));
            if ((m.f206 & 4) && other_id != 0 && t_.items.at(std::size_t(other_id)).f258 > 0 &&
                t_.items.at(std::size_t(other_id)).f258 < 16 && (t_.items.at(std::size_t(this_id)).f269 & 4) &&
                (t_.items.at(std::size_t(other_id)).f269 & 4))
                atk = jdiv(s32(static_cast<long long>(atk) * 3), 4);
            if ((m.f206 & 2) && other_id == 0 && (t_.items.at(std::size_t(this_id)).f269 & 2))
                atk = jdiv(s32(static_cast<long long>(atk) * 3), 2);
            active = true;
        } else {
            if (!unarmed) f219[std::size_t(h)] = -1;
            if (f219[std::size_t(h)] >= 0 && h == m.hand) {
                atk = jdiv(lvl1 + f212[2], 8) + 2;
                hit = 80 + jdiv(lvl1 + f212[3], 16);
                f220[std::size_t(h)] = 0;
                active = true;
            }
        }
        atk = std::max(0, atk);
        hit = std::max(0, hit);
        if (active) {
            f212[7] = s32(static_cast<long long>(f212[7]) + atk);
            hit_sum += hit;
            ++hands_active;
            f221[0] |= f215[std::size_t(h)];
            f222[0] |= f216[std::size_t(h)];
            m.f223 |= f217[std::size_t(h)];
        }
    }
    if (hands_active > 1) hit_sum = jdiv(hit_sum, hands_active);
    f212[7] = std::max(0, f212[7]);
    f212[8] = std::max(0, hit_sum);
    for (int k : {9, 11, 10, 12}) f212[std::size_t(k)] = std::max(0, f212[std::size_t(k)]);
    for (int k = 0; k < 7; ++k) f212[std::size_t(k)] = std::min(k == 0 ? 9999 : k == 1 ? 999 : 99, f212[std::size_t(k)]);
    m.hp = std::min(m.hp, f212[0]);
    m.mp = std::min(m.mp, f212[1]);
    m.totals = f212;
    m.f213 = f213; m.f214 = f214; m.f215 = f215; m.f216 = f216; m.f217 = f217; m.f218 = f218;
    m.f219 = f219; m.f220 = f220; m.f221 = f221; m.f222 = f222;
    m.f228.fill(0);
    m.f226.fill(0);
    for (std::size_t mg = 0; mg < t_.magic.size(); ++mg) {
        const auto& rec = t_.magic[mg];
        if (!magic_learned(m, int(mg))) continue;
        if (rec.f151 == 0 || (rec.f150 >= 0 && rec.f150 < 20 && (m.f227[std::size_t(rec.f150)] >> (rec.f151 - 1) & 1))) {
            if (mg < 512) m.f228[mg / 8] |= std::uint8_t(1 << mg % 8);
            if (rec.f150 >= 0 && rec.f150 < 20) ++m.f226[std::size_t(rec.f150)];
        }
    }
}

void Progression::sort_bag(int side) {                              // method_883
    static const int first[6][2] = {{0, 1}, {0, 8}, {24, 0}, {0, 4}, {15, 0}, {0, 0}};   // field_874
    auto& have = g_.items[std::size_t(side)];
    auto& row = g_.item_order[std::size_t(side)];
    std::vector<std::pair<int, int>> order;                          // the keys end in the id: no two are equal
    for (int id = 0; id < 640; ++id) {
        if (have[std::size_t(id)] <= 0) continue;
        if (std::size_t(id) >= t_.items.size() || t_.items[std::size_t(id)].f258 >= 25) { have[std::size_t(id)] = 0; continue; }
        const auto& it = t_.items[std::size_t(id)];
        int rank = 0;
        for (int k = 5; k >= 0; --k) if (it.f258 != first[k][0] || (it.f266 & first[k][1]) != 0) rank = k;
        const int group = it.f258 > 0 && it.f258 <= 14 ? 1 : it.f258 >= 16 && it.f258 <= 23 ? 2 : 0;
        order.emplace_back(((group - g_.f996 + 3) % 3 << 28) + (it.f258 << 20) + (rank << 10) + id, id);
    }
    std::sort(order.begin(), order.end());
    row.fill(0);
    for (std::size_t k = 0; k < order.size(); ++k) row[k] = order[k].second;
}
int Progression::add_item(int id, int count) {                      // method_888
    if (id < 0 || id >= 640 || std::size_t(id) >= t_.items.size()) return count;
    auto& have = g_.items[std::size_t(g_.item_side)];
    auto& order = g_.item_order[std::size_t(g_.item_side)];
    const int before = have[std::size_t(id)];
    if (t_.items[std::size_t(id)].f258 == 25) return count;
    have[std::size_t(id)] = std::max(std::min(have[std::size_t(id)] + count, 99), 0);
    if (have[std::size_t(id)] == 0) {
        for (auto& o : order) if (o == id) { o = 0; break; }
    } else if (before == 0) {
        for (auto& o : order) if (o == 0) { o = id; break; }
    }
    return count - (have[std::size_t(id)] - before);
}

bool Progression::slot_free(int slot, int member) const {          // class_5.method_159
    const MemberStatus& m = g_.members.at(std::size_t(member));
    if (m.equip_lock & (1 << slot)) return false;
    if (slot == 0 || slot == 1) {
        const int other = m.equip[slot == 0 ? 1 : 0];
        if (other != 0) {
            const auto& it = t_.items.at(std::size_t(other));
            if (it.f269 & 1) return false;                                 // two-handed
            if ((m.f206 & 2) && (it.f269 & 2)) return false;
        }
    }
    return true;
}
bool Progression::can_equip(int item, int slot, int member, bool strict) const {   // class_5.method_160
    if (item <= 0 || item >= 640 || slot < 0 || slot >= 5 || member < 0 || member >= 20) return false;
    if (!slot_free(slot, member)) return false;
    const MemberStatus& m = g_.members[std::size_t(member)];
    const auto& it = t_.items.at(std::size_t(item));
    const int job_bit = 1 << (t_.jobs.at(std::size_t(m.job)).f247 + 1);
    if (it.f276 != 0 && (it.f276 & job_bit) == 0) return false;
    const auto kind_of = [&](int id) { return t_.items.at(std::size_t(id)).f258; };
    switch (it.f258) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: {
        if (slot != 0 && slot != 1) return false;
        const int other = m.equip[slot == 0 ? 1 : 0];
        if (it.f269 & 1) {
            if (!strict) { if (other != 0 && (m.f206 & 4) == 0 && kind_of(other) != 16) return false; }
            else if (other != 0) return false;
        }
        if ((m.f206 & 4) == 0) {
            if (other != 0 && kind_of(other) > 0 && kind_of(other) <= 15) return false;
        } else if (other != 0 && strict && kind_of(other) > 0 && kind_of(other) <= 15 && it.f258 > 0 && it.f258 <= 15 && (it.f269 & 4) == 0) {
            return false;
        }
        break;
    }
    case 16: {
        if (slot != 0 && slot != 1) return false;
        const int other = m.equip[slot == 0 ? 1 : 0];
        if (other != 0 && kind_of(other) == 16) return false;
        break;
    }
    case 17: case 18: case 19: if (slot != 2) return false; break;
    case 20: case 21: case 22: if (slot != 3) return false; break;
    case 23: if (slot != 4) return false; break;
    default: return false;
    }
    if (it.f276 != 0 && (it.f276 & job_bit) != 0) return true;
    return (m.f205 & (1 << (it.f258 - 1))) != 0;
}
bool Progression::unequip(int slot, int member) {                      // class_5.method_157
    if (slot < 0 || slot >= 5) return false;
    MemberStatus& m = g_.members.at(std::size_t(member));
    if (m.equip[std::size_t(slot)] == 0) return false;
    if (add_item(m.equip[std::size_t(slot)], 1) != 0) return false;
    m.equip[std::size_t(slot)] = 0;
    return true;
}
bool Progression::equip(int item, int slot, int member) {              // class_5.method_156
    if (!can_equip(item, slot, member, false)) return false;
    if (g_.items[std::size_t(g_.item_side)][std::size_t(item)] == 0) return false;
    MemberStatus& m = g_.members[std::size_t(member)];
    if (slot == 0 || slot == 1) {
        const auto& it = t_.items.at(std::size_t(item));
        if ((it.f269 & 1) || ((m.f206 & 2) && (it.f269 & 2))) {
            const int other = slot == 0 ? 1 : 0;
            if (m.equip[std::size_t(other)] != 0 && !unequip(other, member)) { equip_refused = 1; return false; }
        }
    }
    add_item(item, -1);
    if (m.equip[std::size_t(slot)] != 0 && !unequip(slot, member)) {
        equip_refused = 1;
        add_item(item, 1);
        return false;
    }
    m.equip[std::size_t(slot)] = std::int16_t(item);
    return true;
}

void Progression::change_job(MemberStatus& m, int job, bool unequip) {   // method_903
    if (unequip)
        for (auto& e : m.equip) { add_item(e, 1); e = 0; }
    m.job = s8(job);
    job_status(m, true);
}

void Progression::merge_sides() {                                   // method_897
    g_.gil[0] += g_.gil[1]; g_.gil[1] = 0;
    g_.item_side = 0;
    for (int id = 0; id < 640; ++id)
        if (auto& n = g_.items[1][std::size_t(id)]; n > 0) { add_item(id, n); n = 0; }
    for (int side = 0; side < 2; ++side) sort_bag(side);
    for (std::size_t k = 0; k < g_.side_magic[0].size(); ++k) { g_.side_magic[0][k] |= g_.side_magic[1][k]; g_.side_magic[1][k] = 0; }
    for (std::size_t k = 0; k < g_.side_abilities[0].size(); ++k) { g_.side_abilities[0][k] |= g_.side_abilities[1][k]; g_.side_abilities[1][k] = 0; }
}

bool Progression::slot_fits(const MemberStatus& m, int slot, int ability) const {   // method_911
    return slot + t_.abilities.at(std::size_t(ability)).f36 <= m.f231;
}
void Progression::clear_slot(MemberStatus& m, int slot) {           // method_916
    int k = slot;
    if (m.f232[std::size_t(slot)] < 0) k = slot + m.f232[std::size_t(slot)];
    do {
        m.f232[std::size_t(k)] = 0;
        ++k;
    } while (k < m.f231 && k < 6 && m.f232[std::size_t(k)] < 0);
    reset_markers(m);
}
bool Progression::set_slot(MemberStatus& m, int slot, int ability) { // method_915
    if (slot < 0 || ability <= 0 || !slot_fits(m, slot, ability)) return false;
    const int width = t_.abilities.at(std::size_t(ability)).f36;
    for (int k = 0; k < width; ++k)
        if (m.f232[std::size_t(slot + k)] != 0) clear_slot(m, slot + k);
    m.f232[std::size_t(slot)] = ability;
    for (int k = 1; k < width; ++k) m.f232[std::size_t(slot + k)] = -k;
    reset_markers(m);
    return true;
}

std::pair<bool, std::vector<std::pair<int, int>>> Progression::add_ap(int slot, int ap) {   // progression.add_ap
    std::vector<std::pair<int, int>> report;
    if (slot < 0 || slot > 5) return {false, report};
    const int mid = g_.member_at(slot);
    if (mid == -1) return {false, report};
    auto& m = g_.members[std::size_t(mid)];
    const int j = m.job;
    const auto& jr = t_.jobs.at(std::size_t(j));
    if ((jr.f255 & 1) == 0 || jr.f251[std::size_t(m.job_level[std::size_t(j)])] <= 0) return {false, report};
    m.job_points[std::size_t(j)] = s16(m.job_points[std::size_t(j)] + ap);
    bool gained = false;
    for (;;) {
        const int lv = m.job_level[std::size_t(j)];
        if (lv >= 20 || lv >= g_.max_job_level || lv >= m.job_cap[std::size_t(j)]) { m.job_points[std::size_t(j)] = 0; break; }
        if (jr.f251[std::size_t(lv)] > m.job_points[std::size_t(j)]) break;
        const int kind = jr.f252[std::size_t(lv)], ident = jr.f253[std::size_t(lv)];
        if (kind == 1) {
            if (!ability_learned(m, ident)) {
                report.emplace_back(1, ident);
                if (ident < 128) { learn_ability(m, ident); innate_slots(m, false); job_status(m, false); }
            }
        } else if (kind == 2) {
            if (!magic_learned(m, ident)) {
                report.emplace_back(2, ident);
                if (ident < 256) learn_magic(m, ident);
            }
        } else if (kind == 3) {
            report.emplace_back(3, ident);
        }
        m.job_level[std::size_t(j)] = s8(m.job_level[std::size_t(j)] + 1);
        m.job_points[std::size_t(j)] = s16(m.job_points[std::size_t(j)] - jr.f251[std::size_t(lv)]);
        gained = true;
        job_status(m, false);
    }
    return {gained, report};
}

void Progression::new_game(const doja::Bytes& chara_set, const mdata::ChapterRecord& chapter, int) {
    // method_860 (run with the boot-loaded member count, as New Game does).
    g_.slots = {{{-1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1}}};
    g_.f1005.fill(0);
    g_.memory_pool.fill(10);
    for (auto& s : g_.side_magic) s.fill(0);
    for (auto& s : g_.side_abilities) s.fill(0);
    g_.unlocked_jobs.fill(0);
    for (auto& m : g_.members) {
        m = MemberStatus();
        m.job_cap.fill(s8(chapter.v948));
    }
    g_.max_level = chapter.v946;
    g_.max_job_level = chapter.v949;
    g_.f986 = chapter.v950;
    g_.f974 = 0;
    g_.battle_speed = 2;
    g_.message_speed = 2;
    g_.f977 = 0;
    g_.f978 = 1;
    g_.f996 = 0;
    g_.side = chapter.v953;
    g_.gil.fill(0);
    for (auto& s : g_.items) s.fill(0);
    for (auto& s : g_.item_order) s.fill(0);
    g_.item_side = chapter.v954;                                   // method_882

    // method_932: members from chara_set.dat.
    Reader r{chara_set, be32_offset(chara_set, 0)};
    g_.member_count = r.s16();
    if (g_.member_count < 0 || g_.member_count > 20) fail("chara_set_member_count");
    for (int i = 0; i < g_.member_count; ++i) {
        auto& m = g_.members[std::size_t(i)];
        m.job_cap.fill(s8(chapter.v948));
        m.id = i;
        m.name = r.pstr();
        m.f173 = r.s8();
        m.side_mask = r.s8();
        m.job = r.s8();
        m.level = std::min(g_.max_level, std::max(1, r.u8()) - 1);
        m.exp = level_row(m.level, 3);
        m.hp_bonus = m.mp_bonus = 0;
        for (auto& v : m.flat) v = r.u8();
        change_job(m, m.job, false);
        m.hand = r.s8();
        for (auto& e : m.equip) e = r.s16();
        m.equip_lock = r.u8();
        for (int k = 0; k < 6; ++k) {
            const int ability = r.s16();
            for (int s = 0; s < m.f231; ++s)
                if (m.f232[std::size_t(s)] == 0 && ability > 0 && slot_fits(m, s, ability)) { set_slot(m, s, ability); break; }
        }
        m.sheet = r.u8();
        m.palette = r.s8();
        m.record = r.s8();
        m.gfx_base = r.s8();
        m.gfx_palette = r.s8();
        m.chara_flags = r.u8();
        m.ability_selection = 0;
    }
    Reader l{chara_set, be32_offset(chara_set, 4)};
    const int total = l.u8();
    for (int k = 0; k < g_.member_count * 2 && k < total; k += 2) {
        auto& m = g_.members[std::size_t(k / 2)];
        int n = l.u8();
        for (int i = 0; i < n; ++i) learn_ability(m, l.s16());
        n = l.u8();
        for (int i = 0; i < n; ++i) learn_magic(m, l.s16());
    }
    unlock_job(1);
    for (int i = 0; i < g_.member_count; ++i) {
        auto& m = g_.members[std::size_t(i)];
        job_status(m, false);
        m.hp = m.totals[0];
        m.mp = m.totals[1];
        m.condition = 0;
    }
    // method_860 tail: class_10.method_286(0, v951) on the current side, then both leaders.
    g_.slots[std::size_t(g_.side)][0] = chapter.v951;
    g_.members[std::size_t(std::clamp(chapter.v951, 0, 19))].row = 0;
    g_.slots[0][0] = chapter.v951;
    g_.slots[1][0] = chapter.v952;
}
}  // namespace trainman::mparty
