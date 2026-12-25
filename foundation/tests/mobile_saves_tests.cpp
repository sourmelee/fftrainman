// Synthetic contracts for the original save slot (trainman/mobile-saves-v1) and FFTrainman's own
// save file around it (ftsave v4). The comparison with the original jar is
// tools/trainman/verify_saves.py; these cases need no game data.
#include "trainman/mobile_saves.hpp"
#include "trainman/save.hpp"
#include <iostream>

using namespace trainman;
using doja::Bytes;

namespace {
int failures = 0;
void need(bool ok, const char* what) {
    if (!ok) { std::cerr << "FAIL: " << what << '\n'; ++failures; }
}
mdata::Tables tables() {
    mdata::Tables t;
    t.items.resize(640); t.magic.resize(256); t.abilities.resize(128); t.commands.resize(64);
    t.jobs.resize(25); t.levels.resize(99);
    t.chapters.resize(4);
    for (auto& c : t.chapters) { c.v946 = 98; c.v949 = 20; }
    auto& later = t.chapters[3];                                          // a chapter that starts from chapter 0's or 2's save
    later.flags = 6; later.v942 = {1, 0, 0, 0, 1, 0, 0, 0}; later.v944 = 5; later.v961 = 4; later.v947 = 25; later.v945 = {1, 0};
    return t;
}
}  // namespace

int main() {
    try {
        const auto t = tables();
        mparty::GameState g;
        g.member_count = 20;
        for (int k = 0; k < 20; ++k) g.members[std::size_t(k)].id = k;
        auto& m = g.members[2];
        m.name = "ソール"; m.job = 3; m.row = 1; m.exp = 123456; m.hp_bonus = 700; m.mp_bonus = 90; m.condition = 8192 | 4;
        m.job_level[3] = 7; m.job_points[3] = 321; m.job_cap[3] = 12; m.equip = {5, 300, 639, 0, 17}; m.magic_bits[4] = 0x81; m.hero = 6;
        g.members[12].job = 23;                                           // a guest's job lies above the twenty
        g.slots[0] = {2, -1, 12, -1, -1}; g.gil = {54321, 9}; g.unlocked_jobs = {0xFF, 0x0F, 1};
        field::EventState e;
        e.bank5_variables = {2, 2}; e.bank5_flags = 0;
        e.set_variable(1, 7, -5); e.set_variable(4, 3, 99); e.control_flag(3, 40, 1); e.set_variable(2, 1, 77);
        msave::Slot s;
        s.seconds = 3661; s.map = 522; s.layer = 1; s.x = 14; s.y = 5; s.dir = 2; s.map_name = "海賊のアジト"; s.f989 = 5; s.dungeon = {1, 90, 56, 0};

        const Bytes image = msave::save(t, 2, g, e, s);
        need(image.size() == msave::slot_size && msave::valid(image), "a written slot is valid");
        const auto p = msave::preview(image);
        need(p && p->chapter == 2 && p->played == 4 && p->cleared == 0 && !p->is_clear() && p->flags == 4 && p->seconds == 3661 && p->map_name == "海賊のアジト" &&
             p->party[0] == 2 && p->party[1] == -1 && p->party[2] == 12, "the preview: chapter, marks of method_1093, place, time, party");

        mparty::GameState g2; g2.member_count = 20;
        for (int k = 0; k < 20; ++k) g2.members[std::size_t(k)].id = k;
        field::EventState e2; msave::Slot s2;
        need(msave::load(image, t, 2, g2, e2, s2), "a slot loads");
        const auto& n = g2.members[2];
        need(n.name == "ソール" && n.job == 3 && n.row == 1 && n.exp == 123456 && n.hp_bonus == 700 && n.mp_bonus == 90 && (n.condition & 8196) == 8196 &&
             n.job_level[3] == 7 && n.job_points[3] == 321 && n.equip[1] == 300 && n.equip[2] == 639 && n.magic_bits[4] == 0x81 && n.hero == 6, "a member comes back");
        need(g2.members[12].job == 23 && g2.gil[0] == 54321 && g2.unlocked_jobs[1] == 0x0F && g2.slots[0][2] == 12, "guest job, gil, jobs, formation come back");
        need(e2.variable(1, 7) == -5 && e2.variable(4, 3) == 99 && e2.flag(3, 40) && e2.variable(2, 1) == 0, "banks 1, 3, 4 are kept, the map's own bank 2 is not");
        need(s2.map == 522 && s2.layer == 1 && s2.x == 14 && s2.y == 5 && s2.dir == 2 && s2.dungeon[1] == 90, "place and return point come back");
        s2.map_name = s.map_name;
        need(msave::save(t, 2, g2, e2, s2) == image, "written again: the same bytes");

        for (std::size_t k = 0; k < image.size(); k += 13) { Bytes bad = image; bad[k] ^= 0x10; if (msave::valid(bad)) { need(false, "a changed byte is refused"); break; } }
        need(!msave::valid(Bytes(image.begin(), image.end() - 1)), "a short image is refused");
        Bytes file(64 + 128 + 2 * msave::slot_size, 0);
        std::copy(image.begin(), image.end(), file.begin() + 64 + 128 + std::ptrdiff_t(msave::slot_size));
        need(msave::slot_image(file, 0).empty() && msave::slot_image(file, 1) == image && msave::slot_image(file, 2).empty(), "the slots inside a dump");

        // Carrying over: only a clear save of an asked chapter; the level offer without the full mark.
        need(msave::needs(t, 3).required && msave::needs(t, 3).level == 25 && !msave::needs(t, 0).required, "which chapters ask for a save");
        need(!msave::can_inherit(t, 3, *p), "a save of a chapter not cleared is refused");
        e.bank5_flags = 1u << 2;
        const Bytes clear = msave::save(t, 2, g, e, s);
        need(msave::can_inherit(t, 3, *msave::preview(clear)) && !msave::offers_level({clear}, t, 3), "a clear save with the full mark: no level offer");
        e.bank5_variables = {0, 0}; e.bank5_flags = 1;
        const Bytes first = msave::save(t, 0, g, e, s);
        need(msave::can_inherit(t, 3, *msave::preview(first)) && msave::offers_level({first}, t, 3), "the Prologue's clear save: the level is offered");
        need(!msave::can_inherit(t, 1, *msave::preview(first)), "a chapter without a mask takes none");

        // ftsave v4 carries the image; v3 files are still read. v5 adds five bytes and the pages of the open world.
        save::Game file4;
        file4.chapter_crc = 7; file4.map = 522; file4.layer = 1; file4.party = g; file4.events = e; file4.image = image; file4.anywhere = false;
        const Bytes v4 = save::encode(file4);
        const auto back = save::decode(v4);
        need(back.image == image && !back.anywhere && back.party.members[12].job == 23, "ftsave v4 round trip with the slot image");
        const auto patched = [](Bytes b, std::size_t drop, int version) {  // without the v4 tail, under another version number
            b.resize(b.size() - 4 - drop);
            b[8] = std::uint8_t(version >> 8); b[9] = std::uint8_t(version);
            const std::uint32_t crc = doja::crc32(b);
            for (int k = 24; k >= 0; k -= 8) b.push_back(std::uint8_t(crc >> k));
            return b;
        };
        const auto old = save::decode(patched(v4, 5 + 3 + msave::slot_size, 3));
        need(old.image.empty() && old.anywhere && old.map == 522, "a v3 file is read: no image, loaded as before");
        const auto four = save::decode(patched(v4, 5, 4));
        need(four.image == image && four.visit == -1 && four.events.pages.empty(), "a v4 file is read: no visit, no pages");
        auto world = file4;
        world.visit = 6;
        world.events.home_page = world.events.page = 4;
        world.events.control_flag(1, 65, 1); world.events.set_variable(4, 3, 12);
        world.events.turn_page(1); world.events.control_flag(3, 169, 1); world.events.set_variable(1, 9, 31);
        world.events.turn_page(4);
        const auto visited = save::decode(save::encode(world));
        need(visited.visit == 6 && visited.events.pages.size() == 1 && visited.events.pages.at(1).f3 == world.events.pages.at(1).f3 &&
             visited.events.pages.at(1).v1[9] == 31 && visited.events.flag(1, 65), "ftsave v5: the visited chapter and the pages");

        // Dusk asks for two saves, one of each side.
        auto two = tables();
        two.chapters[3].v942 = {3, 4, 0, 0, 1, 0, 0, 0}; two.chapters[0].v936 = 3; two.chapters[2].v936 = 4;
        need(msave::sources(t, 3) == 1 && msave::sources(two, 3) == 2, "how many saves a chapter starts from");
        need(msave::fits(two, 3, 0, *msave::preview(first)) && !msave::fits(two, 3, 1, *msave::preview(first)) &&
             msave::fits(two, 3, 1, *msave::preview(clear)) && !msave::fits(two, 3, 2, *msave::preview(clear)), "each save from the side that is asked");
        bool threw = false;
        try { save::decode(patched(v4, 5 + 3 + msave::slot_size, 2)); } catch (const std::exception&) { threw = true; }
        need(threw, "a v2 file is refused");
        file4.image[100] ^= 1; threw = false;
        try { save::decode(save::encode(file4)); } catch (const std::exception&) { threw = true; }
        need(threw, "a damaged image inside a save is refused");
    } catch (const std::exception& e) { std::cerr << "EXCEPTION: " << e.what() << '\n'; ++failures; }
    if (failures == 0) std::cout << "mobile saves contracts passed\n";
    return failures ? 1 : 0;
}
