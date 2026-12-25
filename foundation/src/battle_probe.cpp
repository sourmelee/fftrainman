// trainman_battle_probe CHAPTER.sp STATE.txt FRAMES OUT_PREFIX [JAR]: rebuild a battle from a
// state dump (party members by research-decompile field, slots, speeds, RNG seed, the start
// operands), run it FRAMES frames and write each frame as OUT_PREFIX_NN.ppm plus a summary of
// the actors after setup. The dump comes from the original jar under the JVM oracle
// (tools/trainman/verify_battle.py); this probe only reads its arguments and writes OUT_PREFIX*.
#include "trainman/language.hpp"
#include "trainman/mobile_battle.hpp"
#include "trainman/mobile_audio.hpp"
#include "trainman/mobile_sound.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <iostream>
#include <sstream>
#include <type_traits>

using namespace trainman;

namespace {
void set_member(mparty::MemberStatus& m, int field, const std::vector<long long>& v) {
    auto one = [&] { return v.empty() ? 0 : int(v[0]); };
    auto fill = [&](auto& arr) { for (std::size_t k = 0; k < arr.size() && k < v.size(); ++k) arr[k] = static_cast<std::remove_reference_t<decltype(arr[k])>>(v[k]); };
    switch (field) {
    case 172: m.id = one(); break; case 173: m.f173 = one(); break; case 174: m.side_mask = one(); break;
    case 175: m.hand = one(); break; case 176: m.job = one(); break; case 177: m.exp = one(); break;
    case 178: m.hp_bonus = one(); break; case 179: m.mp_bonus = one(); break; case 180: fill(m.flat); break;
    case 181: fill(m.equip); break; case 182: m.equip_lock = one(); break; case 183: fill(m.magic_bits); break;
    case 184: fill(m.ability_bits); break; case 185: m.ability_selection = one(); break;
    case 186: m.sheet = one(); break; case 187: m.palette = one(); break; case 188: m.record = one(); break;
    case 189: m.gfx_base = one(); break; case 190: m.gfx_palette = one(); break; case 191: m.chara_flags = one(); break;
    case 192: m.custom_gfx = one() != 0; break; case 193: m.f193 = one(); break; case 194: m.f194 = one(); break;
    case 195: m.f195 = one(); break; case 196: m.hero = one(); break; case 197: fill(m.job_level); break;
    case 198: fill(m.job_cap); break; case 199: fill(m.job_points); break; case 200: m.level = one(); break;
    case 201: m.hp = one(); break; case 202: m.mp = one(); break; case 203: m.condition = one(); break;
    case 204: m.f204 = one(); break; case 205: m.f205 = one(); break; case 206: m.f206 = one(); break;
    case 207: m.f207 = one(); break; case 208: m.row = one(); break; case 209: fill(m.mods); break;
    case 210: fill(m.f210); break; case 211: fill(m.f211); break; case 212: fill(m.totals); break;
    case 213: fill(m.f213); break; case 214: fill(m.f214); break; case 215: fill(m.f215); break;
    case 216: fill(m.f216); break; case 217: fill(m.f217); break; case 218: fill(m.f218); break;
    case 219: fill(m.f219); break; case 220: fill(m.f220); break; case 221: fill(m.f221); break;
    case 222: fill(m.f222); break; case 223: m.f223 = one(); break; case 224: m.f224 = one(); break;
    case 225: m.f225 = one(); break; case 226: fill(m.f226); break; case 227: fill(m.f227); break;
    case 228: fill(m.f228); break; case 229: m.f229 = one(); break; case 230: fill(m.f230); break;
    case 231: m.f231 = one(); break; case 232: fill(m.f232); break; case 233: m.f233 = one(); break;
    case 234: fill(m.f234); break; case 235: m.f235 = one(); break; case 236: fill(m.f236); break;
    case 237: m.f237 = one(); break; case 238: fill(m.f238); break; case 239: fill(m.f239); break;
    case 240: fill(m.f240); break;
    default: break;
    }
}
std::string unhex(const std::string& h) {
    std::string s;
    for (std::size_t k = 0; k + 1 < h.size(); k += 2) s.push_back(char(std::stoi(h.substr(k, 2), nullptr, 16)));
    return s;
}
void write_ppm(const doja::assets::Image& img, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << img.width << ' ' << img.height << "\n255\n";
    for (const std::uint32_t p : img.pixels) { const char c[3] = {char((p >> 16) & 255), char((p >> 8) & 255), char(p & 255)}; out.write(c, 3); }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) { std::cerr << "usage: trainman_battle_probe CHAPTER.sp STATE.txt FRAMES OUT_PREFIX [JAR] [FONT]\n"; return 2; }
    try {
        const doja::assets::Chapter ch(doja::read_scratchpad(doja::read_local_file(std::filesystem::u8path(argv[1]), doja::scratchpad_limit)));
        auto tables = mdata::read_tables(ch);
        mparty::GameState g;
        int return_mode = 2;
        std::uint32_t held = 0;
        std::int64_t seed = 0;
        std::array<int, 6> start{};
        std::map<int, std::uint32_t> keys;                                     // key <frame> <pressed mask>
        // class_1 against a recording presenter with the JVM oracle's completion policy (Host:
        // BGM never, jingles after 45 frames, sound effects after 1), delivered at the frame start.
        struct Recorder : msound::Presenter {
            doja::SoundBanks banks{};
            std::array<int, 3> remaining{-1, -1, -1};
            std::string events;
            bool play(int c, int b, int s, int) override {
                events += " play," + std::to_string(c) + "," + std::to_string(b) + "," + std::to_string(s);
                static const int after[3] = {-1, 45, 1};
                remaining[std::size_t(c)] = after[b];
                return true;
            }
            void stop(int c) override { events += " stop," + std::to_string(c); remaining[std::size_t(c)] = -1; }
            void set_volume(int, int) override {}
            int slots(int b) const override { return int(banks[std::size_t(b)].size()); }
            bool has_sound(int b, int s) const override { return banks[std::size_t(b)][std::size_t(s)].size > 0; }
        } rec;
        msound::Sound sound(&rec);
        auto snd_field = [&](int k, const std::vector<long long>& v) {
            auto arr = [&](auto& a) { for (std::size_t i = 0; i < a.size() && i < v.size(); ++i) a[i] = std::remove_reference_t<decltype(a[0])>(v[i]); };
            switch (k) {
            case 9: arr(sound.requested_); break; case 10: arr(sound.bank_); break; case 11: arr(sound.id_); break;
            case 12: sound.pending_volume_ = int(v.at(0)); break; case 13: arr(sound.volume_); break;
            case 14: sound.current_bgm_ = int(v.at(0)); break; case 15: sound.fade_ = int(v.at(0)); break;
            case 16: sound.fade_t_ = int(v.at(0)); break; case 17: sound.fade_len_ = int(v.at(0)); break;
            case 18: arr(sound.playing_); break; case 19: arr(sound.started_); break;
            case 20: arr(sound.frames_); break; case 21: arr(sound.last_id_); break;
            default: break;
            }
        };
        std::map<int, std::vector<std::array<int, 3>>> pokes;   // frame -> (actor, field, value)
        std::ifstream in(argv[2]);
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream ls(line);
            std::string tag; ls >> tag;
            if (tag == "seed") ls >> seed;
            else if (tag == "speed") ls >> g.battle_speed >> g.message_speed;
            else if (tag == "side") ls >> g.side;
            else if (tag == "slots") { int s; ls >> s; for (auto& v : g.slots[std::size_t(s)]) ls >> v; }
            else if (tag == "caps") ls >> g.max_level >> g.max_job_level;
            else if (tag == "opts") ls >> g.f974 >> g.f977;
            else if (tag == "gil") ls >> g.gil[0] >> g.gil[1] >> g.f986 >> g.item_side;
            else if (tag == "mode") ls >> return_mode;
            else if (tag == "held") ls >> held;                                // the keypad mask held through the battle
            else if (tag == "order") {
                int s; ls >> s; std::string kv;
                while (ls >> kv) { const auto eq = kv.find('='); g.item_order.at(std::size_t(s)).at(std::size_t(std::stoi(kv.substr(0, eq)))) = std::stoi(kv.substr(eq + 1)); }
            }
            else if (tag == "bag") {
                int s; ls >> s; std::string kv;
                while (ls >> kv) { const auto eq = kv.find('='); g.items.at(std::size_t(s)).at(std::size_t(std::stoi(kv.substr(0, eq)))) = std::stoi(kv.substr(eq + 1)); }
            }
            else if (tag == "key") { int f; std::uint32_t m; ls >> f >> m; keys[f] = m; }
            else if (tag == "poke") { int f, k, n, v; ls >> f >> k >> n >> v; pokes[f].push_back({k, n, v}); }
            else if (tag == "name") { int m; std::string h; ls >> m >> h; g.members.at(std::size_t(m)).name = unhex(h); }
            else if (tag == "mf") {
                int m, f; ls >> m >> f;
                std::vector<long long> v; long long x;
                while (ls >> x) v.push_back(x);
                set_member(g.members.at(std::size_t(m)), f, v);
            } else if (tag == "snd") {
                int k; ls >> k; std::vector<long long> v; long long x;
                while (ls >> x) v.push_back(x);
                snd_field(k, v);
            } else if (tag == "pres") {
                int port, has, rem; ls >> port >> has >> rem;
                if (port >= 0 && port < 3) { sound.resource_[std::size_t(port)] = has != 0; rec.remaining[std::size_t(port)] = rem; }
            } else if (tag == "start") for (auto& v : start) ls >> v;
        }
        doja::MobileRandom rng(seed);
        (void)0;
        std::optional<doja::assets::Image> icon_all, btl_system;
        std::vector<std::string> sysmes;
        if (argc > 5)
            for (const auto& m : doja::read_zip(doja::read_local_file(std::filesystem::u8path(argv[5]), 8 << 20))) {
                if (!m.valid) continue;
                if (m.name == "icon_all.bmp") if (auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) icon_all = doja::assets::render_indexed(*ix);
                if (m.name == "sysmes.dat") sysmes = doja::assets::system_messages(m.data);
                if (m.name == "btl_system.bmp") if (auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) btl_system = doja::assets::render_indexed(*ix);
            }
        lang::from_environment(sysmes);
        mdata::translate(tables);
        const field::PanelFont font(doja::read_local_file(argc > 6 ? std::filesystem::u8path(argv[6]) : std::filesystem::path(TRAINMAN_SOURCE_FONT), 8 << 20));
        mbattle::Battle battle(ch, tables, g, rng, {icon_all ? &*icon_all : nullptr, btl_system ? &*btl_system : nullptr, &sysmes});
        battle.return_mode = return_mode;
        battle.begin(start[0], start[1], start[2], start[3], start[4], start[5]);
        doja::assets::Image screen(240, 320, 0xFF000000u);
        const int frames = std::stoi(argv[3]);
        std::ofstream trace(std::string(argv[4]) + "_trace.txt");
        std::ofstream top(std::string(argv[4]) + "_top.txt");
        bool stop_dumped = false;
        std::ofstream vmtrace(std::string(argv[4]) + "_vmtrace.txt");
        std::ofstream sounds(std::string(argv[4]) + "_sound.txt");
        if (const doja::Bytes* snd = ch.find("snd.dat")) rec.banks = doja::read_sound_banks(*snd);
        for (int f = 0; f < frames; ++f) {
            for (int k = 0; k < 3; ++k)                                       // Host.deliverAudio
                if (rec.remaining[std::size_t(k)] > 0 && --rec.remaining[std::size_t(k)] == 0) { rec.remaining[std::size_t(k)] = -1; sound.media_event(k, 2); }
            for (const auto& pk : pokes[f])
                if (int* q = mbattle::actor_int(battle.actors.at(std::size_t(pk[0])), pk[1])) *q = pk[2];
            battle.update(keys.count(f) ? keys[f] : 0u, held);
            for (const auto& r : battle.sound_requests) {                     // class_1 calls, then method_33
                switch (r.first) {
                case 0: sound.request_bgm(r.second); break;
                case 1: sound.request_se(r.second); break;
                case 7: sound.request_se2(r.second); break;
                default: break;
                }
            }
            battle.sound_requests.clear();
            sound.frame();
            sounds << f << rec.events << '\n';
            rec.events.clear();
            battle.draw(screen, font);
            trace << f << " phase=" << battle.phase() << " stop=" << int(battle.stop()) << " ready=" << battle.ready_member()
                  << " rng=" << rng.draws() << " f670=" << battle.f670 << " f647=" << battle.f647;
            for (int k = 0; k < 13; ++k)
                if (battle.actors[std::size_t(k)].f683)
                    trace << " a" << k << "=" << battle.actors[std::size_t(k)].f768 << '/' << battle.actors[std::size_t(k)].f769 << ':' << battle.actors[std::size_t(k)].f723;
            for (const auto& u : battle.unported()) trace << " [" << u << ']';
            if (!battle.top_message().empty()) top << battle.top_message() << '\n';
            auto dump_vm = [&](std::ostream& v, int frame_no) {
                v << "frame " << frame_no << "\nrng " << rng.draws() << "\nc 641=" << battle.f641 << " 643=" << battle.f643 << " 644=" << battle.f644
                  << " 647=" << battle.f647 << " 648=" << battle.f648 << " 670=" << battle.f670 << " 671=" << battle.f671 << " 672=" << battle.f672 << '\n';
                v << "t 541=" << battle.f541 << " 578=" << battle.f578 << " 580=" << battle.f580 << " 592=" << battle.f592 << " 593=" << battle.f593 << " 595=" << battle.f595 << " 596=" << battle.f596
                  << " 609=" << battle.f609 << " 610=" << battle.f610 << " 611=" << battle.f611 << " 634=" << battle.f634 << " 636=" << battle.f636
                  << " 549=" << battle.phase() << " 554=" << battle.f554 << " 555=" << battle.f555 << " 557=" << battle.f557
                  << " 559=" << battle.f559 << " 562=" << battle.f562 << " 573=" << battle.f573 << " 574=" << battle.f574
                  << " 575=" << battle.f575 << " 577=" << battle.f577 << " 558i=" << (battle.f558 ? battle.f558->f684 : -1)
                  << " 576i=" << (battle.f576 ? battle.f576->f684 : -1) << " 568=" << battle.f568[0] << ',' << battle.f568[1] << ',' << battle.f568[2]
                  << " 545=" << battle.f545 << " 546=" << battle.f546 << " 547=" << battle.f547 << " 548=" << battle.f548
                  << " 550=" << battle.f550 << " 551=" << battle.f551 << " 552=" << battle.f552 << " 614=" << battle.f614
                  << " 615=" << battle.f615 << " 616=" << battle.f616 << " 624=" << battle.f624 << " 531=" << battle.f531
                  << " 533=" << battle.f533 << " 679=" << battle.f679 << " 898=" << (battle.finished() ? battle.next_mode() : 4)
                  << " labels=" << battle.labels.left << ',' << battle.labels.right << ',' << battle.volume_key();
                if (battle.phase() >= 3 || (battle.f557 >= 4 && battle.f557 <= 6)) {
                    v << " g999=" << g.gil[0] << ',' << g.gil[1];
                    for (int s = 0; s < 5; ++s) {
                        const int mid = g.member_at(s);
                        if (mid < 0) continue;
                        const auto& m = g.members[std::size_t(mid)];
                        v << " m" << s << '=' << m.exp << ',' << m.level << ',' << m.hp << ',' << m.mp << ',' << m.condition << ','
                          << (m.job < 20 ? m.job_level[std::size_t(m.job)] : 0) << ',' << (m.job < 20 ? m.job_points[std::size_t(m.job)] : 0);
                        for (int e : m.equip) v << ',' << e;
                    }
                    v << " bag=";
                    bool first = true;
                    for (int i = 0; i < 640; ++i)
                        if (const int n = g.items[std::size_t(g.item_side)][std::size_t(i)]) { v << (first ? "" : ",") << i << ',' << n; first = false; }
                    if (first) v << -1;
                }
                v << '\n';
                v << "649"; for (int x : battle.f649) v << ' ' << x; v << '\n';
                for (int k = 0; k <= battle.f670; ++k) { v << "673." << k; for (int x : battle.f673[std::size_t(k)].v) v << ' ' << x; v << '\n'; }
                v << "674"; for (int k = 0; k < 128; ++k) if (battle.f674[std::size_t(k)]) v << ' ' << k; v << '\n';
                v << "675"; for (int k = 0; k < 128; ++k) if (battle.f675[std::size_t(k)]) v << ' ' << k << '=' << battle.f675[std::size_t(k)]; v << '\n';
                for (int k = 0; k < 13; ++k) {
                    auto& a = battle.actors[std::size_t(k)];
                    if (!a.f683) continue;
                    v << "a" << k;
                    for (int n : {721, 722, 723, 724, 748, 756, 768, 771, 772, 773, 778, 779, 782, 797, 694, 696, 725, 726, 744, 745, 749, 750, 793, 794, 795, 800, 802})
                        if (int* p = mbattle::actor_int(a, n)) v << ' ' << n << '=' << *p;
                        else if (bool* b = mbattle::actor_bool(a, n)) v << ' ' << n << '=' << (*b ? 1 : 0);
                    v << " stack=";
                    for (int i = 0; i <= a.f797 && i < 8; ++i) {
                        if (i) v << '/';
                        const auto& row = a.f796[std::size_t(i)];
                        for (std::size_t j = 0; j < row.size(); ++j) v << (j ? "," : "") << row[j];
                    }
                    v << '\n';
                }
            };
            dump_vm(vmtrace, f);
            vmtrace << "end\n";
            if (battle.stop() != mbattle::Battle::Stop::none && !stop_dumped) {   // the VM at the stop (layer 2)
                stop_dumped = true;
                std::ofstream v(std::string(argv[4]) + "_vm.txt");
                // A command stop happens inside the frame's ATB work; an action stop happens before the frame
                // does anything (the jar would start method_739 there), so its state is the previous frame's.
                dump_vm(v, battle.stop() == mbattle::Battle::Stop::action ? f - 1 : f);   // action: the jar works on the stop frame; command and end (method_641) are done on it
            }
            trace << '\n';
            char name[32]; std::snprintf(name, sizeof name, "_%02d.ppm", f);
            if (!std::getenv("TRAINMAN_PROBE_NO_IMAGES")) write_ppm(screen, std::string(argv[4]) + name);   // set for sweeps
            if (f == 0) {
                std::ofstream s(std::string(argv[4]) + "_actors.txt");
                for (int k = 0; k < 13; ++k) {
                    auto& a = battle.actors[std::size_t(k)];
                    if (!a.f683) continue;
                    s << k;
                    for (int n : {683, 686, 687, 688, 689, 690, 691, 692, 693, 694, 695, 696, 697, 698, 699, 700, 701, 702, 703, 704, 705, 706, 707, 708,
                                  711, 712, 713, 714, 715, 716, 717, 718, 721, 722, 723, 724, 737, 738, 739, 740, 741, 742, 743, 744, 745, 768, 769, 800, 813, 814})
                        if (int* p = mbattle::actor_int(a, n)) s << ' ' << n << '=' << *p;
                        else if (bool* b = mbattle::actor_bool(a, n)) s << ' ' << n << '=' << (*b ? 1 : 0);
                    s << '\n';
                }
                s << "c 545=" << battle.f545 << " 546=" << battle.f546 << " 549=" << battle.phase() << " 605=" << battle.f605
                  << " 606=" << battle.f606 << " 607=" << battle.f607 << " 610=" << battle.f610 << " 611=" << battle.f611 << " 612=" << battle.f612
                  << " 613=" << battle.f613 << " 627=" << battle.f627 << " 628=" << battle.f628 << " 630=" << battle.f630 << " 631=" << battle.f631
                  << " rng=" << rng.draws() << '\n';
            }
        }
        {                                                                 // coverage: script ops and action kinds run
            std::ofstream cov(std::string(argv[4]) + "_coverage.txt");
            cov << "ops";
            for (int k = 0; k < 256; ++k) if (battle.ops_run[std::size_t(k)]) cov << ' ' << k << ':' << battle.ops_run[std::size_t(k)];
            cov << "\nkinds";
            for (int k = 0; k < 64; ++k) if (battle.kinds_run[std::size_t(k)]) cov << ' ' << k << ':' << battle.kinds_run[std::size_t(k)];
            cov << '\n';
            for (int k = 0; k < 5; ++k) {
                const auto& ac = battle.actors[std::size_t(k)];
                if (!ac.f683) continue;
                cov << "commands a" << k;
                for (int c : ac.f764) if (c >= 0) cov << ' ' << c;
                cov << '\n';
            }
        }
        if (!battle.error().empty()) { std::cerr << "battle error: " << battle.error() << '\n'; return 1; }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
