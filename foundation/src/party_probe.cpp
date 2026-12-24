// trainman_party_probe CHAPTER.sp [--load IMAGE | --inherit IMAGE [IMAGE2]] [--raise]
// New Game party state (method_860 + method_932) as JSON; with --load the state after reading a
// save slot image (method_1091), with --inherit after starting the chapter from an earlier
// chapter's save (method_1099; --raise: then the recommended level). IMAGE is a 4,450-byte file or
// CHAPTER.sp:SLOT. Both also print the event banks, the slot's other values and the image the
// state is saved as (method_1090, hex). The JSON has
// members keyed by the research decompile's class_7 field names. Used by
// tools/trainman/verify_party.py against the original jar (FFOracle's JVM oracle).
#include "trainman/mobile_party.hpp"
#include "trainman/mobile_saves.hpp"
#include <cstdio>
#include <filesystem>
#include <iostream>

using namespace trainman;

namespace {
template <class A> void arr(std::ostream& o, const A& a, bool sign8 = false) {
    o << '[';
    bool first = true;
    for (auto v : a) { o << (first ? "" : ",") << (sign8 ? int(std::int8_t(v)) : int(v)); first = false; }
    o << ']';
}
void member(std::ostream& o, const mparty::MemberStatus& m) {
    o << "{\"field_172\":" << m.id << ",\"field_173\":" << m.f173 << ",\"field_174\":" << m.side_mask
      << ",\"field_175\":" << m.hand << ",\"field_176\":" << m.job << ",\"field_177\":" << m.exp
      << ",\"field_178\":" << m.hp_bonus << ",\"field_179\":" << m.mp_bonus << ",\"field_180\":";
    arr(o, m.flat); o << ",\"field_181\":"; arr(o, m.equip);
    o << ",\"field_182\":" << m.equip_lock << ",\"field_183\":"; arr(o, m.magic_bits, true);
    o << ",\"field_184\":"; arr(o, m.ability_bits, true);
    o << ",\"field_185\":" << m.ability_selection << ",\"field_186\":" << m.sheet << ",\"field_187\":" << m.palette
      << ",\"field_188\":" << m.record << ",\"field_189\":" << m.gfx_base << ",\"field_190\":" << m.gfx_palette
      << ",\"field_191\":" << m.chara_flags << ",\"field_192\":" << (m.custom_gfx ? "true" : "false")
      << ",\"field_193\":" << m.f193 << ",\"field_194\":" << m.f194 << ",\"field_195\":" << m.f195 << ",\"field_196\":" << m.hero << ",\"field_197\":";
    arr(o, m.job_level); o << ",\"field_198\":"; arr(o, m.job_cap); o << ",\"field_199\":"; arr(o, m.job_points);
    o << ",\"field_200\":" << m.level << ",\"field_201\":" << m.hp << ",\"field_202\":" << m.mp
      << ",\"field_203\":" << m.condition << ",\"field_204\":" << m.f204 << ",\"field_205\":" << m.f205
      << ",\"field_206\":" << m.f206 << ",\"field_207\":" << m.f207 << ",\"field_208\":" << m.row << ",\"field_209\":";
    arr(o, m.mods); o << ",\"field_210\":"; arr(o, m.f210); o << ",\"field_211\":"; arr(o, m.f211);
    o << ",\"field_212\":"; arr(o, m.totals);
    o << ",\"field_213\":"; arr(o, m.f213); o << ",\"field_214\":"; arr(o, m.f214); o << ",\"field_215\":"; arr(o, m.f215);
    o << ",\"field_216\":"; arr(o, m.f216); o << ",\"field_217\":"; arr(o, m.f217); o << ",\"field_218\":"; arr(o, m.f218);
    o << ",\"field_219\":"; arr(o, m.f219); o << ",\"field_220\":"; arr(o, m.f220); o << ",\"field_221\":"; arr(o, m.f221);
    o << ",\"field_222\":"; arr(o, m.f222);
    o << ",\"field_223\":" << m.f223 << ",\"field_224\":" << m.f224 << ",\"field_225\":" << m.f225 << ",\"field_226\":";
    arr(o, m.f226); o << ",\"field_227\":"; arr(o, m.f227); o << ",\"field_228\":"; arr(o, m.f228, true);
    o << ",\"field_229\":" << m.f229 << ",\"field_230\":"; arr(o, m.f230);
    o << ",\"field_231\":" << m.f231 << ",\"field_232\":"; arr(o, m.f232);
    o << ",\"field_233\":" << m.f233 << ",\"field_234\":"; arr(o, m.f234);
    o << ",\"field_235\":" << m.f235 << ",\"field_236\":"; arr(o, m.f236);
    o << ",\"field_237\":" << m.f237 << ",\"field_238\":"; arr(o, m.f238); o << ",\"field_239\":"; arr(o, m.f239);
    o << ",\"field_240\":"; arr(o, m.f240);
    o << ",\"field_171\":\"";
    for (unsigned char c : m.name) {
        if (c == '"' || c == '\\') o << '\\';
        o << c;
    }
    o << "\"}";
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: trainman_party_probe CHAPTER.sp [--load IMAGE | --inherit IMAGE [IMAGE2]] [--raise]\n"; return 2; }
    try {
        const doja::assets::Chapter ch(doja::read_scratchpad(doja::read_local_file(std::filesystem::u8path(argv[1]), doja::scratchpad_limit)));
        const auto tables = mdata::read_tables(ch);
        if (ch.chapter_id() >= tables.chapters.size()) { std::cerr << "chapter id out of range\n"; return 1; }
        mparty::GameState g;
        mparty::Progression p(tables, g);
        p.new_game(ch.require("chara_set.dat"), tables.chapters[ch.chapter_id()], ch.chapter_id());
        bool load = false, raise = false;
        std::vector<doja::Bytes> images;
        for (int i = 2; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--load") { load = true; continue; }
            if (a == "--inherit") continue;
            if (a == "--raise") { raise = true; continue; }
            const auto c = a.rfind(".sp:");
            images.push_back(c == std::string::npos ? doja::read_local_file(std::filesystem::u8path(a), 4450)
                                                    : msave::slot_image(doja::read_local_file(std::filesystem::u8path(a.substr(0, c + 3)), 800064), std::atoi(a.c_str() + c + 4)));
        }
        field::EventState events;
        msave::Slot slot;
        if (!images.empty()) {
            const bool ok = load ? msave::load(images[0], tables, ch.chapter_id(), g, events, slot) : msave::inherit(images, ch, tables, g, events, slot);
            if (!ok) { std::cout << "{\"ret\":false}\n"; return 0; }
            if (raise) msave::raise_level(images, tables, ch.chapter_id(), g);
        }
        std::cout << "{\"members\":[";
        for (int i = 0; i < 20; ++i) { if (i) std::cout << ','; member(std::cout, g.members[std::size_t(i)]); }
        std::cout << "],\"state\":{\"slots\":[";
        arr(std::cout, g.slots[0]); std::cout << ','; arr(std::cout, g.slots[1]);
        std::cout << "],\"side\":" << g.side << ",\"item_side\":" << g.item_side << ",\"count\":" << g.member_count
                  << ",\"unlocked\":"; arr(std::cout, g.unlocked_jobs, true);
        std::cout << ",\"memory\":"; arr(std::cout, g.memory_pool);
        std::cout << ",\"gil\":"; arr(std::cout, g.gil);
        std::cout << ",\"f984\":" << g.max_level << ",\"f985\":" << g.max_job_level << ",\"f986\":" << g.f986;
        if (!images.empty()) {
            const auto rows = [](const char* name, const auto& a, bool sign8) { std::cout << ",\"" << name << "\":["; arr(std::cout, a[0], sign8); std::cout << ','; arr(std::cout, a[1], sign8); std::cout << ']'; };
            rows("items", g.items, false); rows("order", g.item_order, false);
            rows("magic", g.side_magic, true); rows("abilities", g.side_abilities, true);
            std::cout << ",\"f1005\":"; arr(std::cout, g.f1005, true);
            std::cout << ",\"options\":[" << g.f974 << ',' << g.battle_speed << ',' << g.message_speed << ',' << g.f977 << ',' << g.f978 << ']'
                      << ",\"chapters\":[" << events.bank5_variables[0] << ',' << events.bank5_variables[1] << ',' << slot.f989 << ',' << int(std::int32_t(events.bank5_flags)) << ',' << slot.played << ']'
                      << ",\"flags\":[";
            for (int b = 1; b < 5; ++b) { if (b > 1) std::cout << ','; arr(std::cout, events.flags[std::size_t(b)]); }
            std::cout << "],\"variables\":[";
            for (int b : {1, 3, 4}) { if (b > 1) std::cout << ','; arr(std::cout, events.variables[std::size_t(b)]); }
            std::cout << "],\"timer\":[" << slot.timer_flags << ',' << slot.timer << "],\"dungeon\":"; arr(std::cout, slot.dungeon);
            if (load) std::cout << ",\"map\":[" << slot.map << ',' << slot.layer << ',' << slot.x << ',' << slot.y << ',' << slot.dir << "],\"map_name\":\"" << slot.map_name
                                << "\",\"seconds\":" << slot.seconds << ",\"sound\":[" << slot.bgm << ',' << slot.ambient << ',' << slot.f298 << ']';
            std::cout << "},\"image\":\"";
            for (auto v : msave::save(tables, ch.chapter_id(), g, events, slot)) { char h[3]; std::snprintf(h, sizeof h, "%02x", v); std::cout << h; }
            std::cout << "\",\"offers\":" << (msave::offers_level(images, tables, ch.chapter_id()) ? "true" : "false") << "}\n";
        } else std::cout << "}}\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
