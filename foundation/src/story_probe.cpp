// Headless run of the Chapter start script. Prints counts, a CRC of the event banks and the
// final MapChange so tools/trainman/verify_story.py can compare with FFOracle. No game text.
#include "trainman/story.hpp"
#include <filesystem>
#include <iostream>

using namespace trainman;
int main(int argc, char** argv) {
    try {
        if (argc < 2) { std::cerr << "usage: trainman_story_probe Chapter.sp [map] [max_ticks] [key_every]\n"; return 2; }
        const doja::assets::Chapter chapter(doja::read_scratchpad(
            doja::read_local_file(std::filesystem::u8path(argv[1]), 800064)));
        const int map = argc > 2 ? std::atoi(argv[2]) : 0;
        const int max_ticks = argc > 3 ? std::atoi(argv[3]) : 4000;
        const int key_every = argc > 4 ? std::atoi(argv[4]) : 0;   // press confirm every N ticks (0 = never)
        const auto program = story::load_program(chapter, map);
        const auto messages = story::load_messages(chapter);
        story::Runner runner(program, story::message_text, &messages);
        runner.enter(0, program.entry[1], program.entry[2]);
        int tick = 0, text_ticks = 0;
        for (; tick < max_ticks && !runner.transition() && runner.error().empty(); ++tick) {
            runner.tick(key_every > 0 && tick % key_every == key_every - 1);
            if (runner.boxes()[0].w[0] || runner.boxes()[1].w[0]) ++text_ticks;
        }
        std::cout << "{\"map\":" << map << ",\"events\":" << program.map_events.size() << ",\"common\":"
                  << program.common_events.size() << ",\"ticks\":" << tick << ",\"executed\":" << runner.executed()
                  << ",\"error\":\"" << runner.error() << "\"";
        if (runner.transition()) {
            const auto& t = *runner.transition();
            std::cout << ",\"transition\":[" << t.map << ',' << t.x << ',' << t.y << ',' << t.direction << ',' << t.mode << ']';
        }
        std::cout << ",\"skipped\":{";
        bool first = true;
        for (const auto& [op, n] : runner.skipped()) { std::cout << (first ? "" : ",") << '"' << op << "\":" << n; first = false; }
        std::cout << "},\"vars2\":[";
        for (int i = 0; i < 9; ++i) std::cout << (i ? "," : "") << runner.state.variable(2, i);
        std::cout << "],\"vars0\":[";
        for (int i = 20; i < 25; ++i) std::cout << (i > 20 ? "," : "") << runner.state.variable(0, i);
        std::cout << "]}\n";
        return 0;
    } catch (const std::exception& e) { std::cout << "{\"error\":\"" << e.what() << "\"}\n"; return 1; }
}
