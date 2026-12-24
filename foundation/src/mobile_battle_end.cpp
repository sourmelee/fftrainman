// Layer 3c of the class_16 port: the end of a battle. Victory (method_566: gil, EXP and level-ups,
// AP, job levels and what they teach), defeat (567), escape (568), the fades (569 / 570), the
// treasure window (556) and the hand-over (641), with the fade arrays field_535 / 536 and the
// key wait (method_643). Reimplemented from the jar (CFR of Final_Fantasy_Legends.jar, class c),
// cross-checked against the research decompile; nothing of either is copied here.
#include "trainman/mobile_battle.hpp"

#include <algorithm>

namespace trainman::mbattle {

void Battle::fade_to(std::array<int, 11>& f, int colour, int a0, int a1, int frames, bool reverse) {   // method_602
    f[0] |= 3;
    f[1] = colour; f[2] = colour; f[3] = a0; f[4] = a1;
    f[5] = f[6] = frames;
    if (reverse) f[0] |= 4; else f[0] &= -13;
}
void Battle::key_wait(int frames) {                                       // method_643
    f531 = true;
    f532 = 1048608;                                                       // select | key 5
    f533 = frames;
    f610 |= 1;
}

// class_20.method_950 → method_1052 / 1047: the system message with its tags filled in. The
// battle's own tags are blv (method_789 bank 3 = field_675) and bsv (bank 6); the field's
// variable bank (tmp) and the two user tables (usv / usm) are not reachable from a battle here.
std::string Battle::expand(std::string s) const {                        // class_20.method_1052 / 1047
    if (!doja::assets::has_tags(s)) return s;
    struct Ctx { const Battle* b; };
    Ctx ctx{this};
    auto resolve = [](const std::string& tag, long n, const void* p) -> std::string {
        const Battle& b = *static_cast<const Ctx*>(p)->b;
        const auto in = [n](std::size_t size) { return n >= 0 && std::size_t(n) < size; };
        if (tag == "cha") return in(b.g_.members.size()) ? b.g_.members[std::size_t(n)].name : std::string();
        if (tag == "par") { const int m = b.g_.member_at(int(n)); return m >= 0 && m < 20 ? b.g_.members[std::size_t(m)].name : std::string(); }
        if (tag == "ite") return in(b.t_.items.size()) ? b.t_.items[std::size_t(n)].name : std::string();
        if (tag == "job") return in(b.t_.jobs.size()) ? b.t_.jobs[std::size_t(n)].name : std::string();
        if (tag == "abc") return in(b.t_.commands.size()) ? b.t_.commands[std::size_t(n)].name : std::string();    // field_1018[n].field_500
        if (tag == "abp") return in(b.t_.abilities.size()) ? b.t_.abilities[std::size_t(n)].name : std::string();  // field_1020[n].field_34
        if (tag == "mag") return in(b.t_.magic.size()) ? b.t_.magic[std::size_t(n)].name : std::string();
        if (tag == "blv") return std::to_string(const_cast<Battle&>(b).value(3, int(n)));   // class_16.method_789(3, n)
        if (tag == "bsv") return std::to_string(const_cast<Battle&>(b).value(6, int(n)));   // method_789(6, n)
        return std::string();                                             // tmp / usv / usm: not met in battle texts
    };
    try { s = doja::assets::expand_tags(s, resolve, &ctx); } catch (const std::exception&) {}
    return s;
}
std::string Battle::sys_text(int index) const { return expand(sys(index)); }

namespace {
bool alive(const Actor& a) { return a.f683 && (a.f721 & 192) == 0; }
}

// class_20.method_925: the member's job can still gain levels (and its next level costs AP).
static bool job_can_grow(const mdata::Tables& t, const mparty::GameState& g, const mparty::MemberStatus& m) {
    const auto& jr = t.jobs.at(std::size_t(m.job));
    if ((jr.f255 & 1) == 0 || m.job >= 20) return false;
    const int lv = m.job_level[std::size_t(m.job)];
    if (lv >= 20 || lv >= g.max_job_level || lv >= m.job_cap[std::size_t(m.job)]) return false;
    return jr.f251[std::size_t(lv)] > 0;
}

void Battle::victory() {                                                  // method_566
    mparty::Progression prog(t_, g_);
    switch (f550) {
    case 0:
        if (!f564) { ++f550; return; }
        if ((f604 & 4) == 0 && (f607 & 256) == 0) sound_requests.push_back({0, 37});   // the fanfare
        for (int k = 0; k < 5; ++k) {
            Actor& a = actors[std::size_t(k)];
            if (alive(a) && (a.f722 & 3072) == 0) home(a, -1, true);
        }
        f610 |= 4;
        ++f550;
        return;
    case 1:
        if (!f564) { ++f550; return; }
        for (int k = 0; k < 5; ++k) {
            Actor& a = actors[std::size_t(k)];
            if (!alive(a) || (a.f722 & 3072)) continue;
            gfx[std::size_t(k)].obj->clear_flag(4112);                     // class_4.method_78
            gfx[std::size_t(k)].obj->pic.play(14);                         // the victory pose
        }
        f619 = f620 = f621 = f622 = f623 = 0;                              // method_669
        for (int k = 0; k < 5; ++k) {
            const Actor& p = actors[std::size_t(k)];
            if (!p.f683 || p.f687 != 0 || (p.f721 & 192) || !p.f685) continue;
            f619 += p.f685->mods[11]; f620 += p.f685->mods[10]; f621 += p.f685->mods[12];
            f622 += p.f685->mods[13]; f623 += p.f685->mods[14];
        }
        ++f550;
        return;
    case 2:
        if (f615 > 0) {
            f615 += f615 * f620 / 100;
            f675[0] = f615;
            top_message(sys_text(257), -1);
            key_wait(5);
            g_.gil[std::size_t(g_.item_side)] = std::min(std::max(g_.gil[std::size_t(g_.item_side)] + f615, 0), g_.f986);   // method_893
        }
        ++f550;
        return;
    case 3:
        if (f614 > 0) {
            f614 += f614 * f619 / 100;
            int n = 0;
            for (int k = 0; k < 5; ++k) if (alive(actors[std::size_t(k)])) ++n;
            if (n > 0 && (f614 /= n) <= 0) f614 = 1;
            f675[0] = f614;
            top_message(sys_text(258), -1);
            key_wait(5);
            ++f550;
            f551 = 0;
            return;
        }
        f550 = 100;
        return;
    case 4:
        for (; f551 < 5; ++f551) {
            Actor& a = actors[std::size_t(f551)];
            if (!alive(a)) continue;
            const int mid = g_.member_at(a.f684);                         // method_924: EXP, capped at the level table
            if (mid != -1) {
                mparty::MemberStatus& m = g_.members[std::size_t(mid)];
                m.exp = std::min(std::max(m.exp + f614, 0), prog.level_row(std::max(g_.max_level - 1, 0), 3));
                learned_.clear();                                         // method_923 (field_915 = 0)
                if (prog.level_for_exp(m.exp) > m.level) {
                    prog.job_status(m, false);                            // method_921 → method_907
                    f675[0] = a.f686;
                    top_message(sys_text(259), -1);
                    key_wait(4);
                    ++f551;
                    f552 = 0;
                    return;
                }
            } else learned_.clear();
        }
        f550 = 100;
        [[fallthrough]];
    case 100: {
        bool any = false;
        for (int k = 0; k < 5 && !any; ++k) {
            const Actor& a = actors[std::size_t(k)];
            any = alive(a) && a.f685 && job_can_grow(t_, g_, *a.f685);
        }
        if (any) { f551 = 0; ++f550; } else f550 = 200;
        return;
    }
    case 101:
        if (f616 > 0) {
            f616 += f616 * f621 / 100;
            f675[0] = f616;
            top_message(sys_text(260), -1);
            key_wait(5);
            ++f550;
            return;
        }
        f550 = 200;
        return;
    case 102:
        while (f551 < 5) {
            Actor& a = actors[std::size_t(f551)];
            if (alive(a) && a.f685 && job_can_grow(t_, g_, *a.f685)) {
                auto [gained, report] = prog.add_ap(a.f684, f616);        // method_926
                learned_ = std::move(report);
                if (gained) {
                    f675[0] = a.f686;
                    top_message(sys_text(261), -1);
                    key_wait(4);
                    ++f551;
                    f552 = 0;
                    ++f550;
                    return;
                }
            }
            ++f551;
        }
        f550 = 200;
        return;
    case 103: {
        const Actor& a = actors.at(std::size_t(f551 - 1));
        if (!a.f685) throw JavaException("NullPointerException: job");
        top_message(t_.jobs.at(std::size_t(a.f685->job)).name + sys_text(336), -1);
        key_wait(4);
        f550 = 102;
        if (!learned_.empty()) f550 = 104;
        return;
    }
    case 104:
        while (f552 < int(learned_.size())) {
            const auto [kind, id] = learned_[std::size_t(f552)];
            std::string text;
            bool have = false, shown = true;
            if (kind == 1) {                                              // method_946: null past the table
                if (id >= 0 && std::size_t(id) < t_.abilities.size()) {
                    text = sys_text(317) + "『" + t_.abilities[std::size_t(id)].name + "』" + sys_text(263);
                    have = true;
                } else shown = false;
            } else if (kind == 2) {                                       // method_939: field_1015[id]
                const mdata::Magic& m = t_.magic.at(std::size_t(id));
                text = sys_text(318 + m.f150) + "『" + m.name + "』" + sys_text(262);
                have = true;
            } else if (kind == 3) {
                if (id == 1) { text = sys_text(337); have = true; }
            } else shown = false;
            if (!shown) { ++f552; continue; }
            if (have) {                                                   // method_593(text, 0): no icon in the jar
                top_message(text, -1);
                key_wait(4);
            }
            ++f552;
            return;
        }
        f550 = 102;
        return;
    case 200:
        if (f624 > 0) {
            f578 = false;
            if ((f608 & 2048) == 0) { fade_to(f536, -16777216, 0, 128, 8, false); f610 |= 32; }
        } else if ((f608 & 2048) == 0) { fade_to(f536, -16777216, 0, 255, 16, false); f610 |= 32; }
        ++f550;
        return;
    case 201:
        f546 = f624 > 0 ? 2 : 3;
        return;
    default:
        return;
    }
}

void Battle::defeat() {                                                   // method_567
    switch (f550) {
    case 0:
        top_message(sys_text(253), 10);
        f610 |= 256;
        ++f550;
        return;
    case 1:
        if ((f608 & 2048) == 0) { fade_to(f536, -16777216, 0, 255, 30, false); f610 |= 32; }
        ++f550;
        return;
    case 2:
        if ((f604 & 2) == 0) f679 = 1;
        f546 = 3;
        return;
    default:
        return;
    }
}

void Battle::escape() {                                                   // method_568
    switch (f550) {
    case 0:
        f608 |= 1024;
        f573 = false;
        close_command(false);
        for (int k = 0; k < 5; ++k) {
            Actor& a = actors[std::size_t(k)];
            if (!alive(a)) continue;
            const int ay = gfx[std::size_t(k)].obj->ay;                   // class_4.field_57
            hide_overlay(a);
            walk_to(a, 256, ay, -1, -1);
        }
        f610 |= 4;
        if ((f607 & 64) == 0) sound_requests.push_back({1, 11});           // the escape sound
        ++f550;
        return;
    case 1:
        if ((f608 & 2048) == 0) { fade_to(f536, -16777216, 0, 255, 15, false); f610 |= 32; }
        ++f550;
        return;
    case 2:
        f578 = false;
        f546 = 3;
        return;
    default:
        return;
    }
}

void Battle::fade_out() {                                                 // method_569
    if (f550 == 0) {
        if ((f608 & 2048) == 0) { fade_to(f536, -16777216, 0, 255, 15, false); f610 |= 32; }
        ++f550;
    } else if (f550 == 1) f546 = 3;
}

void Battle::warp_out() {                                                 // method_570
    switch (f550) {
    case 0:
        sound_requests.push_back({7, 43});
        flash_fade_to(-65281, 0, 128, 20, false);
        f610 |= 16;
        ++f550;
        return;
    case 1:
        fade_to(f536, -16777216, 0, 255, 30, false);
        ++f550;
        return;
    case 2:
        f551 += 4;
        frame_fills_.push_back({0, 0, 240, f551, 11});                     // class_0.method_21: this frame only
        frame_fills_.push_back({0, 320 - f551, 240, f551, 11});
        if (f551 >= 120) { f610 |= 32; ++f550; }
        return;
    case 3:
        frame_fills_.push_back({0, 0, 240, 320, 11});
        sound_requests.push_back({7, 0});
        f546 = 3;
        return;
    default:
        return;
    }
}

void Battle::result_window() {                                            // method_556
    switch (f547) {
    case 0: {
        result_rows_.clear();
        for (int k = 0; k < 10; ++k) {
            const int item = f625[std::size_t(k)], count = f626[std::size_t(k)];
            if (item <= 0 || count <= 0 || item >= 640) continue;
            if (std::size_t(item) >= t_.items.size()) throw JavaException("ArrayIndexOutOfBounds: items");
            const bool below = g_.items[std::size_t(g_.item_side)][std::size_t(item)] < 99;   // read before the bag changes
            result_rows_.push_back({item, count, (k & 1) == 0 ? 3 : 120, 30 + 14 * (k >> 1), below});
        }
        result_paint_ = true;
        mparty::Progression prog(t_, g_);
        for (int k = 0; k < 10; ++k)
            if (f625[std::size_t(k)] > 0 && f626[std::size_t(k)] > 0) prog.add_item(f625[std::size_t(k)], f626[std::size_t(k)]);
        key_wait(6);
        f547 = 2;
        return;
    }
    case 2:
        if ((f548 += 24) > 255) { f548 = 255; f547 = 100; }
        return;
    case 100:
        f546 = 3;
        return;
    default:
        return;
    }
}

void Battle::end_battle() {                                               // method_641
    f607 = 0;
    int hp = 0, mp = 0;
    for (int k = 0; k < 5; ++k) {
        const Actor& a = actors[std::size_t(k)];
        if (alive(a) && a.f685) { hp += a.f685->mods[17]; mp += a.f685->mods[18]; }
    }
    for (int k = 0; k < 5; ++k) {
        Actor& a = actors[std::size_t(k)];
        if (!a.f683 || !a.f685) continue;
        mparty::MemberStatus& m = *a.f685;
        const int h = hp + m.mods[15], mm = mp + m.mods[16];
        m.hp = a.f694;
        m.mp = a.f696;
        if ((a.f721 & 192) == 0 && (f608 & 256)) {
            if (h > 0) m.hp += std::max(1, a.f693 * h / 100);
            if (mm > 0) m.mp += std::max(1, a.f695 * mm / 100);
        }
        m.hp = std::min(m.totals[0], m.hp);
        m.mp = std::min(m.totals[1], m.mp);
        if (a.f721 & 2) { a.f721 |= 1; a.f721 &= -3; }
        m.condition = a.f721 & 8447;
        m.custom_gfx = false;
    }
    // The actors' picture swap back (field_817 / 818) and the release of image slots 3..127
    // (class_2.method_74 / 65) are teardown with no state the field reads.
    f545 = 0;
    f546 = 0;
    if ((f604 & 8) && (f608 & 512) && (f604 & 2)) f679 = 3;
    if ((f604 & 4) == 0 && (f607 & 256) == 0) sound_requests.push_back({0, 0});   // f607 is 0 here
    finished_ = true;
    stop_ = Stop::end;
    ready_ = -1;
}

}  // namespace trainman::mbattle
