#pragma once
// The logos before the title (class_20, main-loop state 0): se_logo.bmp, then matrix.bmp from the
// user's jar, each faded in over 15 frames, held for 30 and faded out over 15, on white. The select
// key ends them at once. The jar decodes the chapter's boot data in state 3 of this screen
// (method_853); FFTrainman has done that before the first frame.
#include "trainman/mobile_effects.hpp"

namespace trainman::mui {
class Logo {
public:
    // One frame. True in the frame that asks for the change to the title (method_1013(1, 1, 1)).
    bool update(bool select);
    // Whether the frame paints a logo; plain white before the first fade and in the leaving frame.
    bool painted() const { return painted_; }
    int picture() const { return f911 < 6 ? 0 : 1; }                 // 0 = se_logo.bmp, 1 = matrix.bmp
    int alpha() const { return alpha_; }
    void draw(doja::assets::Image& screen, const doja::assets::Image* se_logo, const doja::assets::Image* matrix) const;

    int f911 = 0, f912 = 0;                                          // class_20's registers
private:
    bool painted_ = false;
    int alpha_ = 0;
};
}  // namespace trainman::mui
