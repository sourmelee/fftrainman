// Battle layer 3b (part 1): the command window — opening and closing it (method_571 / 572), the
// command list (method_575 / 574 / 809), its states 0..2 and the target selection of
// method_582 (method_584 / 587 / 588 / 589), queuing the chosen command (method_684) and the
// party's action (kind 10, method_766). The list screens (states 3..6: magic, items, hands) are
// the next part. Ported from the research decompile, cross-checked against the jar under
// FFOracle's JVM oracle (tools/trainman/verify_battle.py --keys).
#include "trainman/mobile_battle.hpp"

#include <algorithm>
#include <climits>

namespace trainman::mbattle {
namespace {
constexpr std::uint32_t k_up = 131076, k_down = 524544, k_left = 65552, k_right = 262208;
constexpr std::uint32_t k_ok = 1048608, k_soft1 = 2097152, k_soft2 = 4194304;
}

// ---------------------------------------------------------------------------- keys
void Battle::read_keys(std::uint32_t pressed, std::uint32_t held) {       // class_20's main loop
    k885_ = held;
    k886_ = pressed;
    k888_ = 0;
    if (k886_) { k889_ = k888_ = k886_; k890_ = 3; }
    else if (k885_ && k885_ == k889_ && (k890_ = std::max(k890_ - 1, 0)) == 0) { k888_ = k885_; k890_ = 0; }
}

// ---------------------------------------------------------------------------- the window
void Battle::clear_choice(Actor& a) {                                     // method_685
    a.f781 = 0; a.f782 = 0; a.f786 = 0;
    for (int k = 0; k < 4; ++k) { a.f783[std::size_t(k)] = 0; a.f784[std::size_t(k)] = 0; a.f785[std::size_t(k)] = nullptr; }
}
Actor* Battle::command_pop() {                                            // method_676
    if (f640 == f641) return nullptr;
    Actor* a = f642[std::size_t(f640)];
    f642[std::size_t(f640)] = nullptr;
    f640 = (f640 + 1) % 13;
    return a;
}
void Battle::open_command(Actor& a) {                                     // method_571
    f628 = 0;
    f554 = true;
    f555 = 0; f556 = 0; f557 = 0;
    f558 = &a;
    f562 = 2;
    a.f723 |= 524288;
    f568.fill(0);
    f571.fill(-1); f572.fill(false);
    clear_choice(a);
    if (a.f722 & 2097152) { a.f812 = 0; a.f792 = 0; a.f722 &= -2097153; release_stand(a); a.f753 = a.f754 = a.f755 = 0; }   // 812
    a.f722 &= -8388609;                                                   // 813
    a.f724 &= -257;                                                       // 814
    a.f722 &= -268435457; a.f724 &= -1048577;                             // 815
    if (a.f722 & 16777216) a.f722 &= -16777217;
    if ((a.f722 & 51511296) == 0) { a.f812 = 0; pose(a); }
    sound_requests.push_back({1, 9});                                              // class_1.method_37(9)
}
void Battle::close_command(bool ok) {                                     // method_572
    if (!f554 || f549 != 2) return;
    f573 = false;
    f554 = false;
    f556 = 0;
    if (ok) {
        queue_command(*f558, f559);
        if (g_.f977 == 1 && f558->f685) {                                 // remember the choice (cursor memory)
            mparty::MemberStatus& m = *f558->f685;
            m.f237 = f559;
            for (int k = 0; k < 21; ++k) m.f240[std::size_t(k)] = f568[std::size_t(k)];
            m.f238.fill(-1); m.f239.fill(-1);
            for (int k = 0; k < f558->f782 && k < 4; ++k) {
                m.f238[std::size_t(k)] = f558->f784[std::size_t(k)];
                if (f558->f785[std::size_t(k)]) m.f239[std::size_t(k)] = f558->f785[std::size_t(k)]->f684;
            }
        }
    } else if (!f558) {
        throw JavaException("NullPointer: method_573");                   // the jar's method_573 reads field_558 when it is null
    }
    f558 = nullptr;
    f559 = -1;
    f608 &= -983041;
}
void Battle::queue_command(Actor& a, int command) {                       // method_684
    a.f723 &= -524289;
    if (a.f721 & 192) return;
    a.f781 = command;
    const mdata::Command& c = t_.commands.at(std::size_t(command));
    int len = atb_length(a);                                              // method_702
    if ((c.f503 & 1) == 0) {
        if (c.f503 & 2) len = f605 << 4;
        else if (c.f503 & 4) {
            int n = 0, best = 0, sum = 0;
            for (int k = 0; k < a.f782; ++k) {
                if (a.f783[std::size_t(k)] < 0 || std::size_t(a.f783[std::size_t(k)]) >= t_.magic.size()) continue;   // method_939: null
                const int v = t_.magic[std::size_t(a.f783[std::size_t(k)])].f156 * len / 100;
                sum += v;
                if (v > best) best = v;
                ++n;
            }
            len = n > 1 ? std::max(best, sum * 125 / 100 / n) : best;
        }
    }
    int wait = len * c.f502 / 100;
    if (a.f721 & 1536) wait = std::max(wait, len / 4);
    if (a.f683 && a.f687 == 0 && a.f685)                                  // method_681(a, wait, 5)
        wait = std::max(0, wait * std::min(100, std::max(0, 100 - a.f685->mods[5])) / 100);
    a.f771 = wait;
    a.f770 = 0;
    a.f738 = c.f504;
    a.f723 |= 1048576;
    if (a.f722 & 50331648) a.f722 &= -50331649;
    if ((a.f722 & 1048576) && a.f781 != 3) a.f722 &= -1048577;
    if ((a.f724 & 4) == 0) { release_stand(a); a.f753 = a.f754 = a.f755 = 0; }   // method_661
    if (a.f722 & 2097152) { a.f812 = 0; a.f792 = 0; a.f722 &= -2097153; release_stand(a); a.f753 = a.f754 = a.f755 = 0; }
    a.f722 &= -8388609;
    a.f724 &= -257;
    a.f722 &= -268435457; a.f724 &= -1048577;
    if (c.f505 > 0) { a.f812 = c.f505 - 1; pose(a); }
    if (can_act(a) && (a.f723 & 2097152) == 0 && a.f771 <= 0) {
        a.f723 &= -1048577;
        ready_push(a);
        a.f723 |= 2097152;
    }
}
bool Battle::command_usable(const Actor& a, int command) const {          // method_574
    if (command < 0 || std::size_t(command) >= t_.commands.size()) return false;
    const mdata::Command& c = t_.commands[std::size_t(command)];
    if (a.f721 & c.f506) return false;
    if ((c.f511 & 2048) && (a.f722 & 524288) && a.f761[19] >= 3) return false;
    if (c.f507 != 0) {
        int kinds = 0;
        for (int k = 0; k < 2; ++k)
            if (a.f746[std::size_t(k)] > 0)
                if (const mdata::Item* it = const_cast<Math&>(math_).item(a.f746[std::size_t(k)])) kinds |= 1 << it->f258;
        if ((c.f507 & kinds) == 0) return false;
    }
    return true;
}
void Battle::list_commands(Actor* a) {                                    // method_575 (+ method_809)
    f565 = 0;
    for (int k = 0; k < 64; ++k) f567[std::size_t(k)] = false;
    if (!a) return;
    auto lock = [&](int index, int command) {                             // method_809: field_567 by list index
        if ((f558->f799 & (std::int64_t(1) << command)) == 0) f567.at(std::size_t(index)) = false;
    };
    for (int k = 0; k < 64 && a->f764[std::size_t(k)] >= 0; ++k) {
        const int c = a->f764[std::size_t(k)];
        f566.at(std::size_t(f565)) = c;
        if (a->f765.at(std::size_t(c)) || (a->f722 & 131072)) {
            f567.at(std::size_t(c)) = command_usable(*a, c);
            lock(f565, c);
        }
        ++f565;
    }
    f567[3] = true;
    f567[4] = true;
    lock(3, 3);
    lock(4, 4);
}

// ---------------------------------------------------------------------------- targets
bool Battle::targetable(const Actor* a) const {                           // method_588
    if (!a || !a->f683 || !gfx[std::size_t(a->f684)].obj) return false;
    const int pflags = gfx[std::size_t(a->f684)].obj->pic.flags;
    if (a->f687 == 0) return (a->f722 & 132096) == 0;
    if (a->f687 == 1 && ((a->f721 & 192) || (pflags & 32))) return !a->f800 && (pflags & 32) == 0;
    return true;
}
bool Battle::target_mode(int mode) {                                      // method_589
    f575 = mode;
    if (mode == 0) {
        if (!f576 || f576->f687 != 0) {
            int pick = -1;
            if (targetable(f558)) pick = f558->f684;
            if (pick < 0) for (int k = 0; k < 5; ++k) if (targetable(&actors[std::size_t(k)])) { pick = k; break; }
            if (pick == -1) { f573 = false; return false; }
            f576 = &actors[std::size_t(pick)];
        }
    } else if (mode == 4) {
        if (!f576 || f576->f687 != 1) {
            int pick = -1, bx = -240, by = -320;
            for (int k = 5; k < 13; ++k) {
                Actor& m = actors[std::size_t(k)];
                if (!targetable(&m)) continue;
                const mfx::Picture& p = gfx[std::size_t(k)].obj->pic;
                const int x = m.f813 + p.rw / 2, y = m.f814 - p.rh / 2;
                if (x > bx || (x == bx && y > by)) { bx = x; by = y; pick = k; }
            }
            if (pick == -1) { f573 = false; return false; }
            f576 = &actors[std::size_t(pick)];
        }
    }
    return true;
}
void Battle::party_target_window() {                                      // method_580 (into buffer 1)
    list_paints_.push_back({4, {}});
    f608 |= 524288;
}
void Battle::choose_target(int flags) {                                   // method_587
    int mode = 0;
    f573 = true;
    f574 = flags;
    f576 = nullptr;
    if (f574 & 32) { f576 = f558; f575 = 9; mode = 9; }
    else if (f574 & 64) mode = 8;
    else if (f574 & 128) { if (f574 & 4) mode = 4; else if (f574 & 8) mode = 5; }
    else if (f574 & 1) { mode = 0; party_target_window(); }
    else if (f574 & 2) { mode = 1; party_target_window(); }
    else if (f574 & 4) mode = 4;
    else if (f574 & 8) mode = 5;
    else if (f574 & 16) mode = 11;
    if (f561 && f558->f685) {                                             // the remembered target
        const mparty::MemberStatus& m = *f558->f685;
        const int slot = 3 + f558->f782 * 3;
        if (m.f240.at(std::size_t(slot)) == f568.at(std::size_t(slot))) {
            const int last = m.f238.at(std::size_t(f558->f782));
            bool ok = true;
            switch (last) {
            case 0: ok = (f574 & 1) != 0; break;
            case 1: ok = (f574 & 2) != 0; break;
            case 4: ok = (f574 & 4) != 0; break;
            case 5: ok = (f574 & 8) != 0; break;
            default: break;
            }
            if (ok) {
                mode = last;
                const int t = m.f239.at(std::size_t(f558->f782));
                if (t >= 0 && actors[std::size_t(t)].f683 && (actors[std::size_t(t)].f721 & 128) == 0 && (actors[std::size_t(t)].f722 & 132096) == 0)
                    f576 = &actors[std::size_t(t)];
            }
        }
    }
    target_mode(mode);
    f577 = 1;
}
void Battle::after_command() {                                            // method_584
    const mdata::Command& c = t_.commands.at(std::size_t(f559));
    if (c.f511 & 1024) { f558->f724 |= 1073741824; f558->f724 &= -536870913; open_command(*f558); }
    else if (c.f509 & 1) open_list(true);                                 // method_577(true)
    else if (c.f508 != 0) choose_target(c.f508);
    else close_command(true);
}

// ---------------------------------------------------------------------------- method_582
void Battle::command_menu() {
    ++f555;
    labels.set(0, f557 <= 2 ? 0 : 1);
    if (f577 > 0) --f577;
    Actor* cur = f558;
    if (f562 > 0) { --f562; return; }
    if (f549 != 2 || !cur || (cur->f721 & 7872) || (cur->f722 & 2) || cur->f761[0] > 0 || (cur->f723 & 524288) == 0) {
        sound_requests.push_back({1, 1});
        close_command(false);
        return;
    }
    if (f563 && f557 > 0 && (k886_ & 130) && f640 != f641) {               // the next member's turn first
        Actor* was = cur;
        sound_requests.push_back({1, 1});
        close_command(false);
        Actor* q = command_pop();
        if (q && can_act(*q) && (q->f723 & 524288)) open_command(*q);
        if (was->f722 & 33554432) { was->f812 = 1; pose(*was); }
        command_queue(*was);
        return;
    }
    if ((f557 > 2 || f573) && f557 < 7 && !f567.at(std::size_t(f566.at(std::size_t(f568[0]))))) {
        sound_requests.push_back({1, 1});
        f573 = false;
        f608 &= -983041;
        f557 = 1;
    }
    if (f573) {
        bool chosen = false;
        if (f574 & 32) { f573 = false; chosen = true; }
        else {
            labels.set(f575 == 0 && (f574 & 2) ? 15 : f575 == 1 && (f574 & 1) ? 16 : f575 == 4 && (f574 & 8) ? 15 : f575 == 5 && (f574 & 4) ? 16 : 0, 1);
            if (k886_ & k_soft2) { sound_requests.push_back({1, 1}); f573 = false; }
            else if (k888_ & k_ok) { sound_requests.push_back({1, 1}); f573 = false; chosen = true; }
            else {
                int dir = 0;
                if (k886_ & k_soft1) dir = 16;
                else if (k886_ & k_up) dir = 1;
                else if (k886_ & k_down) dir = 2;
                else if (k886_ & k_left) dir = (f607 & 4) == 0 ? 4 : 8;
                else if (k886_ & k_right) dir = (f607 & 4) != 0 ? 4 : 8;
                if (dir) sound_requests.push_back({1, 1});
                switch (f575) {
                case 0:
                    if (!f576 || f576->f687 != 0 || !targetable(f576)) { sound_requests.push_back({1, 1}); f573 = false; }
                    else if (dir) {
                        if (dir == 8 || dir == 16) { if (f574 & 2) target_mode(1); }
                        else if (dir == 4 && (f574 & 4)) target_mode(4);
                        Actor* from = f576;
                        int pick = -1, best = 320;
                        for (int k = 0; k < 5; ++k) {
                            Actor& p = actors[std::size_t(k)];
                            if (k == from->f684 || !targetable(&p)) continue;
                            if (dir == 1 && p.f814 < from->f814) { const int d = from->f814 - p.f814; if (d < best) { pick = k; best = d; } }
                            else if (dir == 2 && p.f814 > from->f814) { const int d = p.f814 - from->f814; if (d < best) { pick = k; best = d; } }
                        }
                        if (pick < 0) {
                            if (dir == 1) { for (int k = 4; k >= 0; --k) if (k != from->f684 && targetable(&actors[std::size_t(k)])) { pick = k; break; } }
                            else if (dir == 2) { for (int k = 0; k < 5; ++k) if (k != from->f684 && targetable(&actors[std::size_t(k)])) { pick = k; break; } }
                        }
                        if (pick >= 0) f576 = &actors[std::size_t(pick)];
                    }
                    break;
                case 1: {
                    int n = 0;
                    for (int k = 0; k < 5; ++k) if (targetable(&actors[std::size_t(k)])) ++n;
                    if (n <= 0) { sound_requests.push_back({1, 1}); f573 = false; }
                    else if (dir && (dir == 4 || dir == 16) && (f574 & 1)) target_mode(0);
                    break;
                }
                case 4:
                    if (!f576 || f576->f687 != 1 || !targetable(f576)) { sound_requests.push_back({1, 1}); f573 = false; }
                    else if (dir) {
                        Actor* from = f576;
                        int pick = -1, best = 160000;
                        for (int k = 5; k < 13; ++k) {
                            Actor& m = actors[std::size_t(k)];
                            if (k == f576->f684 || !targetable(&m)) continue;
                            if (!((dir == 1 && m.f814 < from->f814) || (dir == 2 && m.f814 > from->f814) ||
                                  (dir == 4 && m.f813 < from->f813) || (dir == 8 && m.f813 > from->f813))) continue;
                            int dx = m.f813 - from->f813, dy = m.f814 - from->f814;
                            if (dir == 1 || dir == 2) dx <<= 1;
                            if (dir == 4 || dir == 8) dy <<= 1;
                            const int d = dx * dx + dy * dy;
                            if (d < best) { pick = k; best = d; }
                        }
                        if (pick >= 0) f576 = &actors[std::size_t(pick)];
                        else if (dir == 8) { if (f574 & 1) target_mode(0); }
                        else if ((dir == 4 || dir == 16) && (f574 & 8)) target_mode(5);
                    }
                    break;
                case 5: {
                    int n = 0;
                    for (int k = 5; k < 13; ++k) if (targetable(&actors[std::size_t(k)])) ++n;
                    if (n <= 0) { sound_requests.push_back({1, 1}); f573 = false; }
                    else if (dir && (dir == 8 || dir == 16) && (f574 & 4)) target_mode(4);
                    break;
                }
                case 8: {
                    int n = 0;
                    for (int k = 0; k < 13; ++k) if (targetable(&actors[std::size_t(k)])) ++n;
                    if (n <= 0) { sound_requests.push_back({1, 1}); f573 = false; }
                    break;
                }
                default: break;
                }
            }
        }
        if (chosen) {
            if (f554) {
                const int flags = t_.commands.at(std::size_t(f559)).f511;
                const int times = (flags & 32) ? 2 : 1;
                for (int k = 0; k < times; ++k) {
                    f558->f784.at(std::size_t(f558->f782)) = f575;
                    f558->f785.at(std::size_t(f558->f782)) = f576;
                    ++f558->f782;
                }
                if ((flags & 16) && f558->f782 < 2) after_command();
                else close_command(true);
            }
        } else if (!f573 && (f557 == 3 || f557 == 4)) {
            open_list(false);                                             // method_577(false)
        }
        return;
    }
    list_commands(cur);
    switch (f557) {
    case 0: {
        f562 = 1;
        f557 = 1;
        abilities(*cur);                                                  // method_653
        list_commands(cur);
        f560 = false;
        f561 = false;
        mparty::MemberStatus* m = cur->f685;
        if (g_.f977 == 1 && m && m->f237 > 0) {
            if (m->f240[0] < f565 && f566.at(std::size_t(m->f240[0])) == m->f237) {
                for (int k = 0; k < 21; ++k) f568[std::size_t(k)] = m->f240[std::size_t(k)];
                f560 = true;
            } else m->f237 = -1;
            f568[2] = 0;
            return;
        }
        if (m) m->f237 = -1;
        return;
    }
    case 1:
        if (k888_ & k_ok) {
            f562 = 1;
            if (!f567.at(std::size_t(f566.at(std::size_t(f568[0]))))) { sound_requests.push_back({1, 3}); return; }
            sound_requests.push_back({1, 1});
            clear_choice(*cur);
            f559 = f566.at(std::size_t(f568[0]));
            f561 = false;
            if (f560 && cur->f685 && f559 == cur->f685->f237) {
                f561 = true;
                for (int k = 3; k < 21; ++k) f568[std::size_t(k)] = cur->f685->f240[std::size_t(k)];
            }
            after_command();
            return;
        }
        if (k886_ & k_right) { sound_requests.push_back({1, 1}); f557 = 2; return; }
        if ((k886_ & k_up) || (k888_ & k_up)) {
            sound_requests.push_back({1, 1});
            if (f568[0] <= 0) { f568[0] = f565 - 1; f568[1] = std::max(0, f568[0] - 6); return; }
            --f568[0];
            if (f568[0] < f568[1]) { f568[1] = f568[0]; return; }
        } else if ((k886_ & k_down) || (k888_ & k_down)) {
            sound_requests.push_back({1, 1});
            if (f568[0] < f565 - 1) {
                ++f568[0];
                if (f568[0] > f568[1] + 6) { f568[1] = f568[0] - 6; return; }
            } else { f568[0] = 0; f568[1] = 0; }
        }
        return;
    case 2: {
        const int c = row_commands[std::size_t(f568[2])];
        if (k888_ & k_ok) {
            f562 = 1;
            clear_choice(*cur);
            if (f567.at(std::size_t(c))) {
                sound_requests.push_back({1, 1});
                f559 = c;
                if (t_.commands.at(std::size_t(c)).f508 == 0) { close_command(true); return; }
                after_command();
                return;
            }
            sound_requests.push_back({1, 3});
            return;
        }
        if (k886_ & k_left) { sound_requests.push_back({1, 1}); f557 = 1; list_commands(cur); return; }
        if ((k886_ & k_up) || (k888_ & k_up)) { sound_requests.push_back({1, 1}); if (--f568[2] < 0) { f568[2] = 1; return; } }
        else if ((k886_ & k_down) || (k888_ & k_down)) { sound_requests.push_back({1, 1}); if (++f568[2] >= 2) f568[2] = 0; }
        return;
    }
    default:
        list_menu(cur);                                                   // states 3..6 (mobile_battle_list.cpp)
        return;
    }
}

// ---------------------------------------------------------------------------- kind 10
bool Battle::cannot_act(Actor& a) {                                       // method_741
    if (f549 != 2) return true;
    if (f608 & 1024) return true;
    if (a.f772 >= 0 && std::size_t(a.f772) < t_.commands.size() && (a.f721 & t_.commands[std::size_t(a.f772)].f506) == 0) return false;
    a.f812 = 0;
    return true;
}
bool Battle::step_forward(Actor& a, int frames) {                         // method_746
    mfx::Obj& o = *gfx[std::size_t(a.f684)].obj;
    if (a.f687 == 0) o.anchor((a.f723 & 32768) ? 200 : 180, a.f814); else o.anchor(a.f813, a.f814);
    return walk_to(a, o.ax, o.ay, frames, -1);
}
bool Battle::spell_allowed(const Actor& a, int spell) const {             // method_752
    const mdata::Magic& m = t_.magic.at(std::size_t(spell));
    if (m.f150 >= 17 && (a.f721 & 32) == 0) return true;
    if ((a.f721 & 8) && (m.f158 & 32)) return false;
    return (a.f721 & 32) == 0 || (m.f158 & 64) != 0;
}
int Battle::combo_spell(Actor& a, int kind, int id) {                     // method_724
    if (a.f687 == 1 || !a.f685) return -1;
    mparty::MemberStatus& m = *a.f685;
    if (m.chara_flags & 2) return -1;                              // field_191
    const mparty::Progression pr(t_, g_);
    for (const mdata::Sec6& s : t_.sec6) {
        if (pr.magic_learned(g_.members.at(std::size_t(m.id)), s.f439)) continue;
        if (math_.rand(256) >= s.f440) continue;
        for (int k = 0; k < 2; ++k) {
            const int i = k << 1;
            if (kind != s.f441[std::size_t(i)] || id != s.f441[std::size_t(i + 1)]) continue;
            const int j = ((k + 1) & 1) << 1;
            bool ok = false;
            switch (s.f441[std::size_t(j)]) {
            case 1: { const int c = s.f441[std::size_t(j + 1)]; ok = a.f765.at(std::size_t(c)) ? command_usable(a, c) : false; break; }
            case 2: { const int sp = s.f441[std::size_t(j + 1)]; ok = ((m.f228.at(std::size_t(sp / 8)) >> (sp % 8)) & 1) ? spell_allowed(a, sp) : false; break; }
            default: break;
            }
            if (ok && spell_allowed(a, s.f439)) return s.f439;
        }
    }
    return -1;
}
void Battle::kind_party(Actor& a) {                                       // method_766
    auto& r = action_row(a);
    const mdata::Command* c = a.f772 >= 0 && std::size_t(a.f772) < t_.commands.size() ? &t_.commands[std::size_t(a.f772)] : nullptr;
    auto need_c = [&]() -> const mdata::Command& { if (!c) throw JavaException("null_command"); return *c; };
    enum { DONE, TAIL_MAIN, TAIL_FLASH } tail = DONE;
    switch (r[2]) {
    case 0:
        a.f749 = 0; a.f748 = 0;
        if (wears(a, 32768)) f609 |= 65536;                               // the jar build (not in the research decompile)
        overlap();                                                        // method_698
        ++r[2];
        if (cannot_act(a)) break;                                         // method_741: nothing more this frame
        if (a.f687 == 0 && (a.f721 & 7920) == 0) {
            if (a.f774 > 0) { a.f779 = a.f775[std::size_t(a.f773)]; a.f780 = a.f775[std::size_t(a.f773)]; }
            int spell = combo_spell(a, 1, a.f772);
            // The jar build skips the spell combination for item-list commands (field_510 bit 0).
            if (spell <= 0 && a.f779 > 0 && (need_c().f510 & 1) == 0) spell = combo_spell(a, 2, a.f779);
            if (spell > 0) {                                              // a combination fires: learn and cast it
                a.f724 |= 134217728;
                const mdata::Magic& m = t_.magic.at(std::size_t(spell));
                mparty::Progression pr(t_, g_);
                mparty::Progression::learn_magic(g_.members.at(std::size_t(a.f685->id)), spell);   // method_1001
                pr.equip_status(*a.f685);                                 // method_918
                abilities(a);                                             // method_653
                int target = 0;
                if (m.f165 & 64) target = 8; else if (m.f165 & 8) target = 5; else if (m.f165 & 4) target = 4;
                else if (m.f165 & 2) target = 1; else if (m.f165 & 1) target = 0; else if (m.f165 & 16) target = 11;
                a.f772 = 5;
                a.f775[std::size_t(a.f773)] = spell;
                a.f784[std::size_t(a.f773)] = target;
                a.f783[std::size_t(a.f773)] = spell;
                a.f776[std::size_t(a.f773)] = target;
                top_message(sys(339), -1);
                r[2] = 500;
                return;
            }
        }
        [[fallthrough]];
    case 1:
        ++r[2];
        if (a.f804 && (need_c().f511 & 1)) { step_forward(a, -1); f610 |= 4; return; }
        [[fallthrough]];
    case 2:
        if (a.f687 == 0 && a.f774 > 0) { a.f779 = a.f775[std::size_t(a.f773)]; a.f780 = a.f775[std::size_t(a.f773)]; }
        if (((need_c().f511 & 4) == 0 || a.f779 <= 0) && (need_c().f511 & 2)) {
            top_message(need_c().name, -1);
            if (cannot_act(a)) { f611 = 10; f610 |= 2; r[2] = 202; return; }
        }
        ++r[2];
        return;
    case 3:
        if (need_c().f511 & 4096) a.f724 |= 2048;
        if (need_c().f511 & 8192) a.f724 |= 4096;
        if (need_c().f511 & 16384) a.f724 |= 32768;
        if (need_c().f511 & 32768) a.f724 |= 262144;
        if (need_c().f511 & 64) a.f724 |= 67108864;
        if (need_c().f513 > 0) script_start(1, &a, 4, need_c().f513 - 1);
        else push_action(a, need_c().f512);
        if (cannot_act(a)) { r[2] = 202; return; }
        r[2] = 100;
        return;
    case 100:
        ++a.f773;
        if (a.f774 > a.f773) { a.f772 = a.f781; a.f778 = a.f786; r[2] = 300; return; }
        r[2] = 200;
        [[fallthrough]];
    case 200:
        ++r[2];
        if (c && (a.f723 & 16777216) == 0 && (a.f724 & 268435456) == 0 && (a.f724 & 67108864) && (c->f511 & 64)) {
            bool joined = false;
            int keep = f647;
            Actor* t = f635[0] ? f635[0] : a.f777[0];
            if (t && a.f687 != t->f687) {
                for (int k = 12; k >= 0; --k) {
                    Actor& o = actors[std::size_t(k)];
                    if (a.f684 == k || !o.f683 || a.f687 != o.f687 || !can_act(o) || (o.f722 & 8388608) == 0) continue;
                    o.f776[std::size_t(o.f773)] = a.f776[0];
                    o.f777[std::size_t(o.f773)] = t;
                    ++o.f774;
                    o.f772 = 1;
                    o.f778 = 0;
                    o.f718 = 50;
                    push_action(o, t_.commands.at(1).f512);
                    o.f723 |= 134217728;
                    if (!joined) { joined = true; keep = f647; }
                }
                if (joined) { top_message(sys(315), -1); f647 = keep; return; }
            }
        }
        [[fallthrough]];
    case 201:
        tail = TAIL_MAIN;
        break;
    case 202:
        ++r[2];
        if ((need_c().f511 & 128) == 0) { a.f722 &= -524289; a.f761[19] = 0; }
        for (int k = 0; k < 13; ++k) {
            Actor& o = actors[std::size_t(k)];
            if (a.f684 != k && o.f683 && a.f687 == o.f687 && (o.f723 & 134217728)) {
                pose(o);
                home(o, -1, false);
                o.f723 &= -134217729;
                o.f718 = 100;
            }
        }
        if ((a.f721 & 1024) && a.f761[34] <= 1) { a.f721 &= -1025; a.f761[34] = 0; }
        if (a.f804 && a.f805 && home(a, -1, false)) { f610 |= 4; return; }
        [[fallthrough]];
    case 203:
        f578 = false;
        finish_action(a);
        if ((a.f723 & 16777216) == 0) a.f812 = 0;
        pose(a);
        return;
    case 300:
        f595 = true; f596 = true;                                         // method_728(true)
        r[2] = 301;
        return;
    case 301:
        if (can_act(a) && (a.f721 & 1536) == 0 && battle_end() == 0) { r[2] = 0; return; }
        r[2] = 200;
        return;
    case 500:
        fx_->flash[0] |= 3; fx_->flash[1] = 0; fx_->flash[2] = 0; fx_->flash[3] = 0; fx_->flash[4] = 176;   // method_602
        fx_->flash[5] = fx_->flash[6] = 1; fx_->flash[0] &= -13;
        f610 |= 16;
        ++r[2];
        [[fallthrough]];
    case 501:
        tail = TAIL_FLASH;
        break;
    case 502:
        fx_->flash[0] &= -64;                                             // method_604
        r[2] = 1;
        return;
    default:
        return;
    }
    if (tail == TAIL_FLASH) {
        hit_effect(6, a);
        f610 |= 8;
        r[2] = 502;
        return;
    }
    if (tail == TAIL_MAIN) {
        ++r[2];
        f610 |= 8;
        f595 = true; f596 = true;
    }
}

}  // namespace trainman::mbattle
