#include "trainman/save.hpp"
#include <fstream>
#include <stdexcept>

namespace trainman::save {
namespace {
constexpr char game_magic[8] = {'F', 'T', 'S', 'A', 'V', 'E', '0', '1'};
constexpr char options_magic[8] = {'F', 'T', 'O', 'P', 'T', '0', '0', '1'};
constexpr std::uint16_t game_version = 2, options_version = 1;
constexpr std::size_t max_file = 64 * 1024;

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
    explicit Reader(const Bytes& data, const char (&m)[8], std::uint16_t version) : b(data) {
        if (b.size() < 8 + 2 + 4) throw std::runtime_error("save_truncated");
        for (unsigned i = 0; i < 8; ++i) if (b[i] != std::uint8_t(m[i])) throw std::runtime_error("save_bad_magic");
        const std::uint32_t stored = std::uint32_t(b[b.size() - 4]) << 24 | std::uint32_t(b[b.size() - 3]) << 16 |
                                     std::uint32_t(b[b.size() - 2]) << 8 | b[b.size() - 1];
        if (doja::crc32(Bytes(b.begin(), b.end() - 4)) != stored) throw std::runtime_error("save_bad_checksum");
        p = 8;
        if (u16() != version) throw std::runtime_error("save_unsupported_version");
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
    w.i32(g.gil); w.u8(unsigned(g.side));
    for (const auto& side : g.slots) for (int v : side) w.i32(v);
    for (const auto& m : g.members) { w.i32(m.condition); w.i32(m.row); w.text(m.name); }
    for (int v : g.dungeon) w.i32(v);
    return w.finish();
}
Game decode(const Bytes& data) {
    Reader r(data, game_magic, game_version);
    Game g;
    g.chapter_crc = r.u32();
    g.map = r.i32(); g.layer = int(r.u8()); g.x = r.i32(); g.y = r.i32();
    if (g.layer > 1) throw std::runtime_error("save_bad_layer");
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
    g.gil = r.i32(); g.side = int(r.u8());
    if (g.side > 1) throw std::runtime_error("save_bad_side");
    for (auto& side : g.slots) for (int& v : side) { v = r.i32(); if (v < -1 || v >= 20) throw std::runtime_error("save_bad_slot"); }
    for (auto& m : g.members) { m.condition = r.i32(); m.row = r.i32(); m.name = r.text(); }
    for (int& v : g.dungeon) v = r.i32();
    r.end();
    return g;
}
Bytes encode(const Options& o) {
    Writer w;
    w.magic(options_magic, options_version);
    w.u8(unsigned(o.window_scale)); w.u8(o.fullscreen ? 1 : 0); w.u8(o.show_help ? 1 : 0); w.u8(unsigned(o.language));
    return w.finish();
}
Options decode_options(const Bytes& data) {
    Reader r(data, options_magic, options_version);
    Options o;
    const unsigned scale = r.u8(), full = r.u8(), help = r.u8(), language = r.u8();
    if (scale > 8 || full > 1 || help > 1 || language > 1) throw std::runtime_error("options_out_of_range");
    r.end();
    o.window_scale = int(scale); o.fullscreen = full != 0; o.show_help = help != 0; o.language = int(language);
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
