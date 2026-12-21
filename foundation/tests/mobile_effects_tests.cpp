// Synthetic contracts for the Mobile effect engine (trainman/mobile-effects-v1).
// Expected numbers come from FFOracle ffd/mobile/effects.py (pinned revision), the jar-verified
// reference model; no game data is used.
#include "trainman/mobile_effects.hpp"
#include <iostream>

using namespace trainman;
using doja::Bytes;
using doja::assets::Image;

namespace {
int failures = 0;
void need(bool ok, const char* what) {
    if (!ok) { std::cerr << "FAIL: " << what << '\n'; ++failures; }
}
void put16(Bytes& b, int v) { b.push_back(std::uint8_t((v >> 8) & 255)); b.push_back(std::uint8_t(v & 255)); }
void put32(Bytes& b, std::uint32_t v) { for (int s = 24; s >= 0; s -= 8) b.push_back(std::uint8_t(v >> s)); }

// One bank, one record: a type-0 layer showing img_etc entry 5 (rect 0,0,4,4, alpha 200,
// top-left aligned) that moves from (10, 20) to (30, 20) over frames 0..4; duration 10.
Bytes record() {
    Bytes r;
    put16(r, 10);                          // duration
    put16(r, 0); put16(r, 0); put16(r, 0); put16(r, 0);   // table offsets, patched below
    r.push_back(1);                        // layers
    r.push_back(0);                        // flag: type 0, no loops
    put16(r, (3 << 12) | 5);               // img_etc entry 5
    r.push_back(1); r.push_back(0); r.push_back(0);                     // param track: (0, rec 0)
    r.push_back(2); r.push_back(0); r.push_back(0); r.push_back(4); r.push_back(1);   // motion: (0,0) (4,1)
    const int params = int(r.size());
    put16(r, 1); put16(r, 2);              // 1 param at params + 2 + 2
    r.push_back(0); r.push_back(64 | 16);  // a: visible; b: alpha + alignment 1/1
    r.push_back(0); r.push_back(0); r.push_back(4); r.push_back(4); r.push_back(200);
    const int motions = int(r.size());
    put16(r, 2); put16(r, 4); put16(r, 10);
    r.push_back(0); put16(r, 10); put16(r, 20); r.push_back(1);   // absolute (10, 20), linear move
    r.push_back(0); put16(r, 30); put16(r, 20); r.push_back(0);   // absolute (30, 20)
    const int events = int(r.size()); r.push_back(0);
    const int variants = int(r.size()); r.push_back(0);
    r[2] = std::uint8_t(params >> 8); r[3] = std::uint8_t(params);
    r[4] = std::uint8_t(motions >> 8); r[5] = std::uint8_t(motions);
    r[6] = std::uint8_t(events >> 8); r[7] = std::uint8_t(events);
    r[8] = std::uint8_t(variants >> 8); r[9] = std::uint8_t(variants);
    Bytes fx;
    put32(fx, 8); put32(fx, 16 + std::uint32_t(r.size()));           // banks: 1
    put32(fx, 8); put32(fx, 8 + std::uint32_t(r.size()));            // bank 0: entry 0
    fx.insert(fx.end(), r.begin(), r.end());
    return fx;
}
std::uint32_t at(const Image& img, int x, int y) { return img.pixels[std::size_t(y) * img.width + std::size_t(x)] & 0xFFFFFFu; }
}  // namespace

int main() {
    // class_20.method_968
    const int curves[6][5] = {{0, 10, 40, 50, 0}, {0, 10, 40, 50, 128}, {0, 10, 40, 50, 255}, {10, 10, 40, 50, 64}, {0, 10, 40, 40, 200}, {-20, 5, -7, 90, 77}};
    const int want[6] = {10, 25, 39, 15, 35, 0};
    for (int k = 0; k < 6; ++k) need(mfx::curve(curves[k][0], curves[k][1], curves[k][2], curves[k][3], curves[k][4]) == want[k], "cubic curve matches method_968");

    // drawImage with the eight class_18 attributes (stub flip modes)
    Image src(3, 2);
    for (int i = 0; i < 6; ++i) src.pixels[std::size_t(i)] = 0xFF000000u | std::uint32_t(i + 1) << 16;
    const int flips[8][3][3] = {{{1, 2, 3}, {4, 5, 6}, {0, 0, 0}}, {{3, 2, 1}, {6, 5, 4}, {0, 0, 0}}, {{4, 5, 6}, {1, 2, 3}, {0, 0, 0}},
        {{6, 5, 4}, {3, 2, 1}, {0, 0, 0}}, {{3, 6, 0}, {2, 5, 0}, {1, 4, 0}}, {{4, 1, 0}, {5, 2, 0}, {6, 3, 0}},
        {{1, 4, 0}, {2, 5, 0}, {3, 6, 0}}, {{6, 3, 0}, {5, 2, 0}, {4, 1, 0}}};
    for (int attr = 0; attr < 8; ++attr) {
        Image cv(4, 4, 0xFF000000u);
        mfx::Canvas c{cv};
        c.blit(src, 0, 0, 0, 0, 3, 2, attr);
        bool ok = true;
        for (int y = 0; y < 3; ++y) for (int x = 0; x < 3; ++x) ok = ok && int(at(cv, x, y) >> 16) == flips[attr][y][x];
        need(ok, "blit attribute transforms match the stub's flip modes");
    }
    {
        Image cv(1, 1, 0xFFFFFFFFu);
        mfx::Canvas c{cv};
        c.fill(0, 0, 1, 1, 255, 0, 0, 200);
        need(at(cv, 0, 0) == 0xFF3737u, "fill blends (c * a + d * (255 - a)) / 255");
    }

    // class_4 wobble and orbit (float32 sin / cos in degrees)
    {
        mfx::Obj o; o.place(0, 0); o.wobble(0, 9, 6);
        const int ys[7] = {0, -4, -7, -9, -7, -4, 0};
        bool ok = true;
        for (int i = 0; i < 7; ++i) { o.update(); ok = ok && o.pic.y == ys[i] && o.pic.x == 0; }
        need(ok, "a vertical wobble follows sin over its length, then stops");
        mfx::Obj r; r.place(5, 5); r.flags = 8; r.oa = 30; r.os = 40; r.or0 = 10; r.or1 = 20; r.ot = 0; r.on = 4;
        const int orbit[5][2] = {{10, -3}, {16, 0}, {19, 10}, {13, 19}, {5, 5}};
        ok = true;
        for (int i = 0; i < 5; ++i) { r.update(); ok = ok && r.pic.x == orbit[i][0] && r.pic.y == orbit[i][1]; }
        need(ok, "an orbit widens its radius and ends at the centre");
    }

    // A record: parse, key tracks, linear move, alpha, drawing, end of life.
    const Bytes fx = record();
    const auto rec = mfx::parse_record(fx, 0, 0);
    need(rec && rec->duration == 10 && rec->layers.size() == 1 && rec->n_params == 1 && rec->n_motions == 2 &&
         rec->layers[0].kind() == 3 && rec->layers[0].entry() == 5 && rec->layers[0].keys[1].size() == 2, "record parses (method_533)");
    need(!mfx::parse_record(fx, 0, 1) && !mfx::parse_record(fx, 1, 0), "absent records are absent");
    for (const bool keep : {false, true}) {
        mfx::Engine engine(fx, {});
        mfx::Effect* e = engine.start(0, 0, nullptr, nullptr, -1, 3);
        need(e && engine.slots.size() == 1 && engine.slots.begin()->first == 26 && engine.slots.begin()->second.pack == mfx::Pack::img_etc &&
             engine.slots.begin()->second.entry == 5, "a type-0 layer binds its img_etc picture to slot 26");
        e->kept = keep;
        const int xs[6] = {10, 15, 20, 25, 30, 30};
        bool ok = true;
        for (int i = 0; i < 6; ++i) { engine.step(); ok = ok && engine.draw_list().size() == 1 && engine.draw_list()[0]->x == xs[i] && engine.draw_list()[0]->y == 20; }
        need(ok, "the layer moves linearly between its motion keys");
        Image red(4, 4, 0xFFFF0000u);
        Image cv(40, 30, 0xFFFFFFFFu);
        mfx::Canvas c{cv};
        mfx::draw(engine, [&](int) { return &red; }, c);
        need(at(cv, 30, 20) == 0xFF3737u && at(cv, 33, 23) == 0xFF3737u && at(cv, 34, 20) == 0xFFFFFFu && at(cv, 29, 20) == 0xFFFFFFu,
             "the picture draws its rectangle, top-left aligned, at alpha 200");
        need(engine.draw_list()[0]->prio == 3, "the layer keeps the start priority");
        for (int i = 0; i < 4; ++i) engine.step();
        need(!engine.running(), "the effect ends after its duration");
        engine.step();
        need(engine.draw_list().size() == (keep ? 1u : 0u), keep ? "a kept effect keeps its objects (the title)" : "a finished effect frees its objects");
    }
    {
        mfx::Engine engine(fx, {});
        engine.exists = [](const mfx::ImageRef&) { return false; };
        bool thrown = false;
        try { engine.start(0, 0); } catch (const mfx::Engine::Unavailable&) { thrown = true; }
        need(thrown, "an effect naming a missing img_etc picture cannot start (the jar throws)");
    }
    need(mfx::jar_colour(0) == 0xFFFFFFFFu && mfx::jar_colour(1) == 0xFF000000u && mfx::jar_colour(26) == 0xFF1C222Au,
         "the jar colour table");
    if (failures) return 1;
    std::cout << "mobile effect contracts passed\n";
    return 0;
}
