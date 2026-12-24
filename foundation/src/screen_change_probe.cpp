// trainman_screen_change_probe NEXT OUT IN
// Prints the screen change (class_20.method_1013) frame by frame as JSON lines: the registers as
// they stand when the frame is painted, whether the frame asked for the next state, and the
// cover's fills in drawing order [x, y, w, h, argb]. The first line is the frame of the call.
#include "trainman/mobile_screen_change.hpp"
#include <cstdlib>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 4) { std::cerr << "usage: trainman_screen_change_probe NEXT OUT IN\n"; return 2; }
    trainman::mui::ScreenChange c;
    const bool shown = c.start(std::atoi(argv[1]), std::atoi(argv[2]), std::atoi(argv[3]));
    if (!shown) { std::cout << "{\"shown\":false}\n"; return 0; }
    for (int frame = 0; frame < 64; ++frame) {
        if (frame && !c.update() && !c.active()) { std::cout << "{\"frame\":" << frame << ",\"f905\":0}\n"; break; }
        std::cout << "{\"frame\":" << frame << ",\"f905\":1,\"f906\":" << c.f906 << ",\"f907\":" << c.f907 << ",\"f909\":" << c.f909
                  << ",\"f910\":" << c.f910 << ",\"f1027\":" << c.f1027 << ",\"switched\":" << (c.switched() ? 1 : 0) << ",\"fills\":[";
        bool first = true;
        for (const auto& f : c.fills()) {
            std::cout << (first ? "" : ",") << '[' << f.x << ',' << f.y << ',' << f.w << ',' << f.h << ',' << f.argb << ']';
            first = false;
        }
        std::cout << "]}\n";
    }
    return 0;
}
