// Layer 3b-2b of the class_16 port: the command menu's list screens. method_582 states 3 (a
// spell list), 4 (an item list, with the two hands when the command allows them) and 5 / 6 (what
// to hold in the right / left hand), with method_577 (building a list from class_20.method_872),
// 578 / 579 (the windows painted into buffer 1), 581 (which entries can be chosen), 583 (cursor
// steps) and 585 (choosing an item). Reimplemented from the jar (CFR of class c), cross-checked
// with the research decompile; nothing of either is copied here.
#include "trainman/mobile_battle.hpp"

#include <algorithm>
#include <climits>

namespace trainman::mbattle {

namespace {
constexpr std::uint32_t k_ok = 1048608u, k_back = 4194304u;
constexpr std::uint32_t k_left = 65552u, k_right = 262208u, k_up = 131076u, k_down = 524544u;
constexpr std::uint32_t white = 0xFFFFFFFFu, grey = 0xFF808080u;           // -1, -8355712 (namespace scope: MSVC)
}

// class_20.method_872: the entries a list command offers (class_20.field_919, field_915 long).
std::vector<int> Battle::list_for(const mparty::MemberStatus& m, int command, bool all) const {
    std::vector<int> out;
    if (command == 0 || std::size_t(command) >= t_.commands.size()) return out;
    const mdata::Command& c = t_.commands[std::size_t(command)];
    const bool skip_unlearned = (c.f516 & 8) != 0;
    const int width = (c.f509 & 4) ? 3 : 2;
    int filled = 0;
    mparty::Progression prog(t_, g_);
    for (int bit = 0; bit < 20; ++bit) {
        if ((c.f510 & (1 << bit)) == 0) continue;
        if (bit == 0) {                                                   // the bag, in its order
            const auto& order = g_.item_order[std::size_t(g_.item_side)];
            const auto& have = g_.items[std::size_t(g_.item_side)];
            for (int k = 0; k < 640; ++k) {
                const int id = order[std::size_t(k)];
                if (id != 0 && have[std::size_t(id)] > 0 && item_fits(c, t_.items.at(std::size_t(id)), true)) out.push_back(id);
            }
            continue;
        }
        for (std::size_t k = 0; k < t_.magic.size(); ++k) {               // the spells of school `bit`
            if (t_.magic[k].f150 != bit) continue;
            if (prog.magic_learned(g_.members.at(std::size_t(m.id)), int(k))) {      // method_1000
                if (all || (c.f509 & 8192) == 0 || ((m.f228.at(k / 8) >> (k % 8)) & 1)) {   // method_1003
                    out.push_back(int(k));
                    filled = std::max(filled, int(out.size()));
                }
            } else if (!skip_unlearned) out.push_back(0);
        }
        // Pad to whole rows past the last usable spell; trailing unlearned entries are dropped.
        out.resize(std::size_t(filled), 0);
        while (filled % width != 0) { out.push_back(0); ++filled; }
    }
    return out;
}
// class_20.method_869: the command can use the item.
bool Battle::item_fits(const mdata::Command& c, const mdata::Item& it, bool battle) const {
    bool ok = false;
    if ((c.f509 & 256) && (it.f266 & 4) && (!battle || it.f258 <= 0 || it.f258 > 23)) ok = true;
    if ((c.f509 & 1024) && (it.f266 & 64)) ok = true;
    if ((c.f509 & 2048) && (it.f266 & 128)) ok = true;
    if ((c.f509 & 4096) && (it.f266 & 256)) ok = true;
    return ok;
}

void Battle::open_list(bool fresh) {                                      // method_577
    const mdata::Command& c = t_.commands.at(std::size_t(f559));
    f569 = (c.f509 & 4) ? 3 : 2;
    bool hands_first = false;
    if (fresh) {
        const int base = f558->f782 * 3;
        if (!f561) { f568[std::size_t(3 + base)] = 0; f568[std::size_t(5 + base)] = 0; }
        f568[std::size_t(4 + base)] = INT_MIN;
        f570 = -1;
        f571.fill(-1);
        f572.fill(false);
        f556 = c.f509;
        if (c.f510 & 1) hands_first = true;
        const auto entries = list_for(g_.members.at(std::size_t(f558->f686)), f559, (f558->f724 & 1073741824) != 0);
        const int count = int(entries.size());
        int n = 0;
        for (int k = 0; k < count; ++k) {
            // A row whose first three entries are empty is skipped whole (the jar reads three even
            // for two-column lists).
            if (k + f569 < count && k % f569 == 0 && entries[std::size_t(k)] == 0 && entries[std::size_t(k + 1)] == 0 && entries[std::size_t(k + 2)] == 0)
                k += f569 - 1;
            else f571.at(std::size_t(n++)) = entries[std::size_t(k)];
        }
        const int v = std::max(n, f569);
        f570 = (v / f569 + v % f569) * f569;
    }
    list_paints_.push_back({1, {}});                                     // black over buffer 1's lower area
    if (!hands_first && (fresh || f557 != 4)) {
        f557 = 3;
        list_paints_.push_back({3, f558 ? f558->f685->name : std::string()});   // method_579
        if (f558) f608 |= 262144;
    } else {
        f557 = 4;
        list_paints_.push_back({2, {}});                                 // method_578
        f608 |= 131072;
    }
    f608 = (f608 | 65536) & -524289;
    list_usable();
}

void Battle::list_usable() {                                              // method_581
    const int base = f558->f782 * 3;
    const int first = std::max(0, f568[std::size_t(5 + base)] * f569 - 4 * f569);
    const int last = std::min(first + 4 * f569 + (4 * f569 << 1) + 2, f570);
    for (int k = 0; k < last; ++k) f572.at(std::size_t(k)) = false;
    if (f557 >= 4 && f557 <= 6) {
        mparty::Progression prog(t_, g_);
        const auto& have = g_.items[std::size_t(g_.item_side)];
        for (int k = first; k < last; ++k) {
            const int id = f571.at(std::size_t(k));
            const int slot = f557 == 5 ? 0 : 1;
            const bool held = id > 0 && have.at(std::size_t(id)) > 0;
            if (f557 != 4) { if (id == 0 || (held && prog.can_equip(id, slot, f558->f686, true))) f572[std::size_t(k)] = true; }
            else if (held) f572[std::size_t(k)] = true;
        }
        return;
    }
    for (int k = first; k < last; ++k) {
        const int id = f571.at(std::size_t(k));
        if (id <= 0 || std::size_t(id) >= t_.magic.size()) continue;
        const mdata::Magic& m = t_.magic[std::size_t(id)];
        const auto& member = g_.members.at(std::size_t(f558->f685->id));
        if (!((f558->f724 & 1073741824) || ((member.f228.at(std::size_t(id / 8)) >> (id % 8)) & 1))) continue;   // method_1004
        if (!spell_allowed(*f558, id)) continue;
        const int cost = spell_cost(*f558, m);
        if (m.f153 == 0 || ((m.f153 == 1 || m.f153 == 2) && f558->f696 >= cost)) f572[std::size_t(k)] = true;
    }
}

int Battle::list_step() {                                                 // method_583
    int v = 0;
    if ((k886_ & k_left) || (k888_ & k_left)) --v;
    else if ((k886_ & k_right) || (k888_ & k_right)) ++v;
    else if ((k886_ & k_up) || (k888_ & k_up)) v = -f569;
    else if ((k886_ & k_down) || (k888_ & k_down)) v = f569;
    if (v != 0) sound_requests.push_back({1, 1});
    return v;
}

bool Battle::choose_item() {                                              // method_585
    const int base = f558->f782 * 3;
    const int at = f568[std::size_t(3 + base)];
    int id = -1;
    bool hand = false;
    if (at < 0) { hand = true; id = f558->f746.at(std::size_t(at + 2)); }
    else if (f572.at(std::size_t(at))) id = f571[std::size_t(at)];
    if (id <= 0 || std::size_t(id) >= t_.items.size()) return false;
    const mdata::Command& c = t_.commands.at(std::size_t(f559));
    const mdata::Item& it = t_.items[std::size_t(id)];
    if (!item_fits(c, it, false)) return false;
    int target;
    if (c.f511 & 256) { f558->f786 = 3; target = t_.magic.at(std::size_t(it.f267)).f165; }
    else if (c.f511 & 512) { f558->f786 = 4; target = t_.magic.at(std::size_t(it.f268)).f165; }
    else { f558->f786 = 2; target = it.f265; }
    f558->f783.at(std::size_t(f558->f782)) = id;
    if (c.f511 & 8) { choose_target(c.f508); return true; }
    if (target == 0) {
        if (hand) choose_target(5);
        else close_command(true);
        return true;
    }
    choose_target(target);
    return true;
}

// method_582 states 3..6.
void Battle::list_menu(Actor* cur) {
    const int base = cur->f782 * 3;
    int& at = f568[std::size_t(3 + base)];
    int& mark = f568[std::size_t(4 + base)];
    int& top = f568[std::size_t(5 + base)];
    switch (f557) {
    case 3: {
        const mdata::Command& c = t_.commands.at(std::size_t(f559));
        if (k886_ & k_back) {
            sound_requests.push_back({1, 1});
            f557 = 1;
            list_commands(cur);
            f608 &= -983041;
            if (!f558) throw JavaException("NullPointer: method_573");
            return;
        }
        list_usable();
        if (!(k888_ & k_ok)) {
            int next;
            if ((next = list_step()) != 0 && (next += at) >= 0 && next < f570) {
                if (next < top * f569) top = next / f569;
                else if (next > (top + 3) * f569) top = next / f569 - 3;
                at = next;
            }
            return;
        }
        f562 = 1;
        if (f571.at(std::size_t(at)) > 0 && f572.at(std::size_t(at))) {
            sound_requests.push_back({1, 1});
            const int id = f571[std::size_t(at)];
            if (std::size_t(id) < t_.magic.size()) {
                cur->f783.at(std::size_t(cur->f782)) = id;
                cur->f786 = 1;
                if (c.f511 & 8) { choose_target(c.f508); return; }
                choose_target(t_.magic[std::size_t(id)].f165);
                return;
            }
        } else sound_requests.push_back({1, 3});
        return;
    }
    case 4: {
        const int was = at, marked = mark;
        if (k886_ & k_back) {
            sound_requests.push_back({1, 1});
            cur->f786 = 0;
            if (marked != INT_MIN) { mark = INT_MIN; return; }
            f557 = 1;
            list_commands(cur);
            f608 &= -983041;
            if (!f558) throw JavaException("NullPointer: method_573");
            return;
        }
        list_usable();
        if (k888_ & k_ok) {
            f562 = 1;
            if (was >= 0 && f571.at(std::size_t(was)) <= 0) {
                sound_requests.push_back({1, 3});
                mark = INT_MIN;
                return;
            }
            sound_requests.push_back({1, 1});
            if (was >= 0) { if (!choose_item()) sound_requests.push_back({1, 3}); return; }
            if (marked == INT_MIN) { mark = at; return; }              // a hand: mark it for a swap
            if (marked != was) {
                if (was < 0 && marked < 0) {                               // swap the two hands
                    mparty::MemberStatus& m = *cur->f685;
                    if ((m.equip_lock & 1) == 0 && (m.equip_lock & 2) == 0) {
                        std::swap(m.equip[0], m.equip[1]);
                        mparty::Progression(t_, g_).equip_status(g_.members.at(std::size_t(cur->f686)));   // method_918
                        member_stats(*cur, cur->f686);                     // method_651
                        hands(*cur);                                       // method_650
                        open_list(true);
                        at = was;
                        list_usable();
                        return;
                    }
                }
                sound_requests.push_back({1, 3});
                return;
            }
            if (!choose_item()) sound_requests.push_back({1, 3});
            return;
        }
        int step;
        if ((step = list_step()) == 0) return;
        int next = was + step;
        if (std::abs(step) != 2 && ((was < 0 && next >= 0) || (was >= 0 && next < 0))) return;
        if ((f556 & 2) == 0 || next < -2 || next >= 0) {
            if (next < 0 || next >= f570) return;
            if (was < 0 && marked != INT_MIN && marked < 0) {              // into the hand list
                if (cur->f685->equip_lock & (1 << (marked + 2))) { sound_requests.push_back({1, 3}); return; }
                const int slot = marked == -2 ? 0 : 1;
                const mparty::MemberStatus& m = g_.members.at(std::size_t(cur->f686));
                f557 = slot == 0 ? 5 : 6;
                at = slot;
                mark = INT_MIN;
                top = 0;
                f570 = -1;
                f571.fill(-1);
                f572.fill(false);
                mparty::Progression prog(t_, g_);
                const auto& order = g_.item_order[std::size_t(g_.item_side)];
                const auto& have = g_.items[std::size_t(g_.item_side)];
                int n = 0;
                for (int k = 0; k < 640; ++k) {
                    const int id = order[std::size_t(k)];
                    if (id > 0 && have[std::size_t(id)] > 0 && prog.can_equip(id, slot, cur->f686, true)) f571[std::size_t(n++)] = id;
                }
                if (m.equip[std::size_t(slot)] > 0 && have.at(std::size_t(m.equip[std::size_t(slot)])) < 99) {   // "remove"
                    if ((n & 1) == 0) ++n;
                    f571[std::size_t(n++)] = 0;
                }
                if (n < 2) n = 2;
                f570 = (n / 2 + n % 2) << 1;
                list_usable();
                list_paints_.push_back({2, {}});                         // method_578
                f608 |= 131072;
                f608 = (f608 | 65536) & -524289;
                return;
            }
            if (next < top << 1) top = next / 2;
            else if (next > (top + 4) << 1) top = next / 2 - 4;
        }
        at = next;
        return;
    }
    case 5: case 6: {
        const int slot = f557 == 5 ? 0 : 1;
        if (k886_ & k_back) {
            sound_requests.push_back({1, 1});
            open_list(true);
            at = slot == 0 ? -2 : -1;
            list_usable();
            return;
        }
        list_usable();
        if (k888_ & k_ok) {
            f562 = 1;
            if (!f572.at(std::size_t(at))) { sound_requests.push_back({1, 3}); return; }
            mparty::MemberStatus& m = g_.members.at(std::size_t(cur->f686));
            const int id = f571[std::size_t(at)];
            mparty::Progression prog(t_, g_);
            bool done = false;
            if ((m.equip_lock & (1 << slot)) == 0) {
                if (id == 0) {
                    if (prog.add_item(m.equip[std::size_t(slot)], 1) == 0) { m.equip[std::size_t(slot)] = 0; done = true; }
                } else if (id > 0 && prog.equip(id, slot, cur->f686)) done = true;
            } else sound_requests.push_back({1, 3});
            if (done) {
                sound_requests.push_back({1, 1});
                prog.equip_status(m);                                     // method_918
                member_stats(*cur, cur->f686);                            // method_651
                hands(*cur);                                              // method_650
                open_list(true);
                at = slot == 0 ? -2 : -1;
                list_usable();
                return;
            }
            sound_requests.push_back({1, 3});
            return;
        }
        int step;
        if ((step = list_step()) == 0) return;
        const int next = at + step;
        if (!(std::abs(step) == 2 || at < 0 || next >= 0)) return;
        if (next >= -2 && next < 0) {
            open_list(true);
            at = next;
            mark = slot == 0 ? -2 : -1;
            list_usable();
        } else if (next >= 0 && next < f570) {
            if (next < top << 1) top = next / 2;
            else if (next > (top + 4) << 1) top = next / 2 - 4;
            at = next;
        }
        return;
    }
    default:
        return;
    }
}

// method_555 for states 3..6 (the class_0 queue at priority 9, the hands at 10).
void Battle::draw_list(const DrawQueue& add, mui::Painter& p) {
    const int base = f558->f782 * 3;
    const int at = f568[std::size_t(3 + base)], top = f568[std::size_t(5 + base)];
    int mark = f568[std::size_t(4 + base)];
    const auto& have = g_.items[std::size_t(g_.item_side)];
    auto hand = [&](int x, int y, int alpha) { add(10, [&p, x, y, alpha] { p.icon(x, y, 8, 40, 16, 16, 0, alpha); }); };   // method_961
    auto arrows = [&](int x, int y, int h, bool up, bool down) {        // method_576
        const int ab = f598 / 6 % 2;
        if (up) add(10, [&p, x, y, ab] { p.icon(x - 4, y, 64 + (ab << 4), 0, 8, 6); });
        if (down) add(10, [&p, x, y, h, ab] { p.icon(x - 4, y + h - 6, 72 + (ab << 4), 0, 8, 6); });
    };
    auto lines = [&](const std::string& text, int x, int y) {            // class_0.method_12 → class_20.method_988
        int line = 0;
        std::size_t from = 0;
        while (true) {
            const auto nl = text.find('\n', from);
            const std::string part = text.substr(from, nl == std::string::npos ? std::string::npos : nl - from);
            const int yy = y + line * 14;
            add(9, [&p, part, x, yy] { p.text(part, x, yy, 9, 0xFFFFFFFFu); });
            if (nl == std::string::npos) break;
            from = nl + 1;
            ++line;
        }
    };
    auto item_row = [&](const mdata::Item& it, int x, int y, bool ok) {  // method_586
        const int kind = it.f258;                                         // class_20.field_873 is the identity below 24
        if (kind > 0 && kind < 24) add(9, [&p, x, y, kind, ok] { p.icon(x, y + 2, 8 * (kind - 1), ok ? 8 : 16, 8, 8); });
        const std::string name = it.name;
        add(9, [&p, name, x, y, ok] { p.text(name, x + 8, y, 0, ok ? white : grey); });
    };
    auto count = [&](int n, int x, int y, bool ok) {
        const std::string s = std::to_string(n);
        add(9, [&p, s, x, y, ok] { p.text(s, x, y, 12, ok ? white : grey); });
    };
    switch (f557) {
    case 3: {
        int sel = -1;
        const int first = top * f569;
        for (int i = 0; i < 4 * f569 && first + i < f570; ++i) {
            const int id = f571.at(std::size_t(first + i));
            if (id <= 0 || std::size_t(id) >= t_.magic.size()) continue;
            const mdata::Magic& m = t_.magic[std::size_t(id)];
            const int x = 10 + i % f569 * (220 / f569), y = 215 + 15 * (i / f569);
            const bool ok = f572[std::size_t(first + i)];
            if (m.f150 <= 3) { const int sx = (m.f150 + 24 - 2) << 3; add(9, [&p, x, y, sx, ok] { p.icon(x, y + 2, sx, ok ? 8 : 16, 8, 8); }); }
            const std::string name = m.name;
            add(9, [&p, name, x, y, ok] { p.text(name, x + 8, y, 0, ok ? white : grey); });
            if (at == first + i) sel = id;
        }
        int rel;
        if (!f573 && (rel = at - top * f569) >= 0 && rel < 4 * f569) {
            const int x = 14 + rel % f569 * (220 / f569), y = 215 + 15 * (rel / f569);
            hand(x - 16, y + 6 - 4, 255);
        }
        arrows(120, 210, 70, top > 0, top + 4 < f570 / f569);
        if (sel > 0) {
            const mdata::Magic& m = t_.magic[std::size_t(sel)];
            lines(m.description, 8, 287);
            if (m.f153 == 1 || m.f153 == 2) {
                const std::string unit = sys(m.f153 == 2 ? 142 : 141), label = sys(21);
                const std::string mp = std::to_string(f558->f696), mmp = std::to_string(f558->f695), cost = std::to_string(spell_cost(*f558, m));
                add(9, [&p, unit] { p.text(unit, 176, 191, 0, white); });
                add(9, [&p, label] { p.text(label, 82, 191, 0, white); });
                add(9, [&p, mp] { p.text(mp, 136, 191, 12, white); });
                add(9, [&p] { p.text("/", 136, 191, 0, white); });
                add(9, [&p, mmp] { p.text(mmp, 166, 191, 12, white); });
                add(9, [&p, cost] { p.text(cost, 230, 191, 12, white); });
            }
        }
        return;
    }
    case 4: {
        int sel = -1, alpha = 0;
        const mdata::Command& c = t_.commands.at(std::size_t(f559));
        if (mark != INT_MIN && (alpha = f598 % 2 == 0 ? 255 : 0) == 0) mark = INT_MIN;
        const int first = std::max(0, top << 1);
        for (int i = 0; i < 10 && first + i < f570; ++i) {
            int id;
            if ((at >= 0 || i >= 4) && (id = f571.at(std::size_t(first + i))) > 0) {
                const int x = (i & 1) == 0 ? 3 : 120, y = 194 + 16 * (i >> 1);
                const bool ok = f572[std::size_t(first + i)] && have.at(std::size_t(id)) > 0;
                item_row(t_.items.at(std::size_t(id)), x, y, ok);
                count(have[std::size_t(id)], x + 116, y, ok);
                if (at == first + i) sel = id;
            }
        }
        if (at < 0) {
            add(9, [&p] { p.window(0, 184, 240, 36); });                   // class_0.method_23
            mparty::Progression prog(t_, g_);
            const auto& m = g_.members.at(std::size_t(f558->f685->id));
            for (int k = 0; k < 2; ++k) {
                const int x = 8 + k % 2 * 120;
                const std::uint32_t colour = prog.slot_free(k, f558->f685->id) ? white : grey;
                bool two_handed = false;                                  // class_5.method_158
                if (const int e = m.equip[std::size_t(k)]) {
                    const auto& it = t_.items.at(std::size_t(e));
                    two_handed = (it.f269 & 1) || ((m.f206 & 2) && (it.f269 & 2));
                }
                const std::string label = sys_text(two_handed ? 73 : k + 74);
                add(9, [&p, label, x, colour] { p.text(label, x, 189, 0, colour); });
                const int held = f558->f746[std::size_t(k)];
                if (held > 0 && std::size_t(held) < t_.items.size()) {
                    item_row(t_.items[std::size_t(held)], 8 + k * 120, 203, true);
                    if (at + 2 == k) sel = held;
                }
            }
        }
        if (!f573) {
            if (at < 0) {
                int r;
                if (mark != INT_MIN && (r = mark + 2) >= 0 && r < 2) hand(14 + r % 2 * 120 - 16, 201, alpha);   // method_962
                if ((r = at + 2) >= 0 && r < 2) hand(16 + r % 2 * 120 - 16, 203, 255);
            } else {
                int r;
                if (mark != INT_MIN && (r = mark - (top << 1)) >= 0 && r < 10) hand(14 + (r % 2 == 0 ? 0 : 116) - 16, 194 + 16 * (r / 2) + 2 - 4, alpha);
                if ((r = at - (top << 1)) >= 0 && r < 10) hand(16 + (r % 2 == 0 ? 0 : 116) - 16, 194 + 16 * (r / 2) + 4 - 4, 255);
            }
        }
        arrows(120, 184, 96, at >= 0 && ((f556 & 2) || top > 0), top + 5 < f570 / 2);
        if (sel > 0) {
            const mdata::Item& it = t_.items.at(std::size_t(sel));
            const std::string text = (c.f511 & 256) ? t_.magic.at(std::size_t(it.f267)).description
                                   : (c.f511 & 512) ? t_.magic.at(std::size_t(it.f268)).description : it.description;
            lines(text, 8, 287);
        }
        return;
    }
    case 5: case 6: {
        int sel = -1;
        const int first = std::max(0, top << 1);
        for (int i = 0; i < 10 && first + i < f570; ++i) {
            const int x = (i & 1) == 0 ? 3 : 120, y = 194 + 16 * (i >> 1);
            const int id = f571.at(std::size_t(first + i));
            if (id > 0) {
                const bool ok = f572[std::size_t(first + i)] && have.at(std::size_t(id)) > 0;
                item_row(t_.items.at(std::size_t(id)), x, y, ok);
                count(have[std::size_t(id)], x + 116, y, ok);
                if (at == first + i) sel = id;
            } else if (id == 0) {
                const std::string remove = sys(113);
                add(9, [&p, remove, x, y] { p.text(remove, x + 8, y, 0, white); });
            }
        }
        int r;
        if ((r = at - (top << 1)) >= 0 && r < 10) hand(16 + (r % 2 == 0 ? 0 : 116) - 16, 194 + 16 * (r / 2) + 4 - 4, 255);
        arrows(120, 184, 96, true, top + 5 < f570 / 2);
        if (sel > 0) lines(t_.items.at(std::size_t(sel)).description, 8, 287);
        return;
    }
    default:
        return;
    }
}

}  // namespace trainman::mbattle
