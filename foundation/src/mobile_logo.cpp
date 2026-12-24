#include "trainman/mobile_logo.hpp"

namespace trainman::mui {
bool Logo::update(bool select) {
    int alpha = 255;
    bool leave = select && f911 >= 4;
    switch (f911) {
    case 0: alpha = 0; f911 = 1; break;
    case 1: alpha = 0; f911 = 2; break;                               // method_1100: no server to ask
    case 2:
        alpha = 255 * ++f912 / 15;
        if (select) f912 = 15;
        if (f912 >= 15) f911 = 3;
        if (!select) break;
        [[fallthrough]];
    case 3:                                                          // method_853
        if (!select) { f912 = 0; f911 = 4; break; }
        f911 = 9;
        [[fallthrough]];
    case 9: leave = true; break;
    case 4: case 7: if (++f912 >= 30) { f912 = 15; ++f911; } break;
    case 5: case 8: alpha = 255 * --f912 / 15; if (f912 <= 0) ++f911; break;
    case 6: alpha = 255 * ++f912 / 15; if (f912 >= 15) { f912 = 0; f911 = 7; } break;
    default: break;
    }
    alpha_ = alpha;
    painted_ = !select && f911 >= 2 && f911 != 9;
    return leave;
}
void Logo::draw(doja::assets::Image& screen, const doja::assets::Image* se_logo, const doja::assets::Image* matrix) const {
    mfx::Canvas cv{screen};
    cv.fill(0, 0, 240, 320, 255, 255, 255, 255);                       // the cleared canvas; method_855 in state 9
    if (!painted_) return;
    const doja::assets::Image* img = picture() == 0 ? se_logo : matrix;
    if (img && alpha_ > 0) cv.blit(*img, picture() == 0 ? 12 : 30, picture() == 0 ? 149 : 132, 0, 0, int(img->width), int(img->height), 0, alpha_);
}
}  // namespace trainman::mui
