#include "trainman/mobile_assets.hpp"
#include <algorithm>
#include <cstring>

namespace trainman::doja::assets {
namespace {
#include "cp932_table.inc"

struct Cursor {
    const Bytes& d;
    std::size_t p = 0;
    void need(std::size_t n) const { if (p > d.size() || n > d.size() - p) fail("truncated_resource"); }
    int u8() { need(1); return d[p++]; }
    int s8() { const int v = u8(); return v >= 128 ? v - 256 : v; }
    int s16() { need(2); const int v = d[p] << 8 | d[p + 1]; p += 2; return v >= 32768 ? v - 65536 : v; }
    long u(unsigned width) {
        need(width);
        long v = 0;
        for (unsigned i = 0; i < width; ++i) v = v << 8 | d[p++];
        return v;
    }
    std::string pstr() {
        const auto n = std::size_t(u8());
        need(n);
        auto s = cp932_to_utf8(d.data() + p, n);
        p += n;
        return s;
    }
};

std::int32_t be32(const Bytes& d, std::size_t p) {
    if (p > d.size() || d.size() - p < 4) fail("truncated_resource");
    return std::int32_t(std::uint32_t(d[p]) << 24 | std::uint32_t(d[p + 1]) << 16 |
                        std::uint32_t(d[p + 2]) << 8 | d[p + 3]);
}
int be16s(const Bytes& d, std::size_t p) {
    if (p > d.size() || d.size() - p < 2) fail("truncated_resource");
    const int v = d[p] << 8 | d[p + 1];
    return v >= 32768 ? v - 65536 : v;
}
void append_utf8(std::string& out, std::uint32_t c) {
    if (c < 0x80) out += char(c);
    else if (c < 0x800) { out += char(0xC0 | c >> 6); out += char(0x80 | (c & 63)); }
    else if (c < 0x10000) { out += char(0xE0 | c >> 12); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
    else { out += char(0xF0 | c >> 18); out += char(0x80 | (c >> 12 & 63)); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
}
std::uint32_t double_byte(unsigned code) {
    const auto* end = cp932_pairs + cp932_pair_count;
    const auto* it = std::lower_bound(cp932_pairs, end, code,
        [](const std::uint32_t (&pair)[2], unsigned value) { return pair[0] < value; });
    return it != end && (*it)[0] == code ? (*it)[1] : 0;
}
bool lead_byte(unsigned b) { return (b >= 0x81 && b <= 0x9F) || (b >= 0xE0 && b <= 0xFC); }

// method_1054: index of the '>' closing the tag opened before p.
std::size_t close_tag(const std::string& s, std::size_t p) {
    int depth = 1;
    std::size_t i = p;
    while (i < s.size()) {
        if (s[i] == '<') ++depth;
        else if (s[i] == '>') --depth;
        if (depth == 0) break;
        ++i;
    }
    const auto m = std::max(i, p);
    return m < s.size() ? m : s.size();
}
const char* const tag_order[] = {"tmp", "cha", "par", "ite", "job", "abc", "abp", "mag", "blv", "bsv", "usv", "usm"};
std::string tag_body(const std::string& s, std::size_t p, TagResolver resolve, const void* context, unsigned depth) {
    if (depth > 32) fail("tag_nesting_limit");
    const auto lt = s.find('<', p);
    const auto end = close_tag(s, p);
    std::string body;
    if (lt != std::string::npos && lt < end) body = s.substr(p, lt - p) + tag_body(s, lt + 1, resolve, context, depth + 1);
    else {
        const auto gt = s.find('>', p);
        // Python's s[p:-1] when '>' is absent: drop the final character.
        body = gt == std::string::npos ? s.substr(p, s.empty() || p >= s.size() ? 0 : s.size() - 1 - p) : s.substr(p, gt - p);
    }
    for (const char* name : tag_order) {
        if (body.find(name) == std::string::npos) continue;
        const std::string number = body.substr(3);
        // Python int(): optional surrounding whitespace, sign and decimal digits only.
        std::size_t a = 0, b = number.size();
        while (a < b && (number[a] == ' ' || number[a] == '\t')) ++a;
        while (b > a && (number[b - 1] == ' ' || number[b - 1] == '\t')) --b;
        std::size_t q = a;
        if (q < b && (number[q] == '-' || number[q] == '+')) ++q;
        if (q == b || b - q > 9) fail("invalid_tag_number");
        for (std::size_t k = q; k < b; ++k) if (number[k] < '0' || number[k] > '9') fail("invalid_tag_number");
        return resolve(name, std::stol(number.substr(a, b - a)), context);
    }
    fail("unknown_tag");
}
} // namespace

[[noreturn]] void fail(const std::string& reason) { throw std::runtime_error(reason); }

std::string cp932_to_utf8(const std::uint8_t* data, std::size_t size) {
    std::string out;
    out.reserve(size * 2);
    for (std::size_t i = 0; i < size;) {
        const unsigned b = data[i];
        if (b < 0x80) { out += char(b); ++i; continue; }
        if (b >= 0xA1 && b <= 0xDF) { append_utf8(out, 0xFF61 + (b - 0xA1)); ++i; continue; }
        if (b == 0x80) { append_utf8(out, 0x80); ++i; continue; }   // cp932 maps 0x80, 0xA0, 0xFD-0xFF
        if (b == 0xA0) { append_utf8(out, 0xF8F0); ++i; continue; }
        if (b >= 0xFD) { append_utf8(out, 0xF8F1 + (b - 0xFD)); ++i; continue; }
        if (lead_byte(b) && i + 1 < size) {
            if (const auto c = double_byte(b << 8 | data[i + 1])) { append_utf8(out, c); i += 2; continue; }
            // Python's cp932 "replace" emits U+FFFD for the lead and reprocesses the trail.
            append_utf8(out, 0xFFFD); ++i;
            continue;
        }
        append_utf8(out, 0xFFFD); ++i;
    }
    return out;
}

Bytes utf8_to_cp932(const std::string& s) {
    static const std::vector<std::pair<std::uint32_t, unsigned>> codes = [] {      // (scalar, code); the lowest code wins
        std::vector<std::pair<std::uint32_t, unsigned>> v;
        for (std::size_t k = 0; k < cp932_pair_count; ++k) v.emplace_back(cp932_pairs[k][1], unsigned(cp932_pairs[k][0]));
        std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        return v;
    }();
    Bytes out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned b = static_cast<unsigned char>(s[i]);
        const std::size_t n = b < 0x80 ? 1 : b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : 2;
        if (i + n > s.size()) break;
        std::uint32_t c = n == 1 ? b : b & (0xFFu >> (n + 1));
        for (std::size_t k = 1; k < n; ++k) c = c << 6 | (static_cast<unsigned char>(s[i + k]) & 63u);
        i += n;
        if (c < 0x80) { out.push_back(std::uint8_t(c)); continue; }
        if (c >= 0xFF61 && c <= 0xFF9F) { out.push_back(std::uint8_t(c - 0xFF61 + 0xA1)); continue; }
        const auto it = std::lower_bound(codes.begin(), codes.end(), c, [](const auto& a, std::uint32_t v) { return a.first < v; });
        if (it != codes.end() && it->first == c) { out.push_back(std::uint8_t(it->second >> 8)); out.push_back(std::uint8_t(it->second)); }
    }
    return out;
}

bool has_tags(const std::string& s) { return s.find('<') != std::string::npos || s.find('>') != std::string::npos; }

std::string expand_tags(const std::string& s, TagResolver resolve, const void* context) {
    std::string out;
    std::size_t i = 0;
    while (i < s.size()) {
        const auto lt = s.find('<', i);
        if (lt == i) {
            out += tag_body(s, lt + 1, resolve, context, 0);
            i = close_tag(s, lt + 1) + 1;
        } else {
            const auto j = lt == std::string::npos ? s.size() : lt;
            out.append(s, i, j - i);
            i = j;
        }
    }
    return out;
}

Chapter::Chapter(Scratchpad scratchpad) : scratchpad_(std::move(scratchpad)) {
    for (const auto& resource : scratchpad_.resources)
        if (resource.valid) index_.emplace(resource.name, &resource);
}
const Bytes* Chapter::find(const std::string& name) const {
    const auto it = index_.find(name);
    return it == index_.end() ? nullptr : &it->second->data;
}
const Bytes& Chapter::require(const std::string& name) const {
    if (const auto* data = find(name)) return *data;
    fail("missing_resource:" + name);
}
Bytes Chapter::section(unsigned index) const {
    const auto& boot = require("boot_data.dat");
    const auto a = be32(boot, std::size_t(index) * 4), b = be32(boot, std::size_t(index) * 4 + 4);
    if (a < 0 || b < a || std::size_t(b) > boot.size()) fail("invalid_boot_section");
    return Bytes(boot.begin() + a, boot.begin() + b);
}

std::map<int, PackLocation> pack_directory(const Chapter& chapter, unsigned toc_offset) {
    const auto& boot = chapter.require("boot_data.dat");
    const auto start = be32(boot, toc_offset);
    if (start < 0) fail("invalid_pack_directory");
    Cursor c{boot, std::size_t(start)};
    for (int i = 0; i < 4; ++i) c.s8();
    const int w_count = c.s8(), w_id = c.s8(), w_size = c.s8(), packs = c.s8();
    if (w_count < 1 || w_count > 4 || w_id < 1 || w_id > 4 || w_size < 1 || w_size > 4 || packs < 0)
        fail("invalid_pack_directory");
    std::map<int, PackLocation> out;
    for (int pack = 0; pack < packs; ++pack) {
        const long n = c.u(unsigned(w_count));
        std::size_t offset = 0;
        for (long i = 0; i < n; ++i) {
            const long id = c.u(unsigned(w_id)), size = c.u(unsigned(w_size));
            out[int(id)] = {unsigned(pack), offset, std::size_t(size)};
            offset += std::size_t(size);
        }
    }
    return out;
}

Bytes map_bytes(const Chapter& chapter, int map_id) {
    const auto directory = pack_directory(chapter, 36);
    const auto it = directory.find(map_id);
    if (it == directory.end()) return {};
    const auto* pack = chapter.find("mpk" + std::to_string(it->second.pack) + ".dat");
    if (!pack) return {};
    const auto& loc = it->second;
    // Python slicing truncates silently; mirror that, bounded by the pack.
    const auto a = std::min(loc.offset, pack->size()), b = std::min(loc.offset + loc.size, pack->size());
    return Bytes(pack->begin() + a, pack->begin() + b);
}

MapRecord parse_map(const Bytes& b) {
    if (b.size() < 35) fail("truncated_map");
    MapRecord m;
    auto s8 = [](int v) { return v >= 128 ? v - 256 : v; };
    m.width = b[9]; m.height = b[10];
    m.flags = be32(b, 30);
    m.tilesets = {s8(b[5]), s8(b[6])};
    m.palettes = {b[7], b[8]};
    m.npc_offset = std::size_t(4 + std::int64_t(be32(b, 0)));
    m.show_name = b[4] != 0;
    m.bgm = be16s(b, 11);
    m.flags_a = be32(b, 13);
    for (int i = 0; i < 4; ++i) m.entry[i] = b[24 + i];
    Cursor c{b, 34};
    m.name = c.pstr();
    const unsigned w = m.width, h = m.height;
    const int loaded = (m.tilesets[0] != -1) + (m.tilesets[1] != -1);
    for (int k = 0; k < 2; ++k) if (m.flags & (1 << k)) m.layers[k].assign(std::size_t(w) * h, 0);
    for (std::size_t i = 0; i < std::size_t(w) * h; ++i) {
        if ((m.flags & 1) && (m.flags & 2)) {
            const long v = c.u(3);
            m.layers[0][i] = int(v & 4095);
            m.layers[1][i] = int(v >> 12 & 4095);
        } else if (m.flags & 3) {
            const int k = (m.flags & 1) ? 0 : 1;
            if (loaded == 1) { m.layers[k][i] = c.u8(); }
            else if (loaded == 2) { m.layers[k][i] = c.s16(); }
        }
    }
    for (int k = 0; k < 2; ++k) {
        if (!(m.flags & (65536 << k))) continue;
        const std::size_t n = std::size_t(h) * (w / 2 + 1);
        c.need(n);
        m.attributes[k].assign(b.begin() + c.p, b.begin() + c.p + n);
        c.p += n;
    }
    const int triggers = c.u8();
    auto clamp = [](int v, int hi) { return std::min(std::max(v, 0), hi); };
    for (int t = 0; t < triggers; ++t) {
        Trigger tr;
        tr.id = c.s16(); tr.type = c.u8();
        const int x = c.u8(), y = c.u8(), tw = c.u8(), th = c.u8();
        tr.x0 = clamp(x, int(w) - 1); tr.y0 = clamp(y, int(h) - 1);
        tr.x1 = clamp(tr.x0 + tw - 1, int(w) - 1); tr.y1 = clamp(tr.y0 + th - 1, int(h) - 1);
        m.triggers.push_back(tr);
    }
    Cursor q{b, m.npc_offset};
    const int count = q.u8();
    for (int n = 0; n < count; ++n) {
        MapNpc npc;
        q.need(60);
        std::copy(b.begin() + q.p, b.begin() + q.p + 60, npc.record.begin());
        q.p += 60;
        const int commands = q.s16();
        for (int k = 0; k < commands; ++k) {
            const auto length = std::size_t(q.u8());
            q.need(length);
            npc.commands.emplace_back(b.begin() + q.p, b.begin() + q.p + length);
            q.p += length;
        }
        m.npcs.push_back(std::move(npc));
    }
    m.end = q.p;
    return m;
}

ChipSet parse_capk(const Bytes& capk, int tileset, int slot) {
    if (tileset < 0) fail("invalid_tileset");
    const auto start = be32(capk, std::size_t(tileset) << 2);
    if (start < 0) fail("invalid_capk");
    Cursor c{capk, std::size_t(start)};
    const int n = c.s16();
    ChipSet set;
    for (int i = 0; i < n; ++i) {
        const std::int32_t a = std::int32_t(std::uint32_t(c.u(4)));
        const std::int32_t bb = std::int32_t(c.u(3));
        const std::int32_t mid = (a & 261888) >> 8, hi = (a & 268173312) >> 18;
        set.tiles.push_back({i + (slot << 8), a & 0xFF, bb & 8388607, mid & 1, (mid & 6) >> 1, (mid & 120) >> 3,
                             (mid & 896) >> 7, hi & 63, (hi & 960) >> 6, a >> 28, (bb & 8388608) >> 23});
    }
    const int t0 = c.u8(), t1 = c.u8();
    set.trailer = {t0, t1 & 31, (t1 & 112) >> 5, n};
    return set;
}

std::vector<Member> chara_set_members(const Bytes& d) {
    // ffd.characters.parser._parse_chara_set_records via chara_set_users.
    std::vector<Member> out;
    if (d.size() < 6) return out;
    const auto start = std::uint32_t(be32(d, 0));
    if (start >= d.size() || start + 2 > d.size()) return out;
    std::size_t p = start;
    const unsigned count = d[p] << 8 | d[p + 1];
    p += 2;
    for (unsigned i = 0; i < count; ++i) {
        if (p >= d.size()) break;
        const std::size_t n = d[p];
        const std::size_t end = std::min(p + 1 + n, d.size());
        Member m;
        m.name = cp932_to_utf8(d.data() + p + 1, end - (p + 1));
        p = end;
        if (p + 50 > d.size()) break;
        p += 12;                                        // f173 f174, job level, 7 attrs, hand
        for (int k = 0; k < 5 && p + 2 <= d.size(); ++k) p += 2;
        p += 1;
        for (int k = 0; k < 6 && p + 2 <= d.size(); ++k) p += 2;
        if (p + 6 > d.size()) break;
        const int f186 = d[p], f187 = d[p + 1], f188 = d[p + 2];
        p += 6;
        m.sheet = f186;
        m.palette = f187 >= 128 ? f187 - 256 : f187;
        m.record = f188 >= 128 ? f188 - 256 : f188;
        out.push_back(std::move(m));
    }
    return out;
}

std::vector<std::pair<std::string, std::string>> field_names(const Chapter& chapter) {
    const auto& boot = chapter.require("boot_data.dat");
    const auto start = be32(boot, 56);
    if (start < 0) fail("invalid_names");
    Cursor c{boot, std::size_t(start)};
    const auto n = std::size_t(c.u(2));
    std::vector<std::string> flat;
    for (std::size_t i = 0; i < 2 * n && c.p < boot.size(); ++i) {
        // Python slicing tolerates a truncated final string.
        const auto len = std::size_t(boot[c.p]);
        const auto a = std::min(c.p + 1, boot.size()), z = std::min(c.p + 1 + len, boot.size());
        flat.push_back(cp932_to_utf8(boot.data() + a, z - a));
        c.p += 1 + len;
    }
    std::vector<std::pair<std::string, std::string>> out;
    for (std::size_t i = 0; i < flat.size(); i += 2)
        out.emplace_back(flat[i], i + 1 < flat.size() ? flat[i + 1] : std::string());
    return out;
}

std::vector<std::string> system_messages(const Bytes& b) {
    Cursor c{b, 0};
    const int n = c.s16();
    std::vector<std::string> out;
    for (int i = 0; i < n; ++i) {
        const auto len = std::size_t(c.u(2));
        const auto a = std::min(c.p, b.size()), z = std::min(c.p + len, b.size());
        out.push_back(cp932_to_utf8(b.data() + a, z - a));
        c.p += len;
    }
    return out;
}
} // namespace trainman::doja::assets
