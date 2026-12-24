// trainman_logo_probe game.jar OUT_DIR [select frame]
// Plays the logos and prints each frame's registers as JSON lines up to the frame that asks for the
// title; writes the painted frames to OUT_DIR as n00000.ppm (they hold the jar's logos: local only).
#include "trainman/mobile_import.hpp"
#include "trainman/mobile_assets.hpp"
#include "trainman/mobile_logo.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>

int main(int argc, char** argv) {
    using namespace trainman;
    if (argc < 3) { std::cerr << "usage: trainman_logo_probe game.jar OUT_DIR [select frame]\n"; return 2; }
    try {
        std::optional<doja::assets::Image> logo[2];
        for (const auto& m : doja::read_zip(doja::read_local_file(std::filesystem::u8path(argv[1]), 8 << 20)))
            for (int k = 0; k < 2; ++k)
                if (m.valid && m.name == (k ? "matrix.bmp" : "se_logo.bmp"))
                    if (const auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) logo[k] = doja::assets::render_indexed(*ix);
        const int key = argc > 3 ? std::atoi(argv[3]) : -1;
        mui::Logo l;
        doja::assets::Image screen(240, 320, 0xFF000000u);
        for (int frame = 0; frame < 400; ++frame) {
            const bool leave = l.update(frame == key);
            l.draw(screen, logo[0] ? &*logo[0] : nullptr, logo[1] ? &*logo[1] : nullptr);
            std::cout << "{\"frame\":" << frame << ",\"911\":" << l.f911 << ",\"912\":" << l.f912 << ",\"painted\":" << l.painted() << ",\"alpha\":" << l.alpha() << ",\"leave\":" << leave << "}\n";
            char name[32]; std::snprintf(name, sizeof name, "n%05d.ppm", frame);
            std::ofstream out(std::filesystem::u8path(argv[2]) / name, std::ios::binary);
            out << "P6\n240 320\n255\n";
            for (auto p : screen.pixels) { const char c[3] = {char(p >> 16), char(p >> 8), char(p)}; out.write(c, 3); }
            if (leave) return 0;
        }
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
    return 1;
}
