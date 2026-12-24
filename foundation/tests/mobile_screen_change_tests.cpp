// Contracts of the screen change (class_20.method_1013): its timeline and its cover.
#include "trainman/mobile_screen_change.hpp"
#include "trainman/mobile_logo.hpp"
#include "trainman/soft_keys.hpp"
#include <string>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; } }
using trainman::mui::ScreenChange;
}

int main() {
    {   // both kinds none: nothing is shown
        ScreenChange c;
        check(!c.start(4, 3, 3), "3,3 is not shown");
        check(!c.active() && !c.update(), "3,3 stays idle");
    }
    {   // bars out, none in (title to field): 8 frozen frames, the state asked for in the eighth
        ScreenChange c;
        check(c.start(3, 0, 3), "0,3 starts");
        check(c.capture() && c.fills().empty(), "the frame of the call paints the state under no cover");
        int frozen = 0, asked = -1;
        for (int frame = 1; frame < 40 && c.update(); ++frame) { ++frozen; if (c.switched()) asked = frame; check(!c.capture(), "no capture while closing"); }
        check(frozen == 8 && asked == 8, "8 frozen frames, the state asked for in the last");
        check(!c.active(), "over in frame 9");
    }
    {   // bars out and in (to the title): 8 + 1 + 8 frozen frames, a capture in frame 9
        ScreenChange c;
        c.start(1, 0, 0);
        int frozen = 0, capture_at = -1, asked = 0;
        for (int frame = 1; frame < 40 && c.update(); ++frame) { ++frozen; if (c.capture()) capture_at = frame; if (c.switched()) ++asked; }
        check(frozen == 17 && capture_at == 9 && asked == 2, "17 frozen frames, the new state painted in frame 9");
    }
    {   // white fade both ways (logo to title): 6 + 1 + 6
        ScreenChange c;
        c.start(1, 1, 1);
        int frozen = 0;
        for (int frame = 1; frame < 40 && c.update(); ++frame) ++frozen;
        check(frozen == 13, "13 frozen frames");
    }
    {   // the bars' cover
        const auto closed = ScreenChange::cover(0, 8, 8, true);
        check(closed.size() >= 2 && closed[0].y == 80 && closed[0].h == 240 && closed[1].y == 0 && closed[1].h == 240 && closed[0].argb == 0xFF000000u,
              "closed: the lower bar first (priority 1), then the upper, 240 rows each");
        const auto half = ScreenChange::cover(0, 4, 8, true);                // bar = 4 * 40 - 80 = 80
        check(half[0].y == 240 && half[0].h == 80 && half[1].y == 0 && half[1].h == 80, "half way: 80 rows each");
        check(half[2].y == 80 && half[2].h == 2 && half[2].argb == 0xFF000000u && half[3].y == 240 && half[3].h == 2, "the soft edge starts whole at the bars");
        check(half.back().argb >> 24 == 255 / 40, "and ends at 1/40");
        const auto early = ScreenChange::cover(0, 1, 8, true);               // bar = -40: only edges inside the screen
        check(!early.empty() && early[0].y == 0 && early[0].h == 2 && early[0].argb >> 24 == (40 - 20) * 255 / 40, "frame 1: the edge enters at the top with shade 20/40");
        check(early[1].y == 2 && early[2].y == 318 && early[2].h == 2 && early[2].argb == early[1].argb, "the bottom edge enters one shade later");
        check(ScreenChange::cover(0, 0, 8, true).empty() && ScreenChange::cover(0, 8, 8, false).empty(), "nothing at the start of closing and the end of opening");
        check(ScreenChange::cover(0, 0, 8, false).size() == closed.size(), "opening starts closed");
    }
    {   // the fades
        const auto w = ScreenChange::cover(1, 3, 6, true);
        check(w.size() == 1 && w[0].argb == (std::uint32_t(3 * 255 / 6) << 24 | 0xFFFFFFu) && w[0].w == 240 && w[0].h == 320, "white at 3/6");
        const auto b = ScreenChange::cover(2, 2, 6, false);
        check(b.size() == 1 && b[0].argb == std::uint32_t(4 * 255 / 6) << 24, "black opening at 4/6");
    }
    {   // drawing blends as the DoJa stub does
        trainman::doja::assets::Image img{240, 320, 0xFF646464u};
        ScreenChange c;
        c.start(1, 1, 3);
        c.update(); c.update(); c.update();                                   // alpha 127
        c.draw(img);
        const int v = (255 * 127 + 100 * 128) / 255;
        check(img.pixels[0] == (0xFF000000u | std::uint32_t(v) << 16 | std::uint32_t(v) << 8 | std::uint32_t(v)), "white over grey at 127");
    }
    {   // the logos before the title: 2 empty frames, 15 + 1 + 30 + 15 each (the first waits one frame more for the boot data)
        trainman::mui::Logo l;
        int frames = 1, first = 0;
        while (!l.update(false)) { ++frames; if (l.painted() && l.picture() == 0) ++first; if (frames > 400) break; }
        check(frames == 124 && first == 61, "the logos ask for the title in frame 123");
        trainman::mui::Logo early;
        for (int k = 0; k < 5; ++k) check(!early.update(false), "no hurry");
        check(early.update(true) && early.f911 == 9 && !early.painted(), "select ends the first fade at once");
        trainman::mui::Logo soon;
        check(!soon.update(true) && !soon.update(true) && soon.f911 == 2, "but not the first two frames");
    }
    {   // the soft key labels
        trainman::mui::SoftKeys k;
        check(k.left == -1 && k.right == -1, "nothing asked for");
        k.set(12, 1); k.volume(3);
        check(k.left == 8 && k.right == 1, "the volume key's label takes the left place only");
        k.set(-1, 3);
        check(k.left == 8 && k.right == 3, "-1 leaves a label");
        check(std::string(trainman::mui::soft_key_text(1, false)) == "戻る" && std::string(trainman::mui::soft_key_text(5, false)) == "♪ｵﾌ" &&
              std::string(trainman::mui::soft_key_text(0, true)).empty() && std::string(trainman::mui::soft_key_text(-1, false)).empty(), "the texts");
    }
    if (failures) { std::cerr << failures << " failure(s)\n"; return EXIT_FAILURE; }
    std::cout << "mobile screen change contracts passed\n";
    return EXIT_SUCCESS;
}
