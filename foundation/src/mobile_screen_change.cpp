// class_20.method_1013, the field_905 block of the main loop and method_851. See the header.
#include "trainman/mobile_screen_change.hpp"
#include <algorithm>

namespace trainman::mui {
int ScreenChange::length(int kind) {
    static const int field_878[4] = {8, 6, 6, 1};
    return field_878[kind & 3];
}

std::vector<ScreenChange::Fill> ScreenChange::cover(int kind, int frame, int length, bool out) {
    std::vector<Fill> low, high;                                          // class_0 priorities 1 and 11
    const int step = out ? frame : length - frame;
    const auto argb = [](int r, int g, int b, int a) { return std::uint32_t(a) << 24 | std::uint32_t(r) << 16 | std::uint32_t(g) << 8 | std::uint32_t(b); };   // method_973
    const auto put = [](std::vector<Fill>& to, int x, int y, int w, int h, std::uint32_t c) { if (w > 0 && h > 0) to.push_back({x, y, w, h, c}); };   // class_0.method_21
    switch (kind) {
    case 0: {
        const int bar = step * 320 / length - length * 10;
        if (bar > 0) {
            put(high, 0, 0, 240, bar, 0xFF000000u);
            put(low, 0, 320 - bar, 240, bar, 0xFF000000u);
        }
        for (int i = 0; i < length * 5; ++i) {                            // the soft edges, two rows a shade
            const std::uint32_t shade = argb(0, 0, 0, (length * 5 - i) * 255 / (length * 5));
            int y = bar + (i << 1);
            if (const int h = std::min(y + 2, 2); h > 0) { y = std::max(y, 0); put(high, 0, y, 240, h, shade); }
            y = 320 - bar - (i << 1);
            if (const int h = std::min(320 - y, 2); h > 0) put(high, 0, y, 240, h, shade);
        }
        break;
    }
    case 1: put(high, 0, 0, 240, 320, argb(255, 255, 255, step * 255 / length)); break;
    case 2: put(high, 0, 0, 240, 320, argb(0, 0, 0, step * 255 / length)); break;
    default: break;
    }
    low.insert(low.end(), high.begin(), high.end());
    return low;
}

bool ScreenChange::start(int next, int out, int in) {
    if (out == 3 && in == 3) return false;                                // method_856(next, true)
    f905 = true;
    f906 = 0;
    f907 = 0;
    f908 = {out, in};
    f909 = 0;
    f910 = next;
    f1027 = 1;
    switched_ = false;
    return true;
}

bool ScreenChange::update() {
    switched_ = false;
    if (!f905) return false;
    f1027 = 0;
    switch (f907) {
    case 0:
        if (++f909 >= length(f908[std::size_t(f906)])) { ++f907; switched_ = true; }   // field_898 = field_910
        break;
    case 1:
        if (f906 <= 0 && f908[std::size_t(f906) + 1] != 3) {
            f909 = 0;
            ++f906;
            f907 = 0;
            f1027 = 1;
        } else f905 = false;
        break;
    default: break;
    }
    return f905;
}

void ScreenChange::draw(doja::assets::Image& kept_picture) const {
    mfx::Canvas cv{kept_picture};
    for (const Fill& f : fills())
        cv.fill(f.x, f.y, f.w, f.h, int(f.argb >> 16 & 255), int(f.argb >> 8 & 255), int(f.argb & 255), int(f.argb >> 24));
}
}  // namespace trainman::mui
