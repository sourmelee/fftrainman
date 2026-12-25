#include "trainman/save.hpp"
#include "trainman/mobile_saves.hpp"
#include <fstream>
#include <stdexcept>
#include <type_traits>

namespace trainman::save {
namespace {
constexpr char game_magic[8] = {'F', 'T', 'S', 'A', 'V', 'E', '0', '1'};
constexpr char options_magic[8] = {'F', 'T', 'O', 'P', 'T', '0', '0', '1'};
constexpr std::uint16_t game_version = 5, options_version = 3;   // game 3: no slot image; options 1: no volume, 2: no soft key labels
constexpr std::size_t max_file = 256 * 1024;

struct Writer {
    Bytes b;
    void u8(unsigned v) { b.push_back(std::uint8_t(v)); }
    void u16(unsigned v) { u8(v >> 8); u8(v); }
    void u32(std::uint32_t v) { u16(v >> 16); u16(v & 0xffff); }
    void u64(std::uint64_t v) { u32(std::uint32_t(v >> 32)); u32(std::uint32_t(v)); }
    void i32(std::int32_t v) { u32(std::uint32_t(v)); }
    void magic(const char (&m)[8], std::uint16_t v) { b.insert(b.end(), m, m + 8); u16(v); }
    void text(const std::string& t) { if (t.size() > 64) throw std::runtime_error("save_name_too_long"); u8(unsigned(t.size())); b.insert(b.end(), t.begin(), t.end()); }
    Bytes finish() { const std::uint32_t crc = doja::crc32(b); u32(crc); return b; }
};
struct Reader {
    const Bytes& b;
    std::size_t p = 0;
    std::uint16_t version_read = 0;
    explicit Reader(const Bytes& data, const char (&m)[8], std::uint16_t version, std::uint16_t oldest = 0) : b(data) {
        if (b.size() < 8 + 2 + 4) throw std::runtime_error("save_truncated");
        for (unsigned i = 0; i < 8; ++i) if (b[i] != std::uint8_t(m[i])) throw std::runtime_error("save_bad_magic");
        const std::uint32_t stored = std::uint32_t(b[b.size() - 4]) << 24 | std::uint32_t(b[b.size() - 3]) << 16 |
                                     std::uint32_t(b[b.size() - 2]) << 8 | b[b.size() - 1];
        if (doja::crc32(Bytes(b.begin(), b.end() - 4)) != stored) throw std::runtime_error("save_bad_checksum");
        p = 8;
        version_read = std::uint16_t(u16());
        if (version_read != version && !(oldest && version_read >= oldest && version_read < version))
            throw std::runtime_error("save_unsupported_version");
    }
    unsigned u8() { if (p + 1 > b.size() - 4) throw std::runtime_error("save_truncated"); return b[p++]; }
    unsigned u16() { const unsigned h = u8(); return h << 8 | u8(); }
    std::uint32_t u32() { const std::uint32_t h = u16(); return h << 16 | u16(); }
    std::uint64_t u64() { const std::uint64_t h = u32(); return h << 32 | u32(); }
    std::int32_t i32() { return std::int32_t(u32()); }
    std::string text() { const unsigned n = u8(); std::string t; for (unsigned i = 0; i < n; ++i) t.push_back(char(u8())); return t; }
    void end() const { if (p != b.size() - 4) throw std::runtime_error("save_trailing_bytes"); }
};

bool write_atomic(const std::filesystem::path& path, const Bytes& data, std::string* error) {
    try {
        std::filesystem::create_directories(path.parent_path());
        const auto temporary = std::filesystem::path(path).concat(".tmp");
        {
            std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
            if (!out) throw std::runtime_error("cannot_create_file");
            out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
            out.flush();
            if (!out) throw std::runtime_error("write_failed");
        }
        std::filesystem::rename(temporary, path);     // replaces the old file on POSIX and Windows (C++17 fs)
        return true;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

// Every persistent field of the party state, in a fixed order, for both directions.
template <class V> void visit(V& v, mparty::MemberStatus& m) {
    v.text(m.name); v.i(m.id); v.i(m.f173); v.i(m.side_mask); v.i(m.hand); v.i(m.job); v.i(m.exp);
    v.i(m.hp_bonus); v.i(m.mp_bonus); v.a(m.flat); v.a(m.equip); v.i(m.equip_lock); v.a(m.magic_bits); v.a(m.ability_bits);
    v.i(m.ability_selection); v.i(m.sheet); v.i(m.palette); v.i(m.record); v.i(m.gfx_base); v.i(m.gfx_palette);
    v.i(m.chara_flags); v.b(m.custom_gfx); v.i(m.f193); v.i(m.f194); v.i(m.f195); v.i(m.hero);
    v.a(m.job_level); v.a(m.job_cap); v.a(m.job_points); v.i(m.level); v.i(m.hp); v.i(m.mp); v.i(m.condition);
    v.i(m.f204); v.i(m.f205); v.i(m.f206); v.i(m.f207); v.i(m.row); v.a(m.mods); v.a(m.f210); v.a(m.f211); v.a(m.totals);
    v.a(m.f213); v.a(m.f214); v.a(m.f215); v.a(m.f216); v.a(m.f217); v.a(m.f218); v.a(m.f219); v.a(m.f220);
    v.a(m.f221); v.a(m.f222); v.i(m.f223); v.i(m.f224); v.i(m.f225); v.a(m.f226); v.a(m.f227); v.a(m.f228);
    v.i(m.f229); v.a(m.f230); v.i(m.f231); v.a(m.f232); v.i(m.f233); v.a(m.f234); v.i(m.f235); v.a(m.f236);
    v.i(m.f237); v.a(m.f238); v.a(m.f239); v.a(m.f240);
}
template <class V> void visit(V& v, mparty::GameState& g) {
    for (auto& m : g.members) visit(v, m);
    v.i(g.member_count);
    for (auto& side : g.slots) v.a(side);
    v.i(g.side); v.i(g.item_side); v.a(g.gil);
    for (auto& side : g.items) v.a(side);
    for (auto& side : g.item_order) v.a(side);
    for (auto& side : g.side_magic) v.a(side);
    for (auto& side : g.side_abilities) v.a(side);
    v.a(g.unlocked_jobs); v.a(g.memory_pool);
    v.i(g.max_level); v.i(g.max_job_level); v.i(g.f986); v.i(g.battle_speed); v.i(g.message_speed);
    v.i(g.f974); v.i(g.f977); v.i(g.f978); v.i(g.f996); v.a(g.f1005);
}
struct Put {
    Writer& w;
    void i(int x) { w.i32(x); }
    void b(bool x) { w.u8(x ? 1 : 0); }
    void text(const std::string& t) { w.text(t); }
    template <class A> void a(const A& arr) { for (auto x : arr) w.i32(std::int32_t(x)); }
};
struct Get {
    Reader& r;
    void i(int& x) { x = r.i32(); }
    void b(bool& x) { const unsigned v = r.u8(); if (v > 1) throw std::runtime_error("save_bad_flag"); x = v != 0; }
    void text(std::string& t) { t = r.text(); }
    template <class A> void a(A& arr) {
        for (auto& x : arr) {
            const std::int32_t v = r.i32();
            using T = std::decay_t<decltype(x)>;
            if (std::is_same<T, std::uint8_t>::value && (v < 0 || v > 255)) throw std::runtime_error("save_bad_byte");
            x = T(v);
        }
    }
};
// Values other code indexes with: refuse what could not have been written by this engine.
void validate(const mparty::GameState& g) {
    auto bad = [](const char* what) { throw std::runtime_error(std::string("save_bad_") + what); };
    if (g.side < 0 || g.side > 1 || g.item_side < 0 || g.item_side > 1) bad("side");
    if (g.member_count < 0 || g.member_count > 20) bad("member_count");
    for (const auto& side : g.slots) for (int v : side) if (v < -1 || v >= 20) bad("slot");
    for (const auto& m : g.members) {
        if (m.job < 0 || m.job > 127 || m.hand < 0 || m.hand > 1 || m.level < 0 || m.level > 98) bad("member");
        for (int e : m.equip) if (e < 0 || e >= 640) bad("equipment");
        if (m.f229 < 0 || m.f229 > 6 || m.f231 < 0 || m.f231 > 6 || m.f233 < 0 || m.f233 > 128 || m.f235 < 0 || m.f235 > 64) bad("ability_count");
    }
    for (const auto& side : g.item_order) for (int v : side) if (v < 0 || v >= 640) bad("item");
}
} // namespace

Bytes encode(const Game& g) {
    Writer w;
    w.magic(game_magic, game_version);
    w.u32(g.chapter_crc);
    w.i32(g.map); w.u8(unsigned(g.layer)); w.i32(g.x); w.i32(g.y); w.u8(unsigned(g.facing));
    w.u32(g.steps); w.u32(g.ticks); w.u64(g.saved_at);
    for (unsigned bank = 0; bank < 5; ++bank) {
        w.u16(unsigned(g.events.variables[bank].size()));
        for (const auto v : g.events.variables[bank]) w.i32(v);
        w.u16(unsigned(g.events.flags[bank].size()));
        for (const auto v : g.events.flags[bank]) w.u32(v);
    }
    w.i32(g.events.bank5_variables[0]); w.i32(g.events.bank5_variables[1]); w.u32(g.events.bank5_flags);
    Put put{w};
    visit(put, const_cast<mparty::GameState&>(g.party));
    for (int v : g.dungeon) w.i32(v);
    w.u8(g.anywhere ? 1 : 0);
    w.u16(unsigned(g.image.size()));
    w.b.insert(w.b.end(), g.image.begin(), g.image.end());
    w.i32(g.visit);
    w.u8(unsigned(g.events.pages.size()));
    for (const auto& [number, p] : g.events.pages) {
        w.u8(unsigned(number));
        for (const auto* bank : {&p.v1, &p.v4}) for (auto v : *bank) w.i32(v);
        for (const auto* bank : {&p.f1, &p.f3, &p.f4}) for (auto v : *bank) w.u32(v);
    }
    return w.finish();
}
Game decode(const Bytes& data) {
    Reader r(data, game_magic, game_version, 3);
    Game g;
    g.chapter_crc = r.u32();
    g.map = r.i32(); g.layer = int(r.u8()); g.x = r.i32(); g.y = r.i32();
    if (g.layer > 3) throw std::runtime_error("save_bad_layer");
    g.facing = int(r.u8());
    if (g.facing > 3) throw std::runtime_error("save_bad_facing");
    if (g.map < 0 || g.x < 0 || g.y < 0 || g.x > 4096 || g.y > 4096) throw std::runtime_error("save_bad_position");
    g.steps = r.u32(); g.ticks = r.u32(); g.saved_at = r.u64();
    for (unsigned bank = 0; bank < 5; ++bank) {
        // The sizes are fixed by the event model; a different count means another build wrote it.
        if (r.u16() != g.events.variables[bank].size()) throw std::runtime_error("save_variable_bank_size");
        for (auto& v : g.events.variables[bank]) v = r.i32();
        if (r.u16() != g.events.flags[bank].size()) throw std::runtime_error("save_flag_bank_size");
        for (auto& v : g.events.flags[bank]) v = r.u32();
    }
    g.events.bank5_variables[0] = r.i32(); g.events.bank5_variables[1] = r.i32(); g.events.bank5_flags = r.u32();
    Get get{r};
    visit(get, g.party);
    validate(g.party);
    for (int& v : g.dungeon) v = r.i32();
    if (r.version_read >= 4) {
        const unsigned anywhere = r.u8(), size = r.u16();
        if (anywhere > 1 || (size != 0 && size != msave::slot_size)) throw std::runtime_error("save_bad_image");
        g.anywhere = anywhere != 0;
        g.image.resize(size);
        for (auto& b : g.image) b = std::uint8_t(r.u8());
        if (size != 0 && !msave::valid(g.image)) throw std::runtime_error("save_bad_image");
    }
    if (r.version_read >= 5) {
        g.visit = r.i32();
        const unsigned pages = r.u8();
        if (g.visit < -1 || g.visit > 31 || pages > 5) throw std::runtime_error("save_bad_pages");
        for (unsigned k = 0; k < pages; ++k) {
            const unsigned number = r.u8();
            if (number > 4 || g.events.pages.count(int(number))) throw std::runtime_error("save_bad_pages");
            auto& p = g.events.pages[int(number)];
            for (auto* bank : {&p.v1, &p.v4}) for (auto& v : *bank) v = r.i32();
            for (auto* bank : {&p.f1, &p.f3, &p.f4}) for (auto& v : *bank) v = r.u32();
        }
    }
    r.end();
    return g;
}
Bytes encode(const Options& o) {
    Writer w;
    w.magic(options_magic, options_version);
    w.u8(unsigned(o.window_scale)); w.u8(o.fullscreen ? 1 : 0); w.u8(o.show_help ? 1 : 0); w.u8(unsigned(o.language));
    w.u8(unsigned(o.volume)); w.u8(o.soft_keys ? 1 : 0);
    return w.finish();
}
Options decode_options(const Bytes& data) {
    Reader r(data, options_magic, options_version, 1);
    Options o;
    const unsigned scale = r.u8(), full = r.u8(), help = r.u8(), language = r.u8();
    const unsigned volume = r.version_read >= 2 ? r.u8() : 2, soft = r.version_read >= 3 ? r.u8() : 1;
    if (scale > 8 || full > 1 || help > 1 || language > 1 || volume > 3 || soft > 1) throw std::runtime_error("options_out_of_range");
    r.end();
    o.window_scale = int(scale); o.fullscreen = full != 0; o.show_help = help != 0; o.language = int(language);
    o.volume = int(volume); o.soft_keys = soft != 0;
    return o;
}

std::filesystem::path slot_path(const std::filesystem::path& directory, int slot) {
    if (slot < 0 || slot >= slot_count) throw std::out_of_range("save_slot");
    return directory / ("slot" + std::to_string(slot + 1) + ".ftsave");
}
bool write_slot(const std::filesystem::path& directory, int slot, const Game& game, std::string* error) {
    try { return write_atomic(slot_path(directory, slot), encode(game), error); }
    catch (const std::exception& e) { if (error) *error = e.what(); return false; }
}
std::optional<Game> read_slot(const std::filesystem::path& directory, int slot, bool* damaged) {
    if (damaged) *damaged = false;
    const auto path = slot_path(directory, slot);
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) return std::nullopt;
    try { return decode(doja::read_local_file(path, max_file)); }
    catch (const std::exception&) { if (damaged) *damaged = true; return std::nullopt; }
}
bool write_options(const std::filesystem::path& directory, const Options& o, std::string* error) {
    return write_atomic(directory / "options.ftopt", encode(o), error);
}
Options read_options(const std::filesystem::path& directory) {
    try { return decode_options(doja::read_local_file(directory / "options.ftopt", max_file)); }
    catch (const std::exception&) { return Options{}; }
}
} // namespace trainman::save
