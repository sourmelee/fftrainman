// Differential probe for contract doja/assets/native-decode-v1. Prints checksums of
// natively decoded resources; tools/trainman/verify_native_assets.py compares them with
// FFOracle. Output contains CRC32 values and counts only, never game content.
#include "trainman/mobile_assets.hpp"
#include "trainman/mobile_data.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>

namespace {
using namespace trainman::doja;
using namespace trainman::doja::assets;

std::uint32_t crc_text(const std::string& s) { return crc32(Bytes(s.begin(), s.end())); }
std::uint32_t crc_image(const Image& image) {
    Bytes raw;
    raw.reserve(image.pixels.size() * 4);
    for (auto px : image.pixels) {
        raw.push_back(std::uint8_t(px >> 16)); raw.push_back(std::uint8_t(px >> 8));
        raw.push_back(std::uint8_t(px)); raw.push_back(std::uint8_t(px >> 24));
    }
    return crc32(raw);
}
std::string image_value(const std::optional<Image>& image) {
    if (!image) return "null";
    std::ostringstream o;
    o << '[' << image->width << ',' << image->height << ',' << crc_image(*image) << ']';
    return o.str();
}
std::string placeholder(const std::string& tag, long n, const void*) { return "[" + tag + std::to_string(n) + "]"; }
std::string tag_value(const std::string& s) {
    try { return std::to_string(crc_text(expand_tags(s, placeholder, nullptr))); }
    catch (const std::exception&) { return "\"error\""; }
}
template <class F> std::string guarded(F f) {
    try { return f(); } catch (const std::exception& e) { return std::string("{\"error\":\"") + e.what() + "\"}"; }
}
std::string ints(const std::vector<int>& v) {
    std::ostringstream o;
    for (std::size_t i = 0; i < v.size(); ++i) o << (i ? "," : "") << v[i];
    return o.str();
}
std::string anim_signature(const Animation& a) {
    std::ostringstream o;
    o << "I" << ints(a.images) << "S";
    for (const auto& s : a.sprites) o << s.x << ',' << s.y << ',' << s.w << ',' << s.h << ',' << s.slot << ';';
    for (const auto& seq : a.anims) {
        o << "A" << seq.loop_from << ',' << seq.loop_to;
        for (const auto& f : seq.frames) {
            o << "F" << f.duration;
            for (const auto& p : f.parts)
                o << "P" << p.kind << ',' << p.x << ',' << p.y << ',' << p.sprite << ',' << p.attr << ',' << p.alpha
                  << ',' << p.w << ',' << p.h << ',' << int(p.r) << ',' << int(p.g) << ',' << int(p.b);
        }
    }
    return o.str();
}

void chapter_report(const Chapter& ch, std::ostream& out) {
    out << "{\"maps\":{";
    const auto directory = pack_directory(ch, 36);
    std::vector<std::pair<int, int>> tileset_slots;
    bool first = true;
    for (const auto& [id, loc] : directory) {
        out << (first ? "" : ",") << '"' << id << "\":";
        first = false;
        out << guarded([&] {
            const auto bytes = map_bytes(ch, id);
            if (bytes.empty()) return std::string("null");
            const auto m = parse_map(bytes);
            std::ostringstream o;
            o << "{\"name\":" << crc_text(m.name) << ",\"w\":" << m.width << ",\"h\":" << m.height
              << ",\"tilesets\":[" << m.tilesets[0] << ',' << m.tilesets[1] << "],\"palettes\":["
              << m.palettes[0] << ',' << m.palettes[1] << "],\"flags\":" << m.flags << ",\"flags_a\":" << m.flags_a
              << ",\"bgm\":" << m.bgm << ",\"entry\":[" << int(m.entry[0]) << ',' << int(m.entry[1]) << ','
              << int(m.entry[2]) << ',' << int(m.entry[3]) << "],\"layers\":[";
            for (int k = 0; k < 2; ++k) o << (k ? "," : "") << (m.layers[k].empty() ? std::string("null") : std::to_string(crc_text(ints(m.layers[k]))));
            o << "],\"attrs\":[";
            for (int k = 0; k < 2; ++k) o << (k ? "," : "") << (m.attributes[k].empty() ? std::string("null") : std::to_string(crc32(m.attributes[k])));
            std::ostringstream t;
            for (const auto& tr : m.triggers) t << tr.id << ',' << tr.type << ',' << tr.x0 << ',' << tr.y0 << ',' << tr.x1 << ',' << tr.y1 << ';';
            o << "],\"triggers\":" << crc_text(t.str()) << ",\"npcs\":[";
            for (std::size_t n = 0; n < m.npcs.size(); ++n) {
                Bytes all(m.npcs[n].record.begin(), m.npcs[n].record.end());
                for (const auto& c : m.npcs[n].commands) { all.push_back(std::uint8_t(c.size())); all.insert(all.end(), c.begin(), c.end()); }
                o << (n ? "," : "") << crc32(all);
            }
            o << "],\"end\":" << m.end << '}';
            for (int k = 0; k < 2; ++k) if (m.tilesets[k] >= 0) tileset_slots.emplace_back(m.tilesets[k], k);
            return o.str();
        });
    }
    out << "},\"capk\":{";
    std::sort(tileset_slots.begin(), tileset_slots.end());
    tileset_slots.erase(std::unique(tileset_slots.begin(), tileset_slots.end()), tileset_slots.end());
    first = true;
    for (const auto& [tileset, slot] : tileset_slots) {
        out << (first ? "" : ",") << '"' << tileset << ':' << slot << "\":";
        first = false;
        out << guarded([&] {
            const auto set = parse_capk(ch.require("capk.dat"), tileset, slot);
            std::ostringstream t;
            for (const auto& tile : set.tiles) { for (auto v : tile) t << v << ','; t << ';'; }
            for (auto v : set.trailer) t << v << ',';
            return std::to_string(crc_text(t.str()));
        });
    }
    out << "},\"tilesets\":{";
    first = true;
    for (const auto& [id, loc] : pack_directory(ch, 48)) {
        for (int pal = 0; pal < 6; ++pal) {
            out << (first ? "" : ",") << '"' << id << ':' << pal << "\":";
            first = false;
            out << guarded([&] { return image_value(tileset_image(ch, id, pal)); });
        }
    }
    out << "},\"packs\":{";
    first = true;
    for (const char* name : {"chpk.dat", "ene.dat", "bg.dat", "bip.dat", "feimg.dat", "img_etc.dat"}) {
        const auto* pack = ch.find(name);
        if (!pack) continue;
        out << (first ? "" : ",") << '"' << name << "\":{";
        first = false;
        const auto count = pack_entry_count(*pack);
        for (std::size_t e = 0; e < count; ++e) {
            out << (e ? "," : "") << '"' << e << "\":" << guarded([&] {
                std::ostringstream o;
                o << '[';
                for (int v = 0; v < 4; ++v) o << (v ? "," : "") << image_value(pack_entry_image(*pack, int(e), v));
                o << ']';
                return o.str();
            });
        }
        out << '}';
    }
    out << "},\"records\":[";
    const auto sec = ch.section(19);
    const std::size_t records = sec.size() >= 4 ? std::size_t(std::uint32_t(sec[0]) << 24 | sec[1] << 16 | sec[2] << 8 | sec[3]) / 4 : 0;
    for (std::size_t k = 0; k < records; ++k)
        out << (k ? "," : "") << guarded([&] { return std::to_string(crc_text(anim_signature(field_animation_record(ch, int(k))))); });
    out << "],\"members\":[";
    const auto members = chara_set_members(ch.require("chara_set.dat"));
    for (std::size_t i = 0; i < members.size(); ++i) {
        const auto& m = members[i];
        out << (i ? "," : "") << guarded([&] {
            std::ostringstream o;
            o << "{\"name\":" << crc_text(m.name) << ",\"sheet\":" << m.sheet << ",\"palette\":" << m.palette
              << ",\"record\":" << m.record << ",\"frames\":[";
            const auto anim = field_animation_record(ch, m.record);
            const auto sheet = pack_entry_image(ch.require("chpk.dat"), m.sheet, m.palette);
            if (!sheet) fail("member_sheet_missing");
            const std::map<int, const Image*> images{{0, &*sheet}};
            bool f = true;
            for (int a = 1; a < 9; ++a) for (int fr = 0; fr < 4; ++fr) {
                o << (f ? "" : ",") << crc_image(render_animation_frame(anim, images, a, fr, 16, 32, 32, 48));
                f = false;
            }
            o << "]}";
            return o.str();
        });
    }
    out << "],\"tables\":" << guarded([&] {
        const auto tables = trainman::mdata::read_tables(ch);
        std::ostringstream o;
        o << "{\"data_version\":" << tables.data_version;
        for (const char* name : {"items", "magic", "abilities", "commands", "jobs", "sec6", "monsters", "levels", "chapters"}) {
            o << ",\"" << name << "\":[";
            const auto sig = trainman::mdata::record_signatures(tables, name);
            for (std::size_t i = 0; i < sig.size(); ++i) o << (i ? "," : "") << sig[i];
            o << ']';
        }
        o << ",\"magic_tree\":" << trainman::doja::crc32(tables.magic_tree) << '}';
        return o.str();
    });
    out << ",\"names\":[";
    const auto names = field_names(ch);
    for (std::size_t i = 0; i < names.size(); ++i)
        out << (i ? "," : "") << '[' << crc_text(names[i].first) << ',' << crc_text(names[i].second) << ','
            << tag_value(names[i].first) << ',' << tag_value(names[i].second) << ']';
    out << "]}";
}
} // namespace

int main(int argc, char** argv) {
    try {
        const std::vector<std::string> args(argv + 1, argv + argc);
        if (args.size() == 2 && args[0] == "--sp") {
            const Chapter ch(read_scratchpad(read_local_file(std::filesystem::u8path(args[1]), scratchpad_limit)));
            std::cout << "{\"app_data_version\":" << unsigned(ch.app_data_version()) << ",\"chapter\":";
            chapter_report(ch, std::cout);
            std::cout << "}\n";
        } else if (args.size() == 2 && args[0] == "--jar") {
            const auto members = read_zip(read_local_file(std::filesystem::u8path(args[1]), 8 * 1024 * 1024));
            std::ostringstream pictures;
            bool found = false, first_picture = true;
            std::string sysmes;
            for (const auto& m : members) {
                const auto dot = m.name.rfind('.');
                const std::string ext = dot == std::string::npos ? "" : m.name.substr(dot);
                if (ext == ".gif" || ext == ".bmp") {
                    pictures << (first_picture ? "" : ",") << '"' << m.name << "\":" << guarded([&] {
                        const auto image = decode_indexed(m.data.data(), m.data.size());
                        return image_value(image ? std::optional<Image>(render_indexed(*image)) : std::nullopt);
                    });
                    first_picture = false;
                }
                if (m.name != "sysmes.dat") continue;
                found = true;
                const auto messages = system_messages(m.data);
                std::ostringstream o;
                for (std::size_t i = 0; i < messages.size(); ++i)
                    o << (i ? "," : "") << '[' << crc_text(messages[i]) << ',' << tag_value(messages[i]) << ']';
                sysmes = o.str();
            }
            if (!found) { std::cerr << "sysmes.dat missing\n"; return 1; }
            std::cout << "{\"sysmes\":[" << sysmes << "],\"pictures\":{" << pictures.str() << "}}\n";
            return 0;
        } else if (args.size() == 1 && args[0] == "--cp932") {
            // stdin: one hex string per line; stdout: CRC32 of the UTF-8 decoding per line.
            std::string line;
            while (std::getline(std::cin, line)) {
                Bytes raw;
                for (std::size_t i = 0; i + 1 < line.size(); i += 2) raw.push_back(std::uint8_t(std::stoul(line.substr(i, 2), nullptr, 16)));
                std::cout << crc_text(cp932_to_utf8(raw.data(), raw.size())) << '\n';
            }
        } else {
            std::cerr << "Use --sp CHAPTER.sp, --jar GAME.jar, or --cp932 < hex lines\n";
            return 2;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Asset probe failed: " << error.what() << '\n';
        return 1;
    }
}
