// Contracts for the native Mobile menus (trainman::mmenu). Every input is synthetic: a scratchpad
// built here with empty tables and an empty party, so only the rules that need no game data are
// checked — the main loop's order (the dialog, the closing frame), the main menu's cursor and
// rows, the options, the volume key and the hand-offs to the shell. The expected values are the
// rules read from class_5 / class_20 (docs/trainman/MOBILE_MENU.md); the screens themselves are
// compared with the original by tools/trainman/verify_menu.py, which needs the game.
#include "trainman/mobile_menu.hpp"
#include "trainman/native_scene.hpp"
#include <iostream>
#include <stdexcept>

using namespace trainman;
using doja::Bytes;

namespace {
void need(bool ok, const char* what) {
    if (!ok) { std::cerr << "FAILED: " << what << '\n'; throw std::runtime_error(what); }
}
void be32(Bytes& b, std::int64_t v) { for (int s = 24; s >= 0; s -= 8) b.push_back(std::uint8_t(v >> s)); }
void be16(Bytes& b, int v) { b.push_back(std::uint8_t(v >> 8)); b.push_back(std::uint8_t(v)); }
doja::assets::Chapter chapter() {
    // One empty 1 x 1 map, the common event pack the field asks for (as mobile_field_tests builds it).
    Bytes map(34, 0);
    map[5] = map[6] = 0xFF; map[9] = map[10] = 1;
    map.push_back(0); map.push_back(0);
    const std::size_t npcs = map.size();
    for (int i = 0; i < 4; ++i) map[std::size_t(i)] = std::uint8_t((std::int64_t(npcs) - 4) >> (24 - 8 * i));
    map.push_back(0);
    constexpr int common_map = 900;
    std::vector<Bytes> sections(21);
    Bytes dir{0, 0, 0, 0, 1, 2, 2, 1, 1};
    be16(dir, common_map); be16(dir, int(map.size()));
    sections[9] = dir;
    Bytes k(256, 0);                                       // field constants: the map range and the common pack
    k[138] = 999 >> 8; k[139] = 999 & 255; k[140] = common_map >> 8; k[141] = common_map & 255;
    sections[18] = k;
    Bytes boot;
    std::int64_t at = 4 * 22;
    for (const auto& s : sections) { be32(boot, at); at += std::int64_t(s.size()); }
    be32(boot, at);
    for (const auto& s : sections) boot.insert(boot.end(), s.begin(), s.end());
    doja::Scratchpad sp;
    sp.resources.push_back({"boot_data.dat", boot.size(), boot, true, {}});
    sp.resources.push_back({"mpk0.dat", map.size(), map, true, {}});
    return doja::assets::Chapter(std::move(sp));
}
constexpr std::uint32_t up = 1u << 17, down = 1u << 19, left = 1u << 16, right = 1u << 18, ok = 1u << 20, soft1 = 1u << 21, soft2 = 1u << 22;
struct Run {
    mmenu::Menu& menu;
    bool open = true;
    void frame(std::uint32_t keys = 0) { mfield::Input in; in.pressed = in.held = in.repeat = keys; open = menu.update(in); }
    void tap(std::uint32_t keys, int times = 1) { for (int i = 0; i < times; ++i) { frame(keys); frame(); } }
    int get(const char* name, std::size_t index = 0) const {
        for (const auto& [n, v] : menu.observe()) if (n == name) return index < v.size() ? v[index] : -999;
        return -999;
    }
};
}  // namespace

int main() {
    try {
        const auto ch = chapter();
        mfield::Field field(ch, [](int, int) { return mfield::Text{}; }, 1);
        mmenu::Menu menu(field, {});
        mfield::Field::UiRequest request;
        request.kind = mfield::Field::menu;
        Run r{menu};

        // method_85(0): the cursor starts on the third row; up and down wrap over ten rows.
        menu.open(request);
        r.frame();
        need(r.open && r.get("91") == 1 && r.get("93") == 0 && r.get("97") == 2, "the main menu opens on row 2");
        r.tap(up, 3);
        need(r.get("97") == 9, "up wraps to the last row");
        r.tap(down);
        need(r.get("97") == 0, "down wraps to the first row");

        // Soft key 2 sets field_92; the next frame is method_86 and the menu is closed.
        r.frame(soft2);
        need(r.open && r.get("92") == 1, "soft key 2 asks to close");
        r.frame();
        need(!r.open && !menu.open(), "the following frame closes the menu");

        // A row that takes no member opens its screen on the next frame (method_88).
        menu.open(request);
        r.frame();
        need(r.get("97") == 2, "the cursor is reset when the menu opens again");
        r.tap(ok);
        need(r.get("93") == 3 && r.get("100") == 0, "the item row opens the item screen on its list");
        r.tap(soft2);
        need(r.get("93") == 3 && r.get("100") == 2, "soft key 2 leaves the list for the command row");
        r.tap(soft2);
        need(r.get("93") == 0, "and from there returns to the main menu");

        // Options: left and right step the first row's volume through 0..3 (method_864).
        r.tap(down, 5);
        r.tap(ok);
        need(r.get("93") == 8, "the options row opens the options");
        menu.volume = 3; menu.volume_changed = false;
        r.tap(right);
        need(menu.volume == 0 && menu.volume_changed, "the volume wraps upward");
        r.tap(left);
        need(menu.volume == 3, "the volume wraps downward");
        // The volume key (method_863): soft key 1 steps it after the frame's paint.
        menu.volume_changed = false;
        r.frame(soft1);
        need(menu.volume == 3 && r.get("options") == 0, "the volume key acts after the frame");
        r.frame();
        need(menu.volume == 0 && menu.volume_changed, "the next frame holds the stepped volume");
        // The other rows: battle mode toggles, the speeds run 0..5.
        r.tap(down); r.tap(right);
        need(field.party.f974 == 1, "the battle mode toggles");
        r.tap(down); r.tap(left, 3);
        need(field.party.battle_speed == 5, "the battle speed wraps below 0 to 5");
        r.tap(soft1);
        need(menu.volume == 1, "the volume key works on every option row");

        // The last row asks before leaving for the title; the cursor starts on No.
        r.tap(down, 5);
        need(r.get("97", 2) == 7, "the options have eight rows");
        r.frame(ok);
        need(r.get("1052") == 1 && r.get("1052", 4) == 101, "the title row opens a dialog on No");
        r.frame(); r.frame(ok); r.frame(); r.frame();
        need(menu.want == mmenu::Want::none && r.get("100") == 0, "No returns to the options");
        r.frame(ok); r.frame(); r.frame(up); r.frame(ok); r.frame(); r.frame();
        need(menu.want == mmenu::Want::title, "Yes asks the shell for the title");

        // Suspend: Yes asks the shell to save; a finished save shows a notice, then the title.
        mmenu::Menu other(field, {});
        Run s{other};
        other.open(request);
        s.frame();
        s.tap(down, 6);
        s.tap(ok);
        need(s.get("93") == 9, "the suspend row opens its screen");
        s.frame(); s.frame(up); s.frame(ok); s.frame(); s.frame();
        need(other.want == mmenu::Want::suspend, "Yes asks the shell for the suspend save");
        other.resume(false);
        s.frame();
        need(other.want == mmenu::Want::none && s.get("94") == 0, "a refused save returns to the main menu");
        s.frame(); s.tap(ok);
        s.frame(); s.frame(up); s.frame(ok); s.frame(); s.frame();
        need(other.want == mmenu::Want::suspend, "the suspend can be asked again");
        other.resume(true);
        need(s.get("1052") == 1 && s.get("100") == 2, "a written save shows the notice");
        s.frame(); s.frame(ok); s.frame(); s.frame();
        need(other.want == mmenu::Want::title, "the notice leads to the title");

        // No JAR supplies the glyphs in this fixture. OK is initially selected.
        field.party.members[0].custom_gfx = true;
        request.kind = mfield::Field::name_input;
        request.member = 0;
        request.initial = "Sol";
        mmenu::Menu naming(field, {});
        Run n{naming};
        naming.open(request);
        n.frame();
        need(naming.entering_name() && n.get("97", 3) == 8 && n.get("97", 4) == 9, "start on OK");
        const field::PanelFont font(doja::read_local_file(std::filesystem::u8path(TRAINMAN_TEST_FONT), 8 << 20));
        doja::assets::Image screen;
        naming.draw(screen, font);
        const auto yellow = [&](int x, int y) { return screen.pixels.at(y * 240 + x) == 0xFFFFFF00u; };
        need(yellow(190, 262) && yellow(218, 277) && yellow(184, 269), "visible OK box and fallback pointer");
        n.tap(down);
        need(n.get("97", 4) == 0, "wrap up to the Latin keyboard without a JAR");
        naming.draw(screen, font);
        need(!yellow(190, 262) && yellow(190, 118) && yellow(205, 133), "selection moves from OK to I");
        n.tap(ok);
        n.tap(soft2);
        need(!naming.entering_name() && n.get("1052", 4) == 101, "OK asks for confirmation on No");
        naming.draw(screen, font);
        need(yellow(86, 184), "No pointer visible without icon sheet");
        n.tap(up);
        naming.draw(screen, font);
        need(yellow(86, 170) && !yellow(86, 184), "Yes pointer moved up a row");
        n.tap(ok);
        n.frame(); n.frame();
        need(!n.open && field.party.members[0].name == "SolI", "Yes accepts the chosen letter and closes name entry");
        std::cout << "trainman mobile menu contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
