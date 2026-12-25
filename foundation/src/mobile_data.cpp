// boot_data record tables (FFOracle ffd/mobile/tables.py, jar-verified). Every read is
// bounds-checked; a truncated table fails with a named error.
#include "trainman/language.hpp"
#include "trainman/mobile_data.hpp"
#include <sstream>

namespace trainman::mdata {
namespace {
using doja::assets::fail;

struct Cursor {
    const Bytes& d;
    std::size_t p;
    void need(std::size_t n) const { if (p > d.size() || d.size() - p < n) fail("truncated_boot_table"); }
    int s8() { need(1); const int v = d[p++]; return v >= 128 ? v - 256 : v; }
    int u8() { need(1); return d[p++]; }
    int s16() { need(2); const int v = d[p] << 8 | d[p + 1]; p += 2; return v >= 32768 ? v - 65536 : v; }
    int s32() {
        need(4);
        const std::uint32_t v = std::uint32_t(d[p]) << 24 | std::uint32_t(d[p + 1]) << 16 | std::uint32_t(d[p + 2]) << 8 | d[p + 3];
        p += 4;
        return std::int32_t(v);
    }
    int u24() { const int lo = s16() & 0xFFFF; return lo | u8() << 16; }
    std::string pstr() {
        need(1);
        const std::size_t n = d[p];
        need(1 + n);
        auto s = doja::assets::cp932_to_utf8(d.data() + p + 1, n);
        p += 1 + n;
        return s;
    }
    void skip_pstr() { need(1); const std::size_t n = d[p]; need(1 + n); p += 1 + n; }
};

int be32(const Bytes& d, std::size_t p) {
    if (p + 4 > d.size()) fail("truncated_boot_toc");
    return std::int32_t(std::uint32_t(d[p]) << 24 | std::uint32_t(d[p + 1]) << 16 | std::uint32_t(d[p + 2]) << 8 | d[p + 3]);
}
Bytes section(const Bytes& boot, int index) {
    const int a = be32(boot, std::size_t(index) * 4), b = be32(boot, std::size_t(index) * 4 + 4);
    if (a < 0 || b < a || std::size_t(b) > boot.size()) fail("invalid_boot_section");
    return Bytes(boot.begin() + a, boot.begin() + b);
}
// tables._fits: does section `sec` hold exactly n records of `body` bytes after 2 strings?
bool fits(const Bytes& boot, int sec, std::size_t body) {
    const Bytes s = section(boot, sec);
    if (s.size() < 2) return false;
    const std::size_t n = std::size_t(s[0]) << 8 | s[1];
    std::size_t p = 2;
    for (std::size_t i = 0; i < n; ++i) {
        for (int k = 0; k < 2; ++k) {
            if (p >= s.size()) return false;
            p += 1 + std::size_t(s[p]);
        }
        p += body;
        if (p > s.size()) return false;
    }
    return p == s.size();
}
Cursor at(const Bytes& boot, int toc) { return Cursor{boot, std::size_t(be32(boot, std::size_t(toc)))}; }

Item read_item(Cursor& c) {
    Item r;
    r.name = c.pstr(); r.description = c.pstr();
    r.f258 = c.s8(); r.f259 = c.s32(); r.f260 = c.s8(); r.f261 = c.u8(); r.f262 = c.s16(); r.f263 = c.s16();
    r.f264 = c.u8(); r.f265 = c.s8(); r.f266 = c.s16(); r.f267 = c.s16(); r.f268 = c.s16(); r.f269 = c.s16();
    for (int i = 1; i <= 4; ++i) r.f270[i] = c.u8();
    r.f271 = c.s16(); r.f272 = c.u8(); r.f273 = c.s8(); r.f274 = c.u24();
    for (int i = 0; i < 4; ++i) r.f275[i] = c.u8();
    for (int i = 4; i < 9; ++i) r.f275[i] = c.s8();
    for (int i = 9; i < 16; ++i) r.f275[i] = c.u8();
    r.f275[16] = c.s16(); r.f275[17] = c.s8(); r.f276 = c.u24();
    r.f270[0] = r.f270[1];
    return r;
}
Magic read_magic(Cursor& c, int version) {
    Magic r;
    r.name = c.pstr(); r.description = c.pstr();
    r.f150 = c.u8(); r.f151 = c.u8(); r.f152 = c.s32(); r.f153 = c.u8(); r.f154 = c.u8(); r.f155 = c.u8();
    r.f156 = c.s16(); r.f157 = c.s16(); r.f158 = c.u8(); r.f165 = c.u8();
    for (int i = 0; i < 7; ++i) r.f159[i] = c.u8();
    r.f159[7] = c.s32(); r.f159[8] = c.u8(); r.f159[9] = c.u8(); r.f159[10] = c.s16();
    r.f160 = c.u8(); r.f161 = c.u8(); r.f162 = c.u8(); r.f163 = c.s16(); r.f164 = c.s16();
    for (int i = 0; i < 3; ++i) { r.f166[i] = version == 6 ? c.u8() : c.s16(); r.f167[i] = c.u8(); }
    r.f166[3] = c.u8(); r.f167[3] = c.u8();
    r.f168 = c.u8(); r.f169[0] = c.s8(); r.f169[1] = c.s8(); r.f169[2] = c.s8(); r.f170 = c.s16();
    return r;
}
Ability read_ability(Cursor& c) {
    Ability r;
    r.name = c.pstr(); r.description = c.pstr();
    r.f36 = c.u8(); r.f37 = c.u8(); r.f38 = c.u8(); r.f39 = c.u8(); r.f40 = c.u8(); r.f41 = c.u8(); r.f42 = c.u8();
    r.f43 = c.s16(); r.f44 = c.s32(); r.f45 = c.s16(); r.f46 = c.s16(); r.f47 = c.u8();
    r.f48[0] = c.u8(); r.f49[0] = c.u8(); r.f48[1] = c.u8(); r.f49[1] = c.u8(); r.f50 = c.s8(); r.f51 = c.s8();
    return r;
}
Command read_command(Cursor& c) {
    Command r;
    r.name = c.pstr(); r.description = c.pstr();
    r.f502 = c.s16(); r.f503 = c.u8(); r.f504 = c.s16(); r.f505 = c.u8(); r.f506 = c.s16(); r.f507 = c.s16();
    r.f508 = c.u8(); r.f509 = c.s16(); r.f510 = c.s32(); r.f511 = c.s16(); r.f512 = c.u8(); r.f513 = c.s16();
    r.f514 = c.u8(); r.f515 = c.u8(); r.f516 = c.u8();
    return r;
}
Job read_job(Cursor& c) {
    Job r;
    r.name = c.pstr(); r.description = c.pstr();
    r.f243 = c.u8(); r.f244[0] = c.u8(); r.f245[0] = c.u8(); r.f244[1] = c.u8(); r.f245[1] = c.u8();
    r.f246 = c.s32();
    for (int i = 0; i < 7; ++i) r.f248[i] = c.u8();
    r.f247 = c.u8(); r.f249 = c.u8();
    for (int i = 0; i < 6; ++i) r.f250[i] = c.u8();
    for (int i = 0; i < 20; ++i) { r.f251[i] = c.s16(); r.f252[i] = c.u8(); r.f253[i] = c.s16(); }
    r.f254 = c.s8(); r.f255 = c.u8();
    return r;
}
Sec6 read_sec6(Cursor& c) {
    Sec6 r;
    r.f439 = c.s16(); r.f440 = c.u8(); r.f441[0] = c.u8(); r.f441[1] = c.s16(); r.f441[2] = c.u8(); r.f441[3] = c.s16();
    return r;
}
Monster read_monster(Cursor& c) {
    Monster r;
    r.name = c.pstr();
    r.f480 = c.s8(); r.f481 = c.s8(); r.f482 = c.s32(); r.f483 = c.s32(); r.f484 = c.s32(); r.f485 = c.u8();
    for (auto& v : r.f486) v = c.u8();
    r.f487 = c.s16(); r.f488 = c.s8(); r.f489 = c.s16(); r.f490 = c.s32(); r.f491 = c.s32(); r.f492 = c.u8();
    for (int i = 0; i < 3; ++i) { r.f493[i] = c.u8(); r.f494[i] = c.s16(); }
    r.f495 = c.s16(); r.f496 = c.s8(); r.f497 = c.s8(); r.f498 = c.s16(); r.f499 = c.s16();
    return r;
}
ChapterRecord read_chapter(Cursor& c) {
    ChapterRecord r;
    for (auto& n : r.names) n = c.pstr();
    r.v958 = c.s16(); r.v959 = c.s16(); r.v960 = c.s16(); r.flags = c.u8(); r.v936 = c.u8(); r.v937 = c.u8();
    r.v963 = c.s32(); r.v964 = c.s32(); r.v965 = c.u8();
    r.v944 = c.s16(); r.v961 = c.s16(); r.v962 = c.u8(); r.v951 = c.u8(); r.v952 = c.u8(); r.v953 = c.u8();
    r.v954 = c.u8(); r.v946 = c.u8(); r.v949 = c.u8(); r.v950 = c.s32(); r.v948 = c.u8(); r.v947 = c.u8();
    r.v943 = c.s16();
    for (auto& v : r.v942) v = c.u8();
    r.v945[0] = c.s32(); r.v945[1] = c.s32(); r.v938 = c.u8(); r.v939 = c.u8();
    for (int i = 0; i < 3; ++i) { r.v940[i] = c.s8(); r.v941[i][0] = c.u8(); r.v941[i][1] = c.u8(); }
    return r;
}
template <class T, class F> std::vector<T> table(const Bytes& boot, int toc, F read) {
    Cursor c = at(boot, toc);
    const int n = c.s16();
    std::vector<T> out;
    for (int i = 0; i < n; ++i) out.push_back(read(c));
    return out;
}
}  // namespace

int data_version(const Bytes& boot) { return fits(boot, 1, 51) && !fits(boot, 1, 54) ? 6 : 8; }

Tables read_tables(const Bytes& boot) {
    Tables t;
    t.data_version = data_version(boot);
    t.items = table<Item>(boot, 16, read_item);
    t.magic = table<Magic>(boot, 4, [&](Cursor& c) { return read_magic(c, t.data_version); });
    t.abilities = table<Ability>(boot, 8, read_ability);
    t.commands = table<Command>(boot, 12, read_command);
    t.jobs = table<Job>(boot, 20, read_job);
    t.sec6 = table<Sec6>(boot, 24, read_sec6);
    {
        Cursor c = at(boot, 32);
        const int n = c.s16();
        for (int i = 0; i < n; ++i) {
            c.need(1);
            if (boot[c.p] == 0xFF) { ++c.p; t.monsters.emplace_back(); continue; }
            t.monsters.emplace_back(read_monster(c));
        }
    }
    {
        const Bytes raw = section(boot, 7);
        for (std::size_t p = 2; p + 9 <= raw.size(); p += 9) {
            auto s16 = [&](std::size_t q) { const int v = raw[q] << 8 | raw[q + 1]; return v >= 32768 ? v - 65536 : v; };
            const std::uint32_t e = std::uint32_t(raw[p + 5]) << 24 | std::uint32_t(raw[p + 6]) << 16 | std::uint32_t(raw[p + 7]) << 8 | raw[p + 8];
            t.levels.push_back({s16(p), s16(p + 2), raw[p + 4], std::int32_t(e)});
        }
    }
    t.chapters = table<ChapterRecord>(boot, 0, read_chapter);
    t.magic_tree = section(boot, 10);
    return t;
}

Tables read_tables(const doja::assets::Chapter& chapter) { return read_tables(chapter.require("boot_data.dat")); }
void translate(Tables& t) {
    if (!lang::active()) return;
    const auto both = [](auto& list, int section) {
        for (auto& r : list) { r.name = lang::tr(lang::name + section, r.name); r.description = lang::wrap(lang::tr(lang::description + section, r.description), 36); }
    };
    both(t.magic, 1); both(t.abilities, 2); both(t.commands, 3); both(t.items, 4); both(t.jobs, 5);
    for (auto& m : t.monsters) if (m) m->name = lang::tr(lang::name + 8, m->name);
}

std::vector<std::uint32_t> record_signatures(const Tables& t, const std::string& which) {
    std::vector<std::uint32_t> out;
    auto crc = [](const std::string& s) { return doja::crc32(Bytes(s.begin(), s.end())); };
    auto join = [](std::ostringstream& o, std::initializer_list<int> v) { for (int x : v) o << x << ','; };
    auto arr = [](std::ostringstream& o, const auto& a, int from, int to) { for (int i = from; i < to; ++i) o << a[i] << ','; };
    if (which == "items") for (const auto& r : t.items) {
        std::ostringstream o;
        o << r.name << '|' << r.description << '|';
        join(o, {r.f258, r.f259, r.f260, r.f261, r.f262, r.f263, r.f264, r.f265, r.f266, r.f267, r.f268, r.f269});
        arr(o, r.f270, 1, 5);
        join(o, {r.f271, r.f272, r.f273, r.f274});
        arr(o, r.f275, 0, 18);
        o << r.f276 << ",;" << r.f270[0];
        out.push_back(crc(o.str()));
    }
    if (which == "magic") for (const auto& r : t.magic) {
        std::ostringstream o;
        o << r.name << '|' << r.description << '|';
        join(o, {r.f150, r.f151, r.f152, r.f153, r.f154, r.f155, r.f156, r.f157, r.f158, r.f165});
        arr(o, r.f159, 0, 11);
        join(o, {r.f160, r.f161, r.f162, r.f163, r.f164, r.f166[0], r.f167[0], r.f166[1], r.f167[1], r.f166[2], r.f167[2],
                 r.f166[3], r.f167[3], r.f168, r.f169[0], r.f169[1], r.f169[2], r.f170});
        out.push_back(crc(o.str()));
    }
    if (which == "abilities") for (const auto& r : t.abilities) {
        std::ostringstream o;
        o << r.name << '|' << r.description << '|';
        join(o, {r.f36, r.f37, r.f38, r.f39, r.f40, r.f41, r.f42, r.f43, r.f44, r.f45, r.f46, r.f47,
                 r.f48[0], r.f49[0], r.f48[1], r.f49[1], r.f50, r.f51});
        out.push_back(crc(o.str()));
    }
    if (which == "commands") for (const auto& r : t.commands) {
        std::ostringstream o;
        o << r.name << '|' << r.description << '|';
        join(o, {r.f502, r.f503, r.f504, r.f505, r.f506, r.f507, r.f508, r.f509, r.f510, r.f511, r.f512, r.f513,
                 r.f514, r.f515, r.f516});
        out.push_back(crc(o.str()));
    }
    if (which == "jobs") for (const auto& r : t.jobs) {
        std::ostringstream o;
        o << r.name << '|' << r.description << '|';
        join(o, {r.f243, r.f244[0], r.f245[0], r.f244[1], r.f245[1], r.f246});
        arr(o, r.f248, 0, 7);
        join(o, {r.f247, r.f249});
        arr(o, r.f250, 0, 6);
        for (int i = 0; i < 20; ++i) join(o, {r.f251[i], r.f252[i], r.f253[i]});
        join(o, {r.f254, r.f255});
        out.push_back(crc(o.str()));
    }
    if (which == "sec6") for (const auto& r : t.sec6) {
        std::ostringstream o;
        join(o, {r.f439, r.f440, r.f441[0], r.f441[1], r.f441[2], r.f441[3]});
        out.push_back(crc(o.str()));
    }
    if (which == "monsters") for (const auto& m : t.monsters) {
        if (!m) { out.push_back(0); continue; }
        const auto& r = *m;
        std::ostringstream o;
        o << r.name << '|';
        join(o, {r.f480, r.f481, r.f482, r.f483, r.f484, r.f485});
        arr(o, r.f486, 0, 18);
        join(o, {r.f487, r.f488, r.f489, r.f490, r.f491, r.f492});
        for (int i = 0; i < 3; ++i) join(o, {r.f493[i], r.f494[i]});
        join(o, {r.f495, r.f496, r.f497, r.f498, r.f499});
        out.push_back(crc(o.str()));
    }
    if (which == "levels") for (const auto& r : t.levels) {
        std::ostringstream o;
        join(o, {r.hp, r.mp, r.stat, r.exp});
        out.push_back(crc(o.str()));
    }
    if (which == "chapters") for (const auto& r : t.chapters) {
        std::ostringstream o;
        for (const auto& n : r.names) o << n << '|';
        join(o, {r.v958, r.v959, r.v960, r.flags, r.v936, r.v937, r.v963, r.v964, r.v965, r.v944, r.v961, r.v962, r.v951,
                 r.v952, r.v953, r.v954, r.v946, r.v949, r.v950, r.v948, r.v947, r.v943});
        arr(o, r.v942, 0, 8);
        join(o, {r.v945[0], r.v945[1], r.v938, r.v939});
        for (int i = 0; i < 3; ++i) join(o, {r.v940[i], r.v941[i][0], r.v941[i][1]});
        out.push_back(crc(o.str()));
    }
    return out;
}
}  // namespace trainman::mdata
