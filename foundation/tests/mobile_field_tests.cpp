// Contracts for the native Mobile field runtime (trainman::mfield) and the native save files.
// Every input is synthetic: a scratchpad built here with boot sections, two maps and a common
// event pack. Expected values are the rules read from class_10 (docs/trainman/
// MOBILE_FIELD_RUNTIME.md), not observations of retail data.
#include "trainman/mobile_field.hpp"
#include "trainman/save.hpp"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace trainman;
using doja::Bytes;

namespace {
void need(bool ok, const char* what) {
    if (!ok) { std::cerr << "FAILED: " << what << '\n'; throw std::runtime_error(what); }
}
void be16(Bytes& b, int v) { b.push_back(std::uint8_t(v >> 8)); b.push_back(std::uint8_t(v)); }
void be32(Bytes& b, std::int64_t v) { for (int s = 24; s >= 0; s -= 8) b.push_back(std::uint8_t(v >> s)); }
Bytes cat(std::initializer_list<Bytes> parts) { Bytes o; for (const auto& p : parts) o.insert(o.end(), p.begin(), p.end()); return o; }
Bytes s16(int v) { Bytes b; be16(b, v); return b; }
Bytes s32(std::int64_t v) { Bytes b; be32(b, v); return b; }

constexpr int player_id = 125, common_map = 900;

struct Npc { std::array<std::uint8_t, 60> rec{}; std::vector<Bytes> cmds; };
Npc event(int id, int kind, std::vector<Bytes> cmds, int x = 0, int y = 0, int w = 1, int h = 1) {
    Npc n;
    n.rec[0] = std::uint8_t(id >> 8); n.rec[1] = std::uint8_t(id);
    n.rec[2] = std::uint8_t(x); n.rec[3] = std::uint8_t(y); n.rec[4] = std::uint8_t(w); n.rec[5] = std::uint8_t(h);
    n.rec[7] = 1;                                          // a region / script event (no chara)
    n.rec[8] = std::uint8_t(kind);
    n.cmds = std::move(cmds);
    return n;
}
// Condition group 0: flag (bank, index) must equal `on`.
Npc when_flag(Npc n, int bank, int index, bool on) {
    n.rec[9] = 1; n.rec[10] = std::uint8_t(bank); n.rec[11] = std::uint8_t(index >> 8); n.rec[12] = std::uint8_t(index); n.rec[13] = on;
    return n;
}
Bytes map(int w, int h, std::array<int, 4> entry, const std::vector<Npc>& npcs, std::int32_t flags = 0) {
    Bytes b(34, 0);
    b[5] = b[6] = 0xFF;                                    // no tile sheets
    b[9] = std::uint8_t(w); b[10] = std::uint8_t(h);
    for (int i = 0; i < 4; ++i) b[std::size_t(24 + i)] = std::uint8_t(entry[std::size_t(i)]);
    for (int i = 0; i < 4; ++i) b[std::size_t(30 + i)] = std::uint8_t(flags >> (24 - 8 * i));
    b.push_back(0);                                        // empty name
    b.push_back(0);                                        // no area triggers
    const std::size_t npc_offset = b.size();
    for (int i = 0; i < 4; ++i) b[std::size_t(i)] = std::uint8_t((std::int64_t(npc_offset) - 4) >> (24 - 8 * i));
    b.push_back(std::uint8_t(npcs.size()));
    for (const auto& n : npcs) {
        b.insert(b.end(), n.rec.begin(), n.rec.end());
        be16(b, int(n.cmds.size()));
        for (const auto& c : n.cmds) { b.push_back(std::uint8_t(c.size())); b.insert(b.end(), c.begin(), c.end()); }
    }
    return b;
}
doja::assets::Chapter chapter(const std::vector<std::pair<int, Bytes>>& maps) {
    std::vector<Bytes> sections(21);
    // §9 pack directory: 4 skipped, w_count 1, w_id 2, w_size 2, one pack.
    Bytes dir{0, 0, 0, 0, 1, 2, 2, 1, std::uint8_t(maps.size())};
    Bytes pack;
    for (const auto& [id, data] : maps) { be16(dir, id); be16(dir, int(data.size())); pack.insert(pack.end(), data.begin(), data.end()); }
    sections[9] = dir;
    // §18 field constants (only the ones the runtime reads are non-zero).
    Bytes k(256, 0);
    auto put16 = [&](int at, int v) { k[std::size_t(at)] = std::uint8_t(v >> 8); k[std::size_t(at + 1)] = std::uint8_t(v); };
    k[11] = player_id; put16(12, 0x0F00);                  // movement filter event: none
    put16(136, 0); put16(138, 999); put16(140, common_map);
    k[50] = 4; k[51] = 4; for (int i = 54; i < 58; ++i) k[std::size_t(i)] = 7;
    k[63] = 4; for (int i = 65; i < 69; ++i) k[std::size_t(i)] = 3;
    for (int i = 73; i < 80; ++i) k[std::size_t(i)] = 16;
    k[87] = 10; k[88] = 10; k[104] = 1;
    k[107] = 1; k[108] = 4; k[109] = 9; k[111] = 3;
    k[153] = 0; k[154] = 90; k[155] = 90; put16(158, 0); put16(160, 8192); put16(162, 4096);
    sections[18] = k;
    // §19: one chara record (one 16 x 24 sprite, one one-frame animation).
    Bytes anim{0, 6, 0, 8, 0, 13, 1, 0, 1, 0, 0, 16, 24, 1, 0, 3, 1, 0, 0, 0, 5, 4, 0};
    sections[19] = cat({s32(8), s32(8 + std::int64_t(anim.size())), anim});
    sections[20] = {0, 2, 0, 1, 5, 9, 13, 0, 1, 2, 3, 0, 1, 1, 1, 1, 0, 0, 0, 0};
    Bytes boot;
    std::int64_t at = 4 * 22;
    for (const auto& s : sections) { be32(boot, at); at += std::int64_t(s.size()); }
    be32(boot, at);
    for (const auto& s : sections) boot.insert(boot.end(), s.begin(), s.end());
    doja::Scratchpad sp;
    sp.resources.push_back({"boot_data.dat", boot.size(), boot, true, {}});
    sp.resources.push_back({"mpk0.dat", pack.size(), pack, true, {}});
    return doja::assets::Chapter(std::move(sp));
}
// ---- commands ----
Bytes set_var(int bank, int index, int value) { return cat({{0x6b, std::uint8_t(bank), 1}, s16(index), s32(value)}); }
Bytes add_var(int bank, int index, int value) {          // 0x03: var += constant (target 9)
    return cat({{0x03, 9, 0}, s16(bank), s16(index), s16(1), s16(0), s16(0), s32(value)});
}
Bytes set_flag(int bank, int index, int on) { return cat({{0x04, 0}, s16(bank), s16(index), s16(on)}); }
Bytes wait_frames(int n) { return {0x32, std::uint8_t(n)}; }
Bytes call(int id, int entry) { return cat({{0x66, 0, 0}, s16(id), s16(entry)}); }
Bytes map_change(int map, int layer, int x, int y, int dir) { return cat({{0x41, 0}, s16(map), s16(layer), s16(x), s16(y), s16(dir)}); }
Bytes teleport_player(int x, int y) { return {0x20, 0x06, 0, player_id, 0, std::uint8_t(x), std::uint8_t(y), 0, 0}; }
// bits: 0x10 field text bank, 0x20 needs a key on each page, 0x40 the event waits.
Bytes message(int id, bool wait) { return cat({{0x00}, s16(id), {0, 0, std::uint8_t(0x30 | (wait ? 0x40 : 0)), 0}}); }
Bytes fade(int dir, int frames, bool wait) { return {0x2a, std::uint8_t(dir), 0, 0, 0, 0, 255, std::uint8_t(frames), std::uint8_t(wait)}; }
const Bytes end{0x57};

mfield::Field make(const doja::assets::Chapter& ch) {
    return mfield::Field(ch, [](int bank, int id) { return mfield::Text{bank == 0 && id == 7 ? "one\ntwo" : "", ""}; }, 1);
}
void run(mfield::Field& f, int updates, std::uint32_t pressed = 0) {
    for (int i = 0; i < updates; ++i) { mfield::Input in; in.pressed = in.held = pressed; if (!f.update(in)) break; }
}
} // namespace

int main() {
    try {
        // Autoruns (kind 4) restart whenever idle and their conditions pass (method_481).
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {event(0, 4, {add_var(2, 0, 1), end})})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 1);
            need(f.loaded() && f.map_id() == 1 && f.player().w[3] == 1 && f.player().w[4] == 1, "header entry places the player");
            run(f, 5);
            need(f.state.variable(2, 0) == 5 && f.error().empty(), "kind-4 autorun reruns once per update");
        }
        // A condition that the script clears stops the autorun.
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {add_var(2, 0, 1), set_flag(0, 3, 1), end}), 0, 3, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 6);
            need(f.state.variable(2, 0) == 1 && f.state.flag(0, 3), "self-disabling autorun runs once");
        }
        // class_1 calls from the scripts (0x34..0x38, 0x75) and the waits on the BGM (0x77).
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1),
                set_var(2, 5, 7),
                cat({{0x35, 0}, s16(12)}),                          // BGM 12
                cat({{0x35, 1}, s16(5)}),                           // BGM var(2, 5) = 7
                cat({{0x35, 0}, s16(60)}),                          // 60 >= 50: ignored
                cat({{0x36, 0}, s16(3)}),                           // sound effect 3
                cat({{0x75, 0}, s16(2)}),                           // jingle 2
                {0x34, 0, 0, 20},                                   // fade out over 20 frames (+ method_34)
                {0x37},                                             // stop the BGM
                {0x38},                                             // method_37(0)
                {0x77, 0},                                          // wait until the BGM ends (kind 22)
                set_var(2, 6, 1), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.bgm_playing = true;
            f.request_map(1, -1, 0, 0, 0);
            run(f, 3);
            std::string got;
            for (const auto& r : f.sound_requests) got += std::to_string(r.kind) + ":" + std::to_string(r.id) + ":" + std::to_string(r.frames) + " ";
            need(got == "5:0:0 0:12:0 0:7:0 1:3:0 2:2:0 3:0:20 4:0:0 0:0:0 1:0:0 ", "sound opcodes queue class_1 calls in order (method_29 at the map load first)");
            need(f.state.variable(2, 6) == 0, "0x77 waits while method_44 is true");
            f.bgm_playing = false;
            run(f, 2);
            need(f.state.variable(2, 6) == 1, "0x77 resumes once the BGM has ended");
        }
        // Operations with nothing to do go by; 0x40 goes to one of its places by chance; 0x18 with
        // member -1 empties a slot (method_288).
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), {0x0a}, {0x1c}, {0x44}, set_var(2, 0, -1),
                {0x18, 0x02, 1, 0, 1, 0, 0},                        // slot var(2, 1) = 0 := member var(2, 0) = -1
                {0x40, 3, 0, 7, 0, 9, 0, 11},
                add_var(2, 5, 1), end, add_var(2, 6, 1), end, add_var(2, 7, 1), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 3);
            if (!f.error().empty()) std::cerr << f.error() << '\n';
            need(f.error().empty() && f.state.variable(2, 5) + f.state.variable(2, 6) + f.state.variable(2, 7) == 1, "empty operations and the jump by chance");
        }
        // WaitFrames n resumes after n updates; calls run common events and return.
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), wait_frames(3), call(300, 1), set_var(2, 2, 7), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {event(300, 0, {set_var(2, 1, 99), set_var(2, 1, 5), end})})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 1);
            run(f, 3);
            need(f.state.variable(2, 1) == 0, "still waiting after 2 updates");
            run(f, 1);
            need(f.state.variable(2, 1) == 5 && f.state.variable(2, 2) == 7, "call at entry 1 skips the first command and returns");
        }
        // Two blocking autoruns: the second's frame is dropped while the first waits.
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), wait_frames(4), end}), 0, 1, false),
                                                                    event(1, 4, {add_var(2, 0, 1), end})})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 3);
            need(f.state.variable(2, 0) == 0, "a later blocking event does not run while an earlier one waits");
            run(f, 6);
            need(f.state.variable(2, 0) > 0, "it runs once the first has finished");
        }
        // MapChange operands are map, layer, x, y, direction; layer -1 uses the header entry.
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {event(0, 4, {map_change(2, 0, 3, 4, 2), end})})},
                                     {2, map(6, 6, {0, 5, 5, 1}, {})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 3);
            need(f.map_id() == 2 && f.player().w[3] == 3 && f.player().w[4] == 4 && f.player().w[23] == 2, "MapChange (map, layer, x, y, dir)");
            auto g = make(ch);
            g.request_map(2, -1, 9, 9, 0);
            run(g, 1);
            need(g.player().w[3] == 5 && g.player().w[4] == 5 && g.player().w[23] == 1, "layer -1 takes the header entry");
        }
        // Kind-7 regions fire while the player stands inside.
        {
            const auto ch = chapter({{1, map(8, 8, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), teleport_player(4, 4), end}), 0, 1, false),
                                                                    event(5, 7, {add_var(2, 3, 1), end}, 3, 3, 2, 2)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 2);
            need(f.player().w[3] == 4 && f.state.variable(2, 3) == 0, "region idle before the player arrives");
            run(f, 3);
            need(f.state.variable(2, 3) >= 2, "kind 7 fires on each update inside");
        }
        // A waiting message holds the event until a key closes it.
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), message(7, true), set_var(2, 4, 1), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 12);
            need(f.state.variable(2, 4) == 0 && f.event_mode() && !f.can_save(), "message waits; event mode; no saving");
            for (int i = 0; i < 6 && f.state.variable(2, 4) == 0; ++i) { run(f, 1, mfield::keys::confirm); run(f, 3); }
            need(f.state.variable(2, 4) == 1, "a key closes the message and resumes the event");
            run(f, 2);
            need(!f.event_mode() && f.can_save(), "back to free mode afterwards");
        }
        // A waiting fade resumes when it ends (trigger 4).
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), fade(0, 5, true), set_var(2, 5, 1), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 5);
            need(f.state.variable(2, 5) == 0, "fade still running");
            run(f, 4);
            need(f.state.variable(2, 5) == 1, "fade end resumes the event");
        }
        // Commands the runtime does not implement stop the field with a named error.
        {
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {event(0, 4, {{0x7f}, end})})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 3);
            need(f.error() == "opcode_0x7f_not_implemented", "unknown opcode blocks with its name");
        }
        // A sustained shake (envelope 1, 0 frames) never ends by itself; every map load clears it
        // (method_180 mode 65536 -> method_314), as on Chapter 1's Forest Path before battle 150.
        {
            const Bytes shake{0x2c, 1, 0, 0, 4, 3, 0, 1, 0, 7, 0};
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), shake, end}), 0, 1, false)})},
                                     {2, map(5, 5, {0, 1, 1, 0}, {})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            f.request_map(1, -1, 0, 0, 0);
            run(f, 40);
            need(f.shaking(), "a sustained shake keeps going");
            f.request_map(2, -1, 0, 0, 0);
            run(f, 1);
            need(!f.shaking() && f.error().empty(), "a map load clears the shake");
        }
        // Party (0x18), name input (0x6c) and battle (0x50) hand-offs.
        {
            const Bytes add_member{0x18, 0, 0, 3, 1, 0, 0};
            const Bytes name_input = cat({{0x6c}, s16(7), s16(7), {3, 0}});
            const Bytes battle = cat({{0x50}, {0}, s16(150), {0}, s16(0), {0}, s16(0), {0}, s16(2), {0}, s16(31), {0}, s16(18), {0}, s16(2)});
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), add_member, name_input, battle, set_var(2, 6, 1), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            for (auto& m : f.party.members) m.record = 0;
            f.party.members[3].name = "Default";
            f.request_map(1, -1, 0, 0, 0);
            run(f, 3);
            need(f.party.slots[0][0] == 3, "member 3 joins the first free slot");
            need(f.ui_request() && f.ui_request()->kind == 1 && f.ui_request()->member == 3, "name input requested");
            run(f, 5);
            need(f.ui_request() && f.state.variable(2, 6) == 0, "the field stays frozen during the menu");
            f.finish_name("Rain");
            need(f.party.members[3].name == "Rain", "the name is stored");
            run(f, 20);                                                     // back to the field, then 15 frames of transition
            need(f.ui_request() && f.ui_request()->kind == 2 && f.ui_request()->args[0] == 150 && f.ui_request()->args[4] == 31, "battle requested with its operands");
            f.state.set_variable(2, 6, 7);
            const int px = f.player().w[3], py = f.player().w[4];
            f.skip_battle();
            run(f, 3);                                                       // modes 262400, 266240, 65539: the keep reload
            need(f.state.variable(2, 6) == 0 && f.state.variable(0, 0) == 3 && f.map_id() == 1 && f.error().empty(),
                 "after a battle the map reloads with load mode 3 (bank 2 cleared, var0[const 39] = 3)");
            need(f.player().w[3] == px && f.player().w[4] == py, "the battle-return reload keeps the player where it was");
            run(f, 3);
            need(f.state.variable(2, 6) == 0 && !f.ui_request(), "the interrupted event does not resume (stacks cleared, as in the jar)");
        }
        // A yes / no question (0x3b), a cell patch (0x2f), the menu soft key and its lock (0x70).
        {
            const Bytes ask = cat({{0x3b}, s16(1), {0}, s16(4)});                 // "no" goes to command 4
            const Bytes patch = cat({{0x2f, 1, 1, 0, 0}, s16(0), s16(2), s16(3), s16(7)});
            const Bytes lock = cat({{0x70}, s16(0), s16(1)});
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), ask, set_var(2, 9, 1), end, set_var(2, 9, 2), patch, lock, end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto answer = [&](bool no) {
                auto f = make(ch);
                for (auto& m : f.party.members) m.record = 0;
                f.party.slots[0][0] = 0;
                f.request_map(1, -1, 0, 0, 0);
                run(f, 6);
                need(f.mode() == 131329 && f.state.variable(2, 9) == 0, "the field waits for the answer");
                mfield::Input in;
                if (no) { in.pressed = in.repeat = in.held = mfield::keys::down; f.update(in); }
                in.pressed = in.repeat = in.held = mfield::keys::confirm; f.update(in);
                run(f, 4);
                return f.state.variable(2, 9) * 10 + (f.menu_enabled() ? 1 : 0);
            };
            need(answer(false) == 11, "yes goes on with the next command");
            need(answer(true) == 20, "no jumps, and the script can lock the menu");
        }
        // Member HP/MP (0x10/0x11), condition repair (0x12 flag 8), full heal (0x13): method_487..491.
        {
            const Bytes hp_add = cat({{0x10, 0, 3}, s16(-30)});         // member 3, relative -30
            const Bytes mp_set = cat({{0x11, 2, 3}, s16(500)});          // member 3, absolute 500 (capped)
            const Bytes kill = cat({{0x12, 4 | 8, 3}, s16(128)});         // set dead with repair: HP 0
            const Bytes heal = Bytes{0x13, 0xFF};                          // everyone
            const auto ch = chapter({{1, map(5, 5, {0, 1, 1, 0}, {when_flag(event(0, 4, {set_flag(0, 1, 1), hp_add, mp_set,
                                     set_var(2, 7, 1), wait_frames(2), kill, set_var(2, 7, 2), wait_frames(2), heal, set_var(2, 7, 3), end}), 0, 1, false)})},
                                     {common_map, map(1, 1, {0, 0, 0, 0}, {})}});
            auto f = make(ch);
            for (auto& m : f.party.members) m.record = 0;
            auto& m = f.party.members[3];
            m.totals[0] = 100; m.totals[1] = 40; m.hp = 80; m.mp = 10; m.condition = 4;
            f.party.slots[0][1] = 3;
            f.request_map(1, -1, 0, 0, 0);
            for (int i = 0; i < 12 && f.state.variable(2, 7) < 1; ++i) run(f, 1);
            need(m.hp == 50 && m.mp == 40, "relative HP and capped absolute MP");
            for (int i = 0; i < 12 && f.state.variable(2, 7) < 2; ++i) run(f, 1);
            need(m.hp == 0 && (m.condition & 128) && !(m.condition & 4), "death with repair clears statuses and zeroes HP");
            for (int i = 0; i < 12 && f.state.variable(2, 7) < 3; ++i) run(f, 1);
            need(m.hp == 100 && m.mp == 40 && m.condition == 0 && f.error().empty(), "full heal revives and restores");
        }
        // Save files: v2 round trip, corruption, truncation, options.
        {
            save::Game g;
            g.chapter_crc = 0x12345678u; g.map = 500; g.layer = 1; g.x = 7; g.y = 9; g.facing = 2; g.ticks = 1234; g.saved_at = 1700000000;
            g.events.set_variable(2, 3, -77); g.events.control_flag(1, 5, 1); g.events.bank5_variables[1] = 9;
            g.party.gil = {300, 5}; g.party.side = 1; g.party.slots[1][2] = 7; g.dungeon = {1, 2, 3, 4};
            g.party.members[7].name = "レイン"; g.party.members[7].condition = 64; g.party.members[7].totals[0] = 321;
            g.party.members[7].magic_bits[3] = 0xA5; g.party.items[0][17] = 9; g.party.item_order[0][0] = 17;
            g.party.members[7].f232 = {5, -1, 0, 0, 0, 0}; g.party.member_count = 20;
            g.party.members[12].job = 25;                                    // guest jobs exceed 20 (Chapter1 members 8-18)
            const Bytes bytes = save::encode(g);
            const save::Game back = save::decode(bytes);
            need(back.chapter_crc == g.chapter_crc && back.map == 500 && back.layer == 1 && back.x == 7 && back.y == 9 && back.facing == 2 &&
                 back.ticks == 1234 && back.saved_at == 1700000000ull && back.events.variable(2, 3) == -77 && back.events.flag(1, 5) &&
                 back.events.bank5_variables[1] == 9 && back.party.gil[0] == 300 && back.party.gil[1] == 5 && back.party.side == 1 &&
                 back.party.slots[1][2] == 7 && back.party.members[7].name == "レイン" && back.party.members[7].condition == 64 &&
                 back.party.members[7].totals[0] == 321 && back.party.members[7].magic_bits[3] == 0xA5 &&
                 back.party.items[0][17] == 9 && back.party.item_order[0][0] == 17 && back.party.members[7].f232[1] == -1 &&
                 back.party.member_count == 20 && back.party.members[12].job == 25 && back.dungeon[3] == 4, "save v3 round trip (whole party state)");
            {
                save::Game bad_slot = g;
                bad_slot.party.slots[0][0] = 25;
                bool threw = false;
                try { save::decode(save::encode(bad_slot)); } catch (const std::exception&) { threw = true; }
                need(threw, "out-of-range party slot refused");
            }
            for (std::size_t i = 0; i < bytes.size(); i += 7) {
                Bytes bad = bytes; bad[i] ^= 0x40;
                bool threw = false;
                try { save::decode(bad); } catch (const std::exception&) { threw = true; }
                need(threw, "any flipped byte is rejected");
            }
            for (std::size_t n : {std::size_t(0), std::size_t(10), bytes.size() - 1}) {
                bool threw = false;
                try { save::decode(Bytes(bytes.begin(), bytes.begin() + long(n))); } catch (const std::exception&) { threw = true; }
                need(threw, "truncated save rejected");
            }
            const auto dir = std::filesystem::temp_directory_path() / "trainman_save_test";
            std::filesystem::remove_all(dir);
            need(!save::read_slot(dir, 0), "absent slot");
            need(save::write_slot(dir, 1, g) && save::read_slot(dir, 1) && save::read_slot(dir, 1)->map == 500, "slot written and read back");
            g.map = 501;
            need(save::write_slot(dir, 1, g) && save::read_slot(dir, 1)->map == 501, "slot overwritten");
            { std::FILE* fp = std::fopen(save::slot_path(dir, 2).string().c_str(), "wb"); std::fputs("junk", fp); std::fclose(fp); }
            bool damaged = false;
            need(!save::read_slot(dir, 2, &damaged) && damaged, "damaged slot reported");
            save::Options o; o.window_scale = 3; o.fullscreen = true; o.show_help = false; o.language = 1; o.volume = 1; o.soft_keys = false;
            need(save::write_options(dir, o), "options written");
            const auto ob = save::read_options(dir);
            need(ob.window_scale == 3 && ob.fullscreen && !ob.show_help && ob.language == 1 && ob.volume == 1 && !ob.soft_keys, "options round trip");
            {                                                               // options version 1 (no volume) still loads
                doja::Bytes v1 = {'F', 'T', 'O', 'P', 'T', '0', '0', '1', 0, 1, 2, 1, 0, 1};
                const std::uint32_t crc = doja::crc32(v1);
                for (int k = 3; k >= 0; --k) v1.push_back(std::uint8_t(crc >> (8 * k)));
                const auto old = save::decode_options(v1);
                need(old.window_scale == 2 && old.fullscreen && !old.show_help && old.language == 1 && old.volume == 2,
                     "options version 1 decodes with the jar's default volume");
            }
            std::filesystem::remove_all(dir);
        }
        std::cout << "mobile field and save contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
