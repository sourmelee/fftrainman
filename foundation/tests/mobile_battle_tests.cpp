// Synthetic contracts for the Mobile battle runtime, layer 1 (trainman/mobile-battle-layer1-v1)
// and the jar UI painter. The original-jar comparison is tools/trainman/verify_battle.py; these
// cases run without game data: form.bin parsing, start flags, monster setup and its RNG draws,
// the entrance phases, unported paths, windows, anchors and layout records.
#include "trainman/mobile_battle.hpp"
#include <algorithm>
#include <iostream>

using namespace trainman;
using doja::Bytes;
using doja::assets::Image;

namespace {
int failures = 0;
void need(bool ok, const char* what) {
    if (!ok) { std::cerr << "FAIL: " << what << '\n'; ++failures; }
}
void be16(Bytes& b, int v) { b.push_back(std::uint8_t((v >> 8) & 255)); b.push_back(std::uint8_t(v & 255)); }
void be32(Bytes& b, std::uint32_t v) { for (int s = 24; s >= 0; s -= 8) b.push_back(std::uint8_t(v >> s)); }
std::uint32_t at(const Image& img, int x, int y) { return img.pixels[std::size_t(y) * img.width + std::size_t(x)] & 0xFFFFFFu; }

// form.bin: formation 0 = one monster (id 0 at 60, 100), no script, no fixed party;
// formation 1 = the same with an opening script; formation 2 = a fixed party slot 5 (the jar throws).
Bytes form_bin() {
    auto formation = [](int script, int fixed_slot) {
        Bytes f;
        be16(f, script);
        f.push_back(1);
        be16(f, 0); be16(f, 60); be16(f, 100); f.push_back(0);
        if (fixed_slot < 0) f.push_back(0);
        else { f.push_back(1); f.push_back(std::uint8_t(fixed_slot)); f.push_back(0); be16(f, 0); }
        return f;
    };
    const Bytes a = formation(0, -1), b = formation(3, -1), c = formation(0, 5);
    Bytes out;
    be16(out, 6); be16(out, 6 + int(a.size())); be16(out, 6 + int(a.size() + b.size()));
    out.insert(out.end(), a.begin(), a.end()); out.insert(out.end(), b.begin(), b.end()); out.insert(out.end(), c.begin(), c.end());
    return out;
}
// btlanm.dat with banks 0..6, each holding one one-frame class_18 animation.
Bytes btlanm() {
    const Bytes anim{0, 6, 0, 8, 0, 13, 1, 0, 1, 0, 0, 16, 24, 1, 0, 3, 1, 0, 0, 0, 5, 4, 0};
    Bytes bank;
    be32(bank, 8); be32(bank, 8 + std::uint32_t(anim.size()));
    bank.insert(bank.end(), anim.begin(), anim.end());
    Bytes out;
    const std::uint32_t head = 4 * 8;
    for (std::uint32_t k = 0; k <= 7; ++k) be32(out, head + k * std::uint32_t(bank.size()));
    for (int k = 0; k < 7; ++k) out.insert(out.end(), bank.begin(), bank.end());
    return out;
}
doja::assets::Chapter chapter() {
    doja::Scratchpad sp;
    const Bytes form = form_bin(), anm = btlanm(), bem{0, 0, 0, 0};
    sp.resources.push_back({"form.bin", form.size(), form, true, {}});
    sp.resources.push_back({"btlanm.dat", anm.size(), anm, true, {}});
    sp.resources.push_back({"bem.dat", bem.size(), bem, true, {}});
    return doja::assets::Chapter(std::move(sp));
}
mdata::Tables tables() {
    mdata::Tables t;
    t.items.resize(4);                                     // item 0: empty hand (kind 0)
    mdata::Monster m;
    m.name = "test";
    m.f480 = 5; m.f482 = 120; m.f484 = 7;
    m.f486[9] = 10; m.f486[10] = 12;                       // speed 10..12: one rand(3)
    m.f486[11] = 3; m.f486[7] = 100; m.f486[8] = 100;
    m.f493 = {0, 0, 1}; m.f494 = {0, 0, 1};
    t.monsters.push_back(m);
    return t;
}
}  // namespace

int main() {
    const auto ch = chapter();
    const auto t = tables();

    // A monster-only battle: setup, RNG draws, phases.
    {
        mparty::GameState g;
        for (auto& row : g.slots) row.fill(-1);
        doja::MobileRandom rng(77), ref(77);
        mbattle::Math refm(&t, &ref);
        mbattle::Battle b(ch, t, g, rng, {});
        b.begin(mbattle::Start{{0, 0, 0, 0, 5, 9, 1}, false});
        need(b.f542 == 1 && b.f543[0] == 0 && b.f543[1] == 60 && b.f543[2] == 100 && b.f681 == 0 && !b.f680, "form.bin formation parses (method_810)");
        need(b.f603 == 5 && (b.f607 & 16) == 0 && (b.f604 & 4) == 0, "start operands map to fields 603 / 604 / 607 (method_281)");
        b.update(0, 0);
        const auto& a = b.actors[5];
        const int speed = 10 + refm.rand(3);
        const int roll = refm.rand(256);
        if (roll >= 238) refm.rand(256);
        const int k = refm.rand(8);
        need(b.error().empty() && b.unported().empty(), "the setup runs without errors");
        need(a.f683 && a.f687 == 1 && a.f686 == 0 && a.f692 == 5 && a.f694 == 120 && a.f693 == 120 && a.f695 == 15 && a.f708 == speed,
             "the monster actor takes its record (level, HP, MP = HP / 8, speed with its spread)");
        need(a.f813 == 60 && a.f814 == 100 && b.f627 == 7 && b.f613 == 1, "position (no picture: zero size), reward and enemy count");
        need(a.f769 > 0 && a.f768 == k * a.f769 / 24, "the opening ATB value is rand(8) / 24 of the gauge");
        need(rng.draws() == ref.draws(), "the setup draws exactly the jar's random numbers");
        need(b.state() == 0 && b.phase() == 1 && b.f611 == 5 && (b.f610 & 6) == 6, "setup ends in phase 1 with the 5-frame and movement waits");
        int frames = 0;
        while (!b.waiting_for_command() && frames < 40) { b.update(0, 0); ++frames; }
        need(b.waiting_for_command() && b.phase() == 2 && frames == 7, "phase 1 runs after the waits, then phase 2 (layer 1 stops there)");
    }
    // Opening scripts and fixed-party slots.
    {
        mparty::GameState g;
        for (auto& row : g.slots) row.fill(-1);
        doja::MobileRandom rng(1);
        mbattle::Battle b(ch, t, g, rng, {});
        b.begin(1, 0, 0, 0, 0, 0);
        b.update(0, 0);
        need(b.f681 == 3 && b.error().empty() && b.unported().size() == 1 && b.unported()[0] == "script",
             "an opening battle script is reported as unported, not an error");
        mbattle::Battle c(ch, t, g, rng, {});
        bool thrown = false;
        try { c.begin(2, 0, 0, 0, 0, 0); } catch (const mbattle::JavaException&) { thrown = true; }
        need(thrown, "a fixed-party slot of 5 throws like field_680[5]");
        mbattle::Battle d(ch, t, g, rng, {});
        d.begin(mbattle::Start{{0, 0, 0, 1, 0, 0, 1}, false});
        need((d.f607 & 1) != 0, "a pre-emptive start sets field_607 bit 0");
        d.update(0, 0);
        need(d.phase() == 0, "a pre-emptive battle starts in phase 0 (the message)");
    }
    // The painter: window geometry and colours, anchors, layout records.
    {
        const field::PanelFont font(doja::read_local_file(TRAINMAN_SOURCE_FONT, 8 << 20));
        Image img(240, 320, 0xFF000000u);
        Image icons(16, 16, 0x00000000u);
        icons.pixels[2 * 16 + 1] = 0xFFFF0000u;
        Bytes layout;
        be16(layout, 1);
        layout.insert(layout.end(), {2, 0, 0, 10});
        be16(layout, 20);
        layout.insert(layout.end(), {1, 2, 3});
        be16(layout, 4);
        layout.push_back(0);
        mui::Painter p(img, font, {&icons, nullptr}, &layout);
        p.window(50, 170, 140, 108);
        need(at(img, 53, 173) == 0x3838A0u && at(img, 50, 173) == 0xB4B4B4u && at(img, 51, 173) == 0xF8F8F8u &&
             at(img, 52, 173) == 0x787878u && at(img, 186, 274) == 0x101058u,
             "window: eight bands from (56, 56, 160), borders 180 / 248 / 120 (method_989)");
        p.record(0);
        need(at(img, 10, 20) == 0xFF0000u, "a kind-2 layout record draws its icon_all rectangle (method_957)");
        Image t(240, 40, 0xFF000000u);
        mui::Painter q(t, font, {});
        q.text("123", 212, 10, 12, 0xFFFFFFFFu);
        int right = -1, left = 999;
        for (int y = 0; y < 40; ++y) for (int x = 0; x < 240; ++x) if (at(t, x, y)) { right = std::max(right, x); left = std::min(left, x); }
        need(right < 212 && left >= 212 - q.width("123") && right >= 0, "flags 12: the string ends at x (method_987 right anchor)");
    }
    if (failures) return 1;
    std::cout << "mobile battle contracts passed\n";
    return 0;
}
