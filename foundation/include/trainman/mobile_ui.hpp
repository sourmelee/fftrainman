#pragma once
// The jar's drawing primitives (class_20.method_970..990 and the layout records method_957/958),
// over an RGBA image with the DoJa stub's blending. Geometry, colours and anchors are the jar's
// (FFOracle text_layout.py / menu_text.py, jar-verified); glyphs are FFTrainman's font
// (PixelMplus 12, ENHANCEMENT), placed so a top-anchored string starts one row above the top
// (the field runtime's convention).
#include "trainman/mobile_effects.hpp"
#include "trainman/native_scene.hpp"
#include <map>
#include <string>
#include <vector>

namespace trainman::mui {
using doja::assets::Image;

// The jar's own pictures (j.field a / class_20.field_1033[0] and [1]); null when no jar is given.
struct JarImages {
    const Image* icon_all = nullptr;
    const Image* btl_system = nullptr;
    const std::vector<std::string>* sysmes = nullptr;   // sysmes.dat (class_20.method_950)
};

class Painter {
public:
    Painter(Image& target, const field::PanelFont& font, JarImages jar, const doja::Bytes* layout = nullptr)
        : img_(target), cv_{target}, font_(font), jar_(jar), layout_(layout) {}
    Image& image() { return img_; }
    mfx::Canvas& canvas() { return cv_; }
    void colour(std::uint32_t argb) { colour_ = argb; }                                   // method_975
    void fill(int x, int y, int w, int h);                                               // method_977
    void fill(int x, int y, int w, int h, std::uint32_t argb) { colour(argb); fill(x, y, w, h); }
    void line(int x0, int y0, int x1, int y1);                                           // method_976
    int width(const std::string&) const;                                                 // bbox width
    void text(const std::string&, int x, int y, int flags);                              // method_987 (current colour)
    void text(const std::string& s, int x, int y, int flags, std::uint32_t argb) { colour(argb); text(s, x, y, flags); }
    void number(int n, int x, int y) { text(std::to_string(n), x, y, 12); }               // method_980
    void window(int x, int y, int w, int h);                                             // method_989 / 990
    void icon(int x, int y, int sx, int sy, int w, int h, int attr = 0, int alpha = 255);   // icon_all region
    void system(int x, int y, int sx, int sy, int w, int h, int attr = 0, int alpha = 255); // btl_system region
    void record(int index, int dx = 0, int dy = 0);                                      // method_957 / 958
    bool has_jar() const { return jar_.icon_all != nullptr; }
    // Diagnostics (verify_menu.py): when set, every string drawn is noted with its left edge,
    // top row and colour, to be compared with the original's drawString calls.
    struct TextDraw { std::string text; int x = 0, y = 0; std::uint32_t colour = 0; };
    static std::vector<TextDraw>* text_log;
private:
    Image& img_;
    mfx::Canvas cv_;
    const field::PanelFont& font_;
    JarImages jar_;
    const doja::Bytes* layout_;
    std::uint32_t colour_ = 0xFF000000u;
};
}  // namespace trainman::mui
