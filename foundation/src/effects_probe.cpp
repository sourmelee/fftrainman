// trainman_effects_probe: compose a chapter's title picture (bank-7 effects, j.java case 1)
// or one effect frame, as a binary PPM, for comparison with FFOracle / the JVM oracle.
// Reads the given scratchpad; writes only the output path given.
#include "trainman/mobile_data.hpp"
#include "trainman/mobile_effects.hpp"
#include <fstream>
#include <iostream>

using namespace trainman;

namespace {
void write_ppm(const doja::assets::Image& img, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << img.width << ' ' << img.height << "\n255\n";
    for (const std::uint32_t p : img.pixels) {
        const char rgb[3] = {char((p >> 16) & 255), char((p >> 8) & 255), char(p & 255)};
        out.write(rgb, 3);
    }
    if (!out) throw std::runtime_error("cannot write " + path);
}
}  // namespace

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (!((mode == "title" && argc == 4) || (mode == "effect" && argc == 9))) {
        std::cerr << "usage: trainman_effects_probe title CHAPTER.sp OUT.ppm\n"
                     "       trainman_effects_probe effect CHAPTER.sp BANK ENTRY X Y FRAMES OUT.ppm\n";
        return 2;
    }
    try {
        const doja::assets::Chapter ch(doja::read_scratchpad(doja::read_local_file(std::filesystem::u8path(argv[2]), doja::scratchpad_limit)));
        if (mode == "title") {
            const auto tables = mdata::read_tables(ch);
            if (ch.chapter_id() >= tables.chapters.size()) throw std::runtime_error("chapter id out of range");
            const auto& rec = tables.chapters[ch.chapter_id()];
            std::array<std::array<int, 2>, 3> pos{};
            for (std::size_t k = 0; k < 3; ++k) pos[k] = {rec.v941[k][0], rec.v941[k][1]};
            const auto img = mfx::compose_title(ch, rec.v940, pos, mfx::jar_colour(rec.v938));
            std::cout << "{\"effects\":[" << rec.v940[0] << ',' << rec.v940[1] << ',' << rec.v940[2]
                      << "],\"background\":" << rec.v938 << ",\"text\":" << rec.v939 << "}\n";
            write_ppm(img, argv[3]);
            return 0;
        }
        const int bank = std::stoi(argv[3]), entry = std::stoi(argv[4]), x = std::stoi(argv[5]), y = std::stoi(argv[6]);
        const int frames = std::stoi(argv[7]);
        mfx::Engine engine(ch.require("btlefc.dat"), ch.find("btlanm.dat") ? *ch.find("btlanm.dat") : doja::Bytes{});
        mfx::ChapterImages images(ch, engine);
        engine.exists = [&](const mfx::ImageRef& r) { return images.exists(r); };
        mfx::Obj base;
        base.anchor(x, y); base.place(x, y); base.pic.x = x; base.pic.y = y;
        if (!engine.start(bank, entry, &base, &base, -1, 7)) throw std::runtime_error("no such effect");
        for (int i = 0; i < frames; ++i) engine.step();
        doja::assets::Image img(240, 184, 0xFFFFFFFFu);
        mfx::Canvas cv{img};
        mfx::draw(engine, [&](int s) { return images(s); }, cv);
        write_ppm(img, argv[8]);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
