#include "trainman/save.hpp"
#include "trainman/story.hpp"
#include <cstdio>
#include <iostream>
using namespace trainman;
using story::Event;
using story::Program;
using story::Runner;
using doja::Bytes;

static void need(bool valid, const char* what) {
    if (!valid) { std::cerr << "FAILED: " << what << '\n'; throw std::runtime_error(what); }
}
static Bytes s16b(int v) { return {std::uint8_t(v >> 8), std::uint8_t(v)}; }
static Bytes cat(std::initializer_list<Bytes> parts) { Bytes out; for (auto& p : parts) out.insert(out.end(), p.begin(), p.end()); return out; }
static Bytes s32b(int v) { return {std::uint8_t(v >> 24), std::uint8_t(v >> 16), std::uint8_t(v >> 8), std::uint8_t(v)}; }
// 0x6b bulk set: bank, one (index, value) pair.
static Bytes set_var(int bank, int index, int value) { return cat({{0x6b, std::uint8_t(bank), 1}, s16b(index), s32b(value)}); }
static Bytes call(int id, int entry) { return cat({{0x66, 0, 0}, s16b(id), s16b(entry)}); }
static Bytes wait_frames(int n) { return {0x32, std::uint8_t(n)}; }
// MapChange with every operand a direct value.
static Bytes map_change(int map, int x, int y, int dir, int mode) {
    return cat({{0x41, 0}, s16b(map), s16b(x), s16b(y), s16b(dir), s16b(mode)});
}
// ScriptIf: bank-2 variable `var` == value else jump `target` (target 3 = constant side: kind 9 returns the index).
static Bytes if_var_equals(int var, int value, int target) {
    return cat({{0x3d, 0}, {2, 3}, s16b(0), s16b(2), s32b(var), {2, 9}, s16b(0), s16b(0), s32b(value), s16b(0), s16b(target)});
}
static Event event(int id, int kind, std::vector<Bytes> commands, int x = 0, int y = 0, int w = 1, int h = 1) {
    Event e;
    e.id = id; e.kind = kind; e.commands = std::move(commands);
    e.record[0] = std::uint8_t(id >> 8); e.record[1] = std::uint8_t(id);
    e.record[2] = std::uint8_t(x); e.record[3] = std::uint8_t(y); e.record[4] = std::uint8_t(w); e.record[5] = std::uint8_t(h);
    e.record[8] = std::uint8_t(kind);
    return e;
}
static std::string no_text(int, const void*) { return std::string(); }
static std::string text_hook(int id, const void*) { return id == 7 ? "one\ntwo" : std::string(); }

static void run_until_idle(Runner& r, int limit = 600) {
    for (int i = 0; i < limit && !r.transition() && r.error().empty(); ++i) { r.tick(false); if (i > 1 && !r.busy()) break; }
}

int main() {
    try {
        // Calls, branches and MapChange through bank-2 variables.
        {
            Program p;
            p.map_events = {event(1, 4, {set_var(2, 0, 9), call(300, 0), 
                                         cat({{0x41, 0x1f}, s16b(0), s16b(1), s16b(2), s16b(3), s16b(4)}), {0x57}})};
            p.common_events = {event(300, 0, {set_var(2, 1, 5), set_var(2, 2, 6), set_var(2, 3, 2), set_var(2, 4, 1), {0x57}})};
            Runner r(p, no_text, nullptr);
            r.enter(0, 0, 0);
            run_until_idle(r);
            need(r.error().empty(), "no error in simple chain");
            need(r.transition() && r.transition()->map == 9 && r.transition()->x == 5 && r.transition()->y == 6 &&
                 r.transition()->direction == 2 && r.transition()->mode == 1, "indirect MapChange operands");
        }
        // ScriptIf jumps over a command when the comparison is false.
        {
            Program p;
            p.map_events = {event(1, 4, {set_var(2, 0, 3), if_var_equals(0, 4, 3), set_var(2, 5, 111), set_var(2, 6, 222), {0x57}})};
            Runner r(p, no_text, nullptr);
            r.enter(0, 0, 0);
            run_until_idle(r);
            need(r.state.variable(2, 5) == 0 && r.state.variable(2, 6) == 222, "ScriptIf false branch jumps");
            Program q;
            q.map_events = {event(1, 4, {set_var(2, 0, 4), if_var_equals(0, 4, 3), set_var(2, 5, 111), set_var(2, 6, 222), {0x57}})};
            Runner s(q, no_text, nullptr);
            s.enter(0, 0, 0);
            run_until_idle(s);
            need(s.state.variable(2, 5) == 111 && s.state.variable(2, 6) == 222, "ScriptIf true branch falls through");
        }
        // Waits take their frame count; WaitKey ends early on a key; text needs a key; presentation ops are counted.
        {
            Program p;
            p.map_events = {event(1, 4, {wait_frames(5), set_var(2, 0, 1), {0x57}})};
            Runner r(p, no_text, nullptr);
            r.enter(0, 0, 0);
            int ticks = 0;
            while ((ticks < 2 || r.busy()) && ticks < 100) { r.tick(false); ++ticks; }
            need(r.state.variable(2, 0) == 1 && ticks >= 5 && ticks <= 8, "WaitFrames 5 takes about five ticks");
            Program k;
            k.map_events = {event(1, 4, {cat({{0x67}, s32b(1000)}), set_var(2, 0, 1), {0x57}})};
            Runner rk(k, no_text, nullptr);
            rk.enter(0, 0, 0);
            for (int i = 0; i < 20; ++i) rk.tick(false);
            need(rk.state.variable(2, 0) == 0, "WaitKey holds without a key");
            rk.tick(true); rk.tick(false);
            need(rk.state.variable(2, 0) == 1, "WaitKey ends on a key");
            Program t;
            t.map_events = {event(1, 4, {cat({{0x01, 0, 7, 0, 0, 0, 2, 0}, {0}, {0, 0}, s16b(0), {0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}}), set_var(2, 0, 1), {0x25, 0}, {0x57}})};
            t.map_events[0].commands[0] = {0x01, 0, 7, 0, 0, 0, 1, 0, 8, 0, 8, 0, 100, 0, 1, 255, 255, 255, 0, 0, 0};
            need(t.map_events[0].commands[0].size() == 21, "sentence command size");
            Runner rt(t, text_hook, nullptr);
            rt.enter(0, 0, 0);
            for (int i = 0; i < 30; ++i) rt.tick(false);
            need(rt.state.variable(2, 0) == 0 && rt.boxes()[0].w[0] != 0 && rt.boxes()[0].lines.size() == 2, "text box waits for a key and keeps its lines");
            rt.tick(true);
            for (int i = 0; i < 4; ++i) rt.tick(false);
            need(rt.state.variable(2, 0) == 1, "text box closes after a key");
        }
        // Region events fire only while the player stands inside, once per entry.
        {
            Program p;
            p.map_events = {event(2, 7, {set_var(2, 0, 1), {0x57}}, 3, 3, 2, 1)};
            Runner away(p, no_text, nullptr);
            away.enter(0, 1, 1);
            for (int i = 0; i < 5; ++i) away.tick(false);
            need(away.state.variable(2, 0) == 0, "region idle outside");
            Runner inside(p, no_text, nullptr);
            inside.enter(0, 4, 3);
            for (int i = 0; i < 5; ++i) inside.tick(false);
            need(inside.state.variable(2, 0) == 1, "region fires inside");
        }
        // Unsupported opcodes block with an error and never produce a transition.
        {
            Program p;
            p.map_events = {event(1, 4, {{0x7f}, map_change(1, 0, 0, 0, 0)})};
            Runner r(p, no_text, nullptr);
            r.enter(0, 0, 0);
            run_until_idle(r);
            need(r.error() == "story_unsupported_opcode_127" && !r.transition(), "unknown opcode blocks");
            Program q;
            q.map_events = {event(1, 4, {call(999, 0)})};
            Runner s(q, no_text, nullptr);
            s.enter(0, 0, 0);
            run_until_idle(s);
            need(s.error() == "story_call_target_999", "missing call target blocks");
            Program loop;
            loop.map_events = {event(1, 4, {cat({{0x3f}, s16b(0)})})};
            Runner l(loop, no_text, nullptr);
            l.enter(0, 0, 0);
            run_until_idle(l);
            need(l.error() == "story_command_budget", "infinite jump hits the command budget");
        }
        // Fade: out to a colour and back, with wait.
        {
            Program p;
            p.map_events = {event(1, 4, {{0x2a, 0, 0, 0, 0, 0, 255, 4, 1}, set_var(2, 0, 1), {0x57}})};
            Runner r(p, no_text, nullptr);
            r.enter(0, 0, 0);
            int alpha = 0;
            r.tick(false);
            for (int i = 0; i < 3; ++i) r.tick(false);
            r.fade_argb(&alpha);
            need(alpha > 0 && r.state.variable(2, 0) == 0, "fade-out runs while the script waits");
            for (int i = 0; i < 10; ++i) r.tick(false);
            need(r.state.variable(2, 0) == 1, "script resumes after the fade");
        }
        // Save files: round trip, corruption, truncation, options.
        {
            save::Game g;
            g.chapter_crc = 0x12345678u; g.map = 500; g.x = 7; g.y = 9; g.facing = 2; g.steps = 41; g.ticks = 1234; g.saved_at = 1700000000;
            g.events.set_variable(2, 3, -77); g.events.control_flag(1, 5, 1); g.events.bank5_variables[1] = 9;
            const Bytes bytes = save::encode(g);
            const save::Game back = save::decode(bytes);
            need(back.chapter_crc == g.chapter_crc && back.map == 500 && back.x == 7 && back.y == 9 && back.facing == 2 &&
                 back.steps == 41 && back.ticks == 1234 && back.saved_at == 1700000000ull &&
                 back.events.variable(2, 3) == -77 && back.events.flag(1, 5) && back.events.bank5_variables[1] == 9, "save round trip");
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
            need(save::write_slot(dir, 1, g), "slot written");
            need(save::read_slot(dir, 1) && save::read_slot(dir, 1)->map == 500, "slot read back");
            need(!save::read_slot(dir, 0), "other slot still absent");
            g.map = 501;
            need(save::write_slot(dir, 1, g) && save::read_slot(dir, 1)->map == 501, "slot overwritten");
            { std::FILE* f = std::fopen(save::slot_path(dir, 2).string().c_str(), "wb"); std::fputs("junk", f); std::fclose(f); }
            bool damaged = false;
            need(!save::read_slot(dir, 2, &damaged) && damaged, "damaged slot reported");
            bool range = false;
            try { save::slot_path(dir, 3); } catch (const std::out_of_range&) { range = true; }
            need(range, "slot index range checked");
            save::Options o; o.window_scale = 3; o.fullscreen = true; o.show_help = false; o.language = 1;
            need(save::write_options(dir, o), "options written");
            const auto ob = save::read_options(dir);
            need(ob.window_scale == 3 && ob.fullscreen && !ob.show_help && ob.language == 1, "options round trip");
            std::filesystem::remove(dir / "options.ftopt");
            need(save::read_options(dir).show_help && save::read_options(dir).window_scale == 0, "default options when absent");
            std::filesystem::remove_all(dir);
        }
        std::cout << "story and save contracts passed\n";
    } catch (const std::exception&) { return 1; }
    return 0;
}
