#pragma once
// The screen change between the main loop's states: class_20.method_1013 and the field_905 block
// at the head of the loop, with its picture (method_851). While it runs the frame's logic is
// skipped and the last picture is kept under a closing or opening cover.
//
//   start(next, out, in)   kinds: 0 bars from top and bottom (8 frames), 1 white fade (6),
//                          2 black fade (6), 3 none (field_878 = {8, 6, 6, 1})
//   frame of the call      the state still paints, into the kept picture (capture)
//   then out frames        cover grows; in the frame where it is whole the next state is asked
//                          for (field_898 = field_910; method_852 changes state after the paint)
//   in == 3                the next frame runs the new state
//   else                   one frame paints the new state into the kept picture under a whole
//                          cover, the cover shrinks over the in frames, then the state runs
#include "trainman/mobile_effects.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace trainman::mui {
class ScreenChange {
public:
    struct Fill { int x, y, w, h; std::uint32_t argb; };
    static int length(int kind);                                     // field_878
    // method_851: the cover of one frame, in drawing order (class_0's list: priority 1 before 11).
    static std::vector<Fill> cover(int kind, int frame, int length, bool out);

    // method_1013. False when both kinds are 3: no change is shown and the caller changes state
    // at once (method_856(next, true)).
    bool start(int next, int out, int in);
    bool active() const { return f905; }
    // The head of a main-loop frame. True while the frame's logic is skipped.
    bool update();
    bool switched() const { return switched_; }                      // this frame asked for the next state
    bool capture() const { return f905 && f1027 == 1; }              // this frame paints the state into the kept picture
    int next() const { return f910; }
    std::vector<Fill> fills() const { return f905 ? cover(f908[std::size_t(f906)], f909, length(f908[std::size_t(f906)]), f906 == 0) : std::vector<Fill>{}; }
    void draw(doja::assets::Image& kept_picture) const;              // the fills, with the DoJa stub's blending

    // class_20's registers
    bool f905 = false;
    int f906 = 0, f907 = 0, f909 = 0, f910 = 0, f1027 = 0;
    std::array<int, 2> f908{};
private:
    bool switched_ = false;
};
}  // namespace trainman::mui
