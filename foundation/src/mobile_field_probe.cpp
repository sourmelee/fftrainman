// Headless run of the Mobile field from a start map. Prints map changes, errors and counts;
// optionally writes frames as BMP. Diagnostic only: output contains no game text.
#include "trainman/mobile_field.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace trainman;
namespace {
void bmp(const std::filesystem::path& path, const doja::assets::Image& img) {
    std::ofstream out(path, std::ios::binary);
    const std::uint32_t w = img.width, h = img.height, size = 54 + w * h * 4;
    auto u32 = [&](std::uint32_t v) { out.put(char(v)); out.put(char(v >> 8)); out.put(char(v >> 16)); out.put(char(v >> 24)); };
    auto u16 = [&](std::uint16_t v) { out.put(char(v)); out.put(char(v >> 8)); };
    out.put('B'); out.put('M'); u32(size); u32(0); u32(54); u32(40); u32(w); u32(std::uint32_t(-std::int32_t(h)));
    u16(1); u16(32); u32(0); u32(w * h * 4); u32(2835); u32(2835); u32(0); u32(0);
    for (auto p : img.pixels) u32(p);
}
}
int main(int argc, char** argv) {
    if (argc < 4) { std::cerr << "usage: trainman_mobile_field_probe Chapter.sp game.jar font.ttf [map] [ticks] [key_every] [frames_dir] [frame_every]\n"; return 2; }
    try {
        const doja::assets::Chapter chapter(doja::read_scratchpad(doja::read_local_file(std::filesystem::u8path(argv[1]), 800064)));
        std::vector<std::string> sys;
        std::optional<doja::assets::Image> icon_all, btl_system;
        for (const auto& m : doja::read_zip(doja::read_local_file(std::filesystem::u8path(argv[2]), 8 << 20)))
            if (m.name == "sysmes.dat" && m.valid) sys = doja::assets::system_messages(m.data);
            else if (m.name == "icon_all.bmp" && m.valid) { if (auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) icon_all = doja::assets::render_indexed(*ix); }
            else if (m.name == "btl_system.bmp" && m.valid) { if (auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) btl_system = doja::assets::render_indexed(*ix); }
        const auto names = doja::assets::field_names(chapter);
        const field::PanelFont font(doja::read_local_file(std::filesystem::u8path(argv[3]), 8 << 20));
        const int map = argc > 4 ? std::atoi(argv[4]) : 0, ticks = argc > 5 ? std::atoi(argv[5]) : 3000;
        const int key_every = argc > 6 ? std::atoi(argv[6]) : 8;
        const std::filesystem::path frames = argc > 7 ? std::filesystem::u8path(argv[7]) : std::filesystem::path();
        const int frame_every = argc > 8 ? std::atoi(argv[8]) : 15;
        const bool skip_battles = std::getenv("TRAINMAN_SKIP_BATTLES") != nullptr;
        const char* pal_slots = std::getenv("TRAINMAN_PALETTE_SLOTS");
        mfield::Field fld(chapter, [&](int bank, int id) {
            mfield::Text t;
            if (bank == 0 && id >= 0 && std::size_t(id) < names.size()) { t.text = names[std::size_t(id)].first; t.speaker = names[std::size_t(id)].second; }
            else if (bank == 1 && id >= 0 && std::size_t(id) < sys.size()) t.text = sys[std::size_t(id)];
            return t;
        }, 1);
        fld.new_game();
        fld.set_images({icon_all ? &*icon_all : nullptr, btl_system ? &*btl_system : nullptr, &sys});
        // TRAINMAN_FIELD_INPUT: one line per update of the original's run (verify_field.py):
        // "k held pressed repeat [name <member> <utf-8>] [end <kind> <flags>] [party ...]"; the
        // observed state goes to TRAINMAN_FIELD_OBSERVE, a JSON object per update.
        if (const char* script = std::getenv("TRAINMAN_FIELD_INPUT")) {
            std::ifstream lines(script);
            std::ofstream observed(std::getenv("TRAINMAN_FIELD_OBSERVE"));
            const char* seed = std::getenv("TRAINMAN_FIELD_SEED");
            fld.rng() = doja::MobileRandom(std::int64_t(seed ? std::strtoull(seed, nullptr, 10) : 1));
            doja::assets::Image shot(240, 320, 0xFF000000u);
            const bool draw_all = std::getenv("TRAINMAN_FIELD_DRAW") != nullptr;
            std::string line;
            fld.request_map(map, -1, 0, 0, 0);
            if (!frames.empty()) std::filesystem::create_directories(frames);
            while (std::getline(lines, line)) {
                std::istringstream ls(line);
                mfield::Input in;
                int k = 0, shoot = 0;
                ls >> k >> in.held >> in.pressed >> in.repeat >> shoot;
                std::string word;
                while (ls >> word) {
                    if (word == "goto") { int m = 0, L = 0, x = 0, y = 0, d = 0; ls >> m >> L >> x >> y >> d; fld.request_map(m, L, x, y, d); }
                    else if (word == "seed") { std::int64_t v = 0; ls >> v; fld.rng() = doja::MobileRandom(v); }
                    else if (word == "bgm") { int v = 0; ls >> v; fld.bgm_playing = v != 0; }
                    else if (word == "name") { int member = 0; std::string n; ls >> member >> n; fld.party.members.at(std::size_t(member)).name = n; }
                    else if (word == "var") { int b = 0, i = 0, v = 0; ls >> b >> i >> v; fld.state.set_variable(b, i, v); }
                    else if (word == "flag") { int b = 0, i = 0, v = 0; ls >> b >> i >> v; fld.state.control_flag(b, i, v); }
                }
                if (fld.ui_request()) { if (fld.ui_request()->kind == mfield::Field::battle) fld.finish_battle(0); else fld.finish_ui(); }
                const bool ok = fld.update(in);
                observed << "{\"k\":" << k;
                for (const auto& [name, values] : fld.observe()) {
                    observed << ",\"" << name << "\":[";
                    for (std::size_t i = 0; i < values.size(); ++i) observed << (i ? "," : "") << values[i];
                    observed << ']';
                }
                observed << ",\"error\":\"" << fld.error() << "\"}\n";
                fld.sound_requests.clear();
                if (draw_all) fld.draw(shot, font);                         // the canvas keeps its picture between frames
                if (shoot && !frames.empty()) {
                    char name[64]; std::snprintf(name, sizeof name, "n%05d.bmp", k);
                    bmp(frames / name, shot);
                }
                if (!ok) break;
            }
            std::cout << "updates " << fld.updates() << " map " << fld.map_id() << " error \"" << fld.error() << "\"\n";
            return fld.error().empty() ? 0 : 1;
        }
        fld.tracing = std::getenv("TRAINMAN_FIELD_TRACE") != nullptr;
        fld.request_map(map, -1, 0, 0, 0);
        if (!frames.empty()) std::filesystem::create_directories(frames);
        doja::assets::Image screen(240, 320, 0xFF000000u);
        int last = -1;
        for (int t = 0; t < ticks; ++t) {
            mfield::Input in;
            if (key_every > 0 && t % key_every == key_every - 1) in.pressed = in.held = mfield::keys::confirm;
            if (fld.ui_request() && fld.ui_request()->kind == 1) {          // accept the default name
                std::cout << "tick " << t << " ui name_input member " << fld.ui_request()->member << '\n';
                fld.finish_name(fld.ui_request()->initial);
            } else if (fld.ui_request() && fld.ui_request()->kind == 2) {
                const auto& a = fld.ui_request()->args;
                std::cout << "tick " << t << " ui battle " << a[0] << ' ' << a[1] << ' ' << a[2] << ' ' << a[3] << ' ' << a[4] << ' ' << a[5] << ' ' << a[6]
                          << (skip_battles ? " (skipped: debug)" : " (stop)") << '\n';
                if (!skip_battles) break;
                fld.skip_battle();
            }
            if (!fld.update(in)) break;
            if (pal_slots) {                                                   // TRAINMAN_PALETTE_SLOTS: class_2 current palettes
                std::istringstream ls(pal_slots);
                int slot;
                while (ls >> slot) {
                    const auto& cur = fld.palette_bank().cur.at(std::size_t(slot));
                    std::cout << "pal " << t << ' ' << slot;
                    if (cur) for (int v : *cur) std::cout << ' ' << v;
                    std::cout << '\n';
                }
            }
            if (fld.map_id() != last) {
                last = fld.map_id();
                std::cout << "tick " << t << " map " << last << " player " << fld.player().w[3] << ',' << fld.player().w[4]
                          << " layer " << fld.player().w[2] << " view3d " << fld.view3d() << '\n';
            }
            if (!frames.empty() && t % frame_every == 0) {
                fld.draw(screen, font);
                char name[64]; std::snprintf(name, sizeof name, "f%05d_m%d.bmp", t, fld.map_id());
                bmp(frames / name, screen);
            }
        }
        if (fld.tracing) for (const auto& s : fld.trace) std::cerr << s << '\n';
        std::cout << "updates " << fld.updates() << " executed " << fld.executed() << " map " << fld.map_id()
                  << " view3d " << fld.view3d() << " error \"" << fld.error() << "\" skipped";
        for (const auto& [op, n] : fld.skipped()) std::printf(" %02x:%u", op, n);
        std::cout << '\n';
        return fld.error().empty() ? 0 : 1;
    } catch (const std::exception& e) { std::cout << "error " << e.what() << '\n'; return 1; }
}
