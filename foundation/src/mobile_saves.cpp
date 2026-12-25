// class_20.method_1088..1099 and class_10.method_183..185. See the header.
#include "trainman/language.hpp"
#include "trainman/mobile_saves.hpp"
#include <algorithm>
#include <stdexcept>

namespace trainman::msave {
namespace {
constexpr int marker = 13;
constexpr std::size_t member_base = 1432, event_base = 3690;
constexpr int saved_flags[4] = {1, 2, 3, 4};                              // class_10.field_434
constexpr int saved_variables[3] = {1, 3, 4};                             // class_10.field_435

int s8(const Bytes& b, std::size_t p) { return std::int8_t(b[p]); }
int s16(const Bytes& b, std::size_t p) { return std::int16_t(b[p] << 8 | b[p + 1]); }                       // method_1036
std::int32_t s32(const Bytes& b, std::size_t p) {                                                            // method_1037
    return std::int32_t(std::uint32_t(b[p]) << 24 | std::uint32_t(b[p + 1]) << 16 | std::uint32_t(b[p + 2]) << 8 | b[p + 3]);
}
void p8(Bytes& b, std::size_t p, int v) { b[p] = std::uint8_t(v); }
void p16(Bytes& b, std::size_t p, int v) { p8(b, p, v >> 8); p8(b, p + 1, v); }                              // method_1040
void p32(Bytes& b, std::size_t p, std::int32_t v) { p16(b, p, v >> 16); p16(b, p + 2, v); }                  // method_1041
std::string text(const Bytes& b, std::size_t p) {                                                            // method_1039
    const std::size_t n = b[p];
    return p + 1 + n <= b.size() ? doja::assets::cp932_to_utf8(b.data() + p + 1, n) : std::string();
}
void put_text(Bytes& b, std::size_t p, const std::string& s) {                                               // method_1042
    const Bytes raw = doja::assets::utf8_to_cp932(s);
    b[p] = std::uint8_t(raw.size());
    std::copy(raw.begin(), raw.end(), b.begin() + std::ptrdiff_t(p + 1));
}
std::size_t member_at(int m) { return m < 8 ? std::size_t(m) * 150 : 1200 + std::size_t(m - 8) * 85; }       // method_1088
const mdata::ChapterRecord& record(const mdata::Tables& t, int chapter) {
    if (chapter < 0 || std::size_t(chapter) >= t.chapters.size()) throw std::runtime_error("save_chapter_out_of_range");
    return t.chapters[std::size_t(chapter)];
}

// method_1089
void read_member(mparty::Progression& prog, mparty::MemberStatus& m, const Bytes& b, std::size_t at, int cap_base, int jobs) {
    const std::size_t o = member_base + at;
    m.name = text(b, o);
    int v = b[o + 11];
    m.job = v & 127;
    if (m.job >= jobs) m.job = 1;                                         // no such job: not from the original
    m.row = (v & 128) ? 1 : 0;
    m.exp = s32(b, o + 12);
    v = b[o + 16] << 16 | b[o + 17] << 8 | b[o + 18];
    const int hp = v & 16383, mp = v >> 14 & 1023;
    v = b[o + 19] << 16 | b[o + 20] << 8 | b[o + 21];
    m.hp = hp; m.mp = mp;
    m.hp_bonus = v & 16383; m.mp_bonus = v >> 14 & 1023;
    v = b[o + 22];
    if (v & 2) v = (v & -3) | 8192;
    m.condition = v;
    if (m.id < 8) {
        m.hero = b[o + 85];
        m.job_level[0] = m.job_level[1] = 0;
        m.job_cap[0] = m.job_cap[1] = 0;
        for (int k = 0; k < 18; ++k) {
            const int shift = 10 - k % 3 * 5;
            m.job_level[std::size_t(k + 2)] = s16(b, o + 86 + std::size_t(k / 3) * 2) >> shift & 31;
            m.job_cap[std::size_t(k + 2)] = std::min((s16(b, o + 98 + std::size_t(k / 3) * 2) >> shift & 31) + cap_base, 20);
        }
        for (int k = 0; k < 20; ++k) m.job_points[std::size_t(k)] = s16(b, o + 110 + std::size_t(k) * 2);
    }
    prog.change_job(m, m.job, false);                                     // method_903
    v = s16(b, o + 28);
    for (int k = 0; k < 5; ++k) m.equip[std::size_t(k)] = std::min(b[o + 23 + std::size_t(k)] | (v >> (k << 1) & 3) << 8, 639);
    m.equip_lock = b[o + 30];
    for (int k = 0; k < 6; ++k) if (const int ability = b[o + 31 + std::size_t(k)]) prog.set_slot(m, k, ability);   // method_915
    for (std::size_t k = 0; k < 32; ++k) m.magic_bits[k] = b[o + 37 + k];
    for (std::size_t k = 0; k < 16; ++k) m.ability_bits[k] = b[o + 69 + k];
    prog.innate_slots(m, false);                                          // the jar build: learned abilities replace the job's own
    prog.job_status(m, false);                                            // method_907
    m.hp = std::min(hp, m.totals[0]);
    m.mp = std::min(mp, m.totals[1]);
}
void write_member(const mparty::MemberStatus& m, Bytes& b, std::size_t at, int cap_base) {
    const std::size_t o = member_base + at;
    put_text(b, o, lang::stored_name(m.name));
    p8(b, o + 11, m.job | m.row << 7);
    p32(b, o + 12, m.exp);
    int v = m.mp << 14 | m.hp;
    p16(b, o + 16, v >> 8); p8(b, o + 18, v);
    v = m.mp_bonus << 14 | m.hp_bonus;
    p16(b, o + 19, v >> 8); p8(b, o + 21, v);
    v = m.condition;
    if (v & 8192) v = (v | 2) & 0xFF;
    p8(b, o + 22, v);
    if (m.id < 8) {
        p8(b, o + 85, m.hero);
        for (int k = 0; k < 6; ++k) {
            int level = 0, cap = 0;
            for (int j = 0; j < 3; ++j) {
                const std::size_t job = std::size_t(2 + k * 3 + j);
                level = level << 5 | (job < 20 ? m.job_level[job] : 0);
                cap = cap << 5 | (job < 20 ? std::max(0, m.job_cap[job] - cap_base) : 0);
            }
            p16(b, o + 86 + std::size_t(k) * 2, level);
            p16(b, o + 98 + std::size_t(k) * 2, cap);
        }
        for (int k = 0; k < 20; ++k) p16(b, o + 110 + std::size_t(k) * 2, m.job_points[std::size_t(k)]);
    }
    v = 0;
    for (int k = 0; k < 5; ++k) {
        p8(b, o + 23 + std::size_t(k), m.equip[std::size_t(k)]);
        v |= (m.equip[std::size_t(k)] >> 8 & 3) << (k << 1);
    }
    p16(b, o + 28, v);
    p8(b, o + 30, m.equip_lock);
    for (int k = 0; k < 6; ++k) p8(b, o + 31 + std::size_t(k), std::max(m.f232[std::size_t(k)], 0));
    for (std::size_t k = 0; k < 32; ++k) b[o + 37 + k] = m.magic_bits[k];
    for (std::size_t k = 0; k < 16; ++k) b[o + 69 + k] = m.ability_bits[k];
}
void heal(mparty::GameState& g) {                                         // method_930
    for (auto& m : g.members) { m.hp = m.totals[0]; m.mp = m.totals[1]; m.condition = 0; }
}
int options(mparty::GameState& g, const Bytes& b) {                       // bytes 23..27
    g.f974 = s8(b, 23); g.battle_speed = s8(b, 24); g.message_speed = s8(b, 25); g.f977 = s8(b, 26); g.f978 = s8(b, 27);
    return 0;
}
}  // namespace

Bytes slot_image(const Bytes& sp_file, int slot) {
    const std::size_t at = 64 + 128 + std::size_t(slot) * slot_size;      // the dump's header, then method_1094's offset
    if (slot < 0 || slot >= slot_count || at + slot_size > sp_file.size()) return {};
    Bytes image(sp_file.begin() + std::ptrdiff_t(at), sp_file.begin() + std::ptrdiff_t(at + slot_size));
    if (!valid(image)) return {};
    return image;
}
bool valid(const Bytes& b) {
    if (b.size() != slot_size || b[0] != marker) return false;
    std::uint8_t sum = 0;
    for (std::size_t k = 0; k < slot_size - 1; ++k) sum = std::uint8_t(sum + b[k]);
    return sum == b[slot_size - 1];
}
std::optional<Preview> preview(const Bytes& b) {
    if (!valid(b)) return std::nullopt;
    Preview p;
    p.chapter = b[15]; p.chapter2 = b[16];
    p.flags = s16(b, 1); p.played = s16(b, 17); p.cleared = s16(b, 19);
    p.seconds = s32(b, 3);
    p.gil = s32(b, 7 + std::size_t(b[30] & 1) * 4);
    p.map_name = text(b, 3652);
    for (std::size_t k = 0; k < 5; ++k) p.party[k] = s8(b, 1312 + std::size_t(b[1311] & 1) * 5 + k);
    return p;
}

bool load(const Bytes& b, const mdata::Tables& t, int chapter, mparty::GameState& g, field::EventState& e, Slot& s) {
    if (!valid(b)) return false;
    const auto& r = record(t, chapter);
    mparty::Progression prog(t, g);
    s = Slot();
    s.seconds = s32(b, 3);
    for (std::size_t k = 0; k < 2; ++k) g.gil[k] = s32(b, 7 + k * 4);
    e.bank5_variables[1] = chapter == s8(b, 15) ? s8(b, 16) : chapter;    // field_988
    e.bank5_variables[0] = chapter;                                       // field_987
    s.f989 = s16(b, 1);
    s.played = s16(b, 17);
    e.bank5_flags = std::uint32_t(s16(b, 19));                            // field_990
    g.max_level = std::max(r.v946, s8(b, 21));
    g.max_job_level = std::max(r.v949, s8(b, 22));
    options(g, b);
    s.bgm = s8(b, 28); s.ambient = s8(b, 29);
    g.item_side = b[30] & 1;                                              // method_882
    for (std::size_t k = 0; k < 640; ++k) { g.items[0][k] = b[31 + k]; g.items[1][k] = b[671 + k]; }
    prog.sort_bag(0); prog.sort_bag(1);                                   // method_885
    g.side = b[1311] & 1;
    for (std::size_t side = 0; side < 2; ++side) {
        for (std::size_t k = 0; k < 5; ++k) g.slots[side][k] = std::clamp(s8(b, 1312 + side * 5 + k), -1, 19);
        for (std::size_t k = 0; k < 32; ++k) g.side_magic[side][k] = b[1330 + side * 32 + k];
        for (std::size_t k = 0; k < 16; ++k) g.side_abilities[side][k] = b[1394 + side * 16 + k];
    }
    for (std::size_t k = 0; k < 3; ++k) g.f1005[k] = s8(b, 1322 + k);
    for (std::size_t k = 0; k < 5; ++k) g.memory_pool[k] = s8(b, 1325 + k);
    for (std::size_t k = 0; k < 3; ++k) g.unlocked_jobs[k] = b[1426 + k];
    for (int m = 0; m < 20; ++m) read_member(prog, g.members[std::size_t(m)], b, member_at(m), r.v948, int(t.jobs.size()));
    s.map_name = text(b, 3652);
    s.map = s16(b, 3684);
    s.layer = b[3686]; s.x = b[3687]; s.y = b[3688]; s.dir = b[3689];
    std::size_t p = event_base;                                           // class_10.method_185
    for (int bank : saved_flags) for (auto& w : e.flags[std::size_t(bank)]) { w = std::uint32_t(s32(b, p)); p += 4; }
    for (int bank : saved_variables) for (auto& v : e.variables[std::size_t(bank)]) { v = s32(b, p); p += 4; }
    s.timer_flags = s8(b, p);
    s.timer = s32(b, p + 1);
    s.dungeon = {s16(b, 4414), b[4417], b[4418], b[4416]};
    s.f298 = b[4419];
    return true;
}

Bytes save(const mdata::Tables& t, int chapter, const mparty::GameState& g, const field::EventState& e, Slot s) {
    const auto& r = record(t, chapter);
    s.f989 &= -2;                                                         // method_1093
    s.played |= 1 << chapter;
    Bytes b(slot_size, 0);
    b[0] = marker;
    p16(b, 1, s.f989);
    p32(b, 3, s.seconds);
    for (std::size_t k = 0; k < 2; ++k) p32(b, 7 + k * 4, g.gil[k]);
    p8(b, 15, e.bank5_variables[0]); p8(b, 16, e.bank5_variables[1]);
    p16(b, 17, s.played); p16(b, 19, int(e.bank5_flags));
    p8(b, 21, g.max_level); p8(b, 22, g.max_job_level);
    p8(b, 23, g.f974); p8(b, 24, g.battle_speed); p8(b, 25, g.message_speed); p8(b, 26, g.f977); p8(b, 27, g.f978);
    p8(b, 28, s.bgm); p8(b, 29, s.ambient);
    p8(b, 30, g.item_side);
    for (std::size_t k = 0; k < 640; ++k) { p8(b, 31 + k, g.items[0][k]); p8(b, 671 + k, g.items[1][k]); }
    p8(b, 1311, g.side);
    for (std::size_t side = 0; side < 2; ++side) {
        for (std::size_t k = 0; k < 5; ++k) p8(b, 1312 + side * 5 + k, g.slots[side][k]);
        for (std::size_t k = 0; k < 32; ++k) b[1330 + side * 32 + k] = g.side_magic[side][k];
        for (std::size_t k = 0; k < 16; ++k) b[1394 + side * 16 + k] = g.side_abilities[side][k];
    }
    for (std::size_t k = 0; k < 3; ++k) p8(b, 1322 + k, g.f1005[k]);
    for (std::size_t k = 0; k < 5; ++k) p8(b, 1325 + k, g.memory_pool[k]);
    for (std::size_t k = 0; k < 3; ++k) b[1426 + k] = g.unlocked_jobs[k];
    for (int m = 0; m < 20; ++m) write_member(g.members[std::size_t(m)], b, member_at(m), r.v948);
    put_text(b, 3652, s.map_name);
    p16(b, 3684, s.map);
    p8(b, 3686, s.layer); p8(b, 3687, s.x); p8(b, 3688, s.y); p8(b, 3689, s.dir);
    std::size_t p = event_base;                                           // class_10.method_183
    for (int bank : saved_flags) for (auto w : e.flags[std::size_t(bank)]) { p32(b, p, std::int32_t(w)); p += 4; }
    for (int bank : saved_variables) for (auto v : e.variables[std::size_t(bank)]) { p32(b, p, v); p += 4; }
    p8(b, p, (s.timer_flags & 8) ? ((s.timer_flags & -9) | 1) : 0);
    p32(b, p + 1, s.timer);
    p16(b, 4414, s.dungeon[0]);
    p8(b, 4416, s.dungeon[3]); p8(b, 4417, s.dungeon[1]); p8(b, 4418, s.dungeon[2]);
    p8(b, 4419, s.f298);
    std::uint8_t sum = 0;
    for (std::size_t k = 0; k < slot_size - 1; ++k) sum = std::uint8_t(sum + b[k]);
    b[slot_size - 1] = sum;
    return b;
}

Needs needs(const mdata::Tables& t, int chapter) {
    const auto& r = record(t, chapter);
    Needs n;
    n.required = (r.flags & 6) != 0;
    n.source = r.v942[0] - 1;
    n.clear_mask = r.v944; n.full_mask = r.v961; n.level = r.v947;
    return n;
}
bool can_inherit(const mdata::Tables& t, int chapter, const Preview& p) {
    return (p.cleared & record(t, chapter).v944) != 0 && p.is_clear();
}

int sources(const mdata::Tables& t, int chapter) { return record(t, chapter).v942[1] > 0 ? 2 : 1; }
bool fits(const mdata::Tables& t, int chapter, int k, const Preview& p) {
    if (!can_inherit(t, chapter, p) || k < 0 || k >= sources(t, chapter)) return false;
    return sources(t, chapter) == 1 || record(t, p.chapter).v936 == record(t, chapter).v942[std::size_t(k)];
}

bool inherit(const std::vector<Bytes>& images, const doja::assets::Chapter& ch, const mdata::Tables& t, mparty::GameState& g, field::EventState& e, Slot& s) {
    const int chapter = ch.chapter_id();
    const auto& r = record(t, chapter);
    mparty::Progression prog(t, g);
    prog.new_game(ch.require("chara_set.dat"), r, chapter);               // method_862
    e = field::EventState();
    e.bank5_variables = {chapter, chapter};
    s = Slot();
    s.dungeon = {-1, 0, 0, 0};                                            // method_861
    int asked = 0, taken = 0;
    for (std::size_t k = 0; k < images.size() && k < 2; ++k) asked |= r.v945[k];
    for (std::size_t k = 0; k < images.size() && k < 2; ++k) {
        const Bytes& b = images[k];
        if (!valid(b)) return false;
        const int from = b[15], cleared = s16(b, 19);
        const auto& origin = record(t, from);
        s.played |= s16(b, 17);
        e.bank5_flags |= std::uint32_t(cleared);
        g.max_level = std::max(r.v946, s8(b, 21));
        g.max_job_level = std::max(r.v949, s8(b, 22));
        options(g, b);
        std::size_t p = event_base;                                       // class_10.method_184: bank 4 alone goes along
        for (int bank : saved_flags) for (auto& w : e.flags[std::size_t(bank)]) { if (bank == 4) w |= std::uint32_t(s32(b, p)); p += 4; }
        for (int bank : saved_variables) for (auto& v : e.variables[std::size_t(bank)]) { if (bank == 4) v = std::int32_t(std::uint32_t(v) + std::uint32_t(s32(b, p))); p += 4; }
        for (std::size_t side = 0; side < 2; ++side) {                    // the save's Light and Dark sides
            const int to = r.v942[3 + k * 2 + side];
            const bool wanted = to >= 0 && to < 2;
            if (wanted) {
                const auto w = std::size_t(to);
                g.gil[w] = std::int32_t(std::uint32_t(g.gil[w]) + std::uint32_t(s32(b, 7 + side * 4)));
                for (std::size_t i = 0; i < 5; ++i) {
                    const int member = s8(b, 1312 + side * 5 + i);
                    g.slots[w][i] = member >= 0 && member < 20 && (asked & 1 << member) ? member : -1;
                }
                for (std::size_t i = 0; i < 32; ++i) g.side_magic[w][i] = b[1330 + side * 32 + i];
                for (std::size_t i = 0; i < 16; ++i) g.side_abilities[w][i] = b[1394 + side * 16 + i];
                for (std::size_t i = 0; i < 640; ++i) g.items[w][i] = std::min(g.items[w][i] + b[(side ? 671 : 31) + i], 99);
            }
            if (to == origin.v965) {                                      // guests of the chapters cleared: the equipment they leave
                int guests = 0;
                for (std::size_t c = 0; c < t.chapters.size() && c < 32; ++c) if (cleared & 1 << c) guests |= t.chapters[c].v963;
                guests &= origin.v964 & ~taken;
                for (int m = 0; m < 20; ++m) {
                    if (!(guests & 1 << m)) continue;
                    auto& member = g.members[std::size_t(m)];
                    read_member(prog, member, b, member_at(m), r.v948, int(t.jobs.size()));
                    taken |= 1 << m;
                    if (!wanted) continue;
                    for (std::size_t i = 0; i < 5; ++i)
                        if (!(member.equip_lock & 1 << i) && member.equip[i] != 0) {
                            int& n = g.items[std::size_t(to)][std::size_t(member.equip[i])];
                            n = std::min(n + 1, 99);
                        }
                }
            }
        }
        for (std::size_t i = 0; i < 3; ++i) g.unlocked_jobs[i] = std::uint8_t(g.unlocked_jobs[i] | b[1426 + i]);
        for (std::size_t i = 0; i < 5; ++i) g.memory_pool[i] = std::max(g.memory_pool[i], s8(b, 1325 + i));
        for (int m = 0; m < 20; ++m)
            if (r.v945[k] & 1 << m) read_member(prog, g.members[std::size_t(m)], b, member_at(m), r.v948, int(t.jobs.size()));
    }
    prog.sort_bag(0); prog.sort_bag(1);
    heal(g);
    return true;
}

bool offers_level(const std::vector<Bytes>& images, const mdata::Tables& t, int chapter) {
    int cleared = 0;
    for (const Bytes& b : images) if (valid(b)) cleared |= s16(b, 19);
    const int want = record(t, chapter).v961;
    return (cleared & want) != want;                                      // state 11 (field_972 false)
}
void raise_level(const std::vector<Bytes>& images, const mdata::Tables& t, int chapter, mparty::GameState& g) {
    const auto& r = record(t, chapter);
    mparty::Progression prog(t, g);
    for (std::size_t k = 0; k < images.size() && k < 2; ++k) {
        if (!valid(images[k]) || (s16(images[k], 19) & r.v961) != 0) continue;
        for (int m = 0; m < g.member_count; ++m) {
            auto& member = g.members[std::size_t(m)];
            if (!(r.v945[k] & 1 << m) || member.level >= r.v947 - 1) continue;
            member.level = std::min(r.v947 - 1, r.v946);
            member.exp = prog.level_row(member.level, 3);
            prog.job_status(member, false);
        }
    }
    heal(g);
}
}  // namespace trainman::msave
