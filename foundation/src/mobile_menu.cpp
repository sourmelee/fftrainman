// The Mobile menus' logic (class_5.method_87 and its screens, class_20's lists and dialog);
// see mobile_menu.hpp. Method and field numbers in comments are the decompile's.
#include "trainman/language.hpp"
#include "trainman/mobile_menu.hpp"
#include <algorithm>
#include <climits>
#include <stdexcept>

namespace trainman::mmenu {
namespace {
constexpr std::uint32_t k_up = 131076, k_down = 524544, k_left = 65552, k_right = 262208, k_ok = 1048608, k_soft1 = 2097152, k_soft2 = 4194304;
constexpr std::uint32_t k_prev = 130, k_next = 520, k_sides = 327760, k_vertical = 655620, k_any = 8324094;   // 1 / 7, 3 / 9, ...
constexpr bool picks_member[10] = {true, true, false, true, true, true, false, false, false, false};        // field_87
constexpr int equip_orders[15] = {0, 1, 2, 0, 1, 2, 1, 5, 2, 1, 5, 2, 1, 5, 2};                             // field_88
constexpr int refit_orders[5] = {0, 0, 1, 1, 1};                                                            // field_90
constexpr int icon_of_kind[26] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 26, 0};
std::vector<std::string> characters(const std::string& s) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const std::size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        out.push_back(s.substr(i, n));
        i += n;
    }
    return out;
}
int code_point(const std::string& c) {
    if (c.empty()) return 0;
    const auto b = [&](std::size_t k) { return k < c.size() ? static_cast<unsigned char>(c[k]) & 0x3F : 0; };
    const unsigned char a = static_cast<unsigned char>(c[0]);
    if (a < 0x80) return a;
    if (a < 0xE0) return (a & 0x1F) << 6 | b(1);
    if (a < 0xF0) return (a & 0x0F) << 12 | b(1) << 6 | b(2);
    return (a & 7) << 18 | b(1) << 12 | b(2) << 6 | b(3);
}
std::string utf8(int cp) {
    std::string s;
    if (cp < 0x80) s += char(cp);
    else if (cp < 0x800) { s += char(0xC0 | cp >> 6); s += char(0x80 | (cp & 0x3F)); }
    else { s += char(0xE0 | cp >> 12); s += char(0x80 | (cp >> 6 & 0x3F)); s += char(0x80 | (cp & 0x3F)); }
    return s;
}
}  // namespace

Menu::Menu(mfield::Field& field, mui::JarImages jar)
    : field_(field), g_(field.party), t_(field.tables()), prog_(field.tables(), field.party), jar_(jar), f919(641), f920(641),
      f1022(field.tables().commands.size()), f1023(field.tables().commands.size() + 1) {
    layout_ = field.chapter().section(15);
    if (const doja::Bytes* b = field.chapter().find("btlanm.dat")) btlanm_ = *b;
    f144.fill(-1);
    const doja::Bytes h = field.chapter().section(11);                      // method_1134: the help texts
    std::size_t p = 0;
    const auto u8 = [&] { return p < h.size() ? int(h[p++]) : 0; };
    for (int n = u8(), k = 0; k < n; ++k) {
        std::vector<std::string> topic;
        for (int m = u8(), i = 0; i < m && p < h.size(); ++i) {
            const std::size_t len = std::min<std::size_t>(std::size_t(u8()), h.size() - p);
            topic.push_back(doja::assets::cp932_to_utf8(h.data() + p, len));
            p += len;
        }
        if (lang::active()) {                                               // another language has other lines: the topic as a whole
            std::string all;
            for (const auto& line : topic) all += line;
            if (const auto* t = lang::loaded()->find(lang::help, all)) {
                topic.clear();
                for (std::size_t s = 0; s <= t->size();) { const auto e = std::min(t->find('\n', s), t->size()); topic.push_back(t->substr(s, e - s)); s = e + 1; }
            }
        }
        help_.push_back(std::move(topic));
    }
}

// ------------------------------------------------------------------------------- text
std::string Menu::expand(const std::string& s) const {                      // class_20.method_1052 / 1047
    if (!doja::assets::has_tags(s)) return s;
    auto resolve = [](const std::string& tag, long n, const void* ctx) -> std::string {
        const Menu& m = *static_cast<const Menu*>(ctx);
        const auto in = [n](std::size_t size) { return n >= 0 && std::size_t(n) < size; };
        if (tag == "usv") return in(16) ? std::to_string(m.u_int_[std::size_t(n)]) : std::string();
        if (tag == "usm") return in(16) ? m.u_str_[std::size_t(n)] : std::string();
        return m.field_.expand("<" + tag + std::to_string(n) + ">");
    };
    try { return doja::assets::expand_tags(s, resolve, this); } catch (const std::exception&) { return s; }
}

// ------------------------------------------------------------------------------- the dialog
void Menu::ask(int choice, const std::string& message, int cursor, int keys, bool dim) {   // method_1124
    dialog_ = Dialog{true, false, choice, 0, 100, cursor, keys, -1, dim, message};
}
void Menu::dialog_frame() {                                                 // the main loop while field_1052 is set
    Dialog& d = dialog_;
    if (d.state == 0) { d.state = 1; return; }
    if (d.state == 2) { d.on = false; return; }
    if (d.choice == 0 && in_.pressed != 0) {
        d.result = 100;
        se(d.sound > 0 ? d.sound : 1);
        se(1);
        d.state = 2;
        return;
    }
    if (d.choice == 1 && repeat(k_vertical)) { se(1); d.cursor = ((d.cursor - 100 + 1) & 1) + 100; }
    if (pressed(k_ok) || (d.keys == 1 && pressed(k_soft2))) {
        se(d.sound > 0 && d.cursor == 100 ? d.sound : 1);
        d.result = d.choice == 0 ? 100 : d.cursor;
        d.state = 2;
    } else if (d.keys == 2 && pressed(k_soft2)) { se(1); d.result = 102; d.state = 2; }
}

// ------------------------------------------------------------------------------- lists
int Menu::slot_from(int slot, int step) const {
    int k = (slot + 5) % 5;
    for (int n = 0; n < 5 && g_.member_at(k) == -1; ++n) k = (k + step + 5) % 5;
    return k;
}
void Menu::heal_hp(int slot, int n) { if (Member* m = at(slot)) m->hp = std::min(std::max(m->hp + n, 0), m->totals[0]); }
void Menu::heal_mp(int slot, int n) { if (Member* m = at(slot)) m->mp = std::min(std::max(m->mp + n, 0), m->totals[1]); }
int Menu::power(const Member& m) const { return m.totals[7] + (m.level + 1) / 4 + m.totals[2] + 3; }
void Menu::pay(int n) { int& gold = g_.gil[std::size_t(g_.item_side)]; gold = std::min(std::max(gold + n, 0), g_.f986); }

int Menu::bag_list() {
    f914 = 4; f915 = f916 = f917 = f918 = 0;
    f921.fill(0);
    for (int k = 0; k < 640; ++k) {
        const int id = bag_at(k);
        if (id == 0) continue;
        const mdata::Item* it = item(id);
        f919[std::size_t(f915)] = id;
        f920[std::size_t(f915)] = it && it->f258 < 26 ? icon_of_kind[it->f258] : 0;
        if (it && !(it->f269 & 8)) show(f915);
        ++f915;
    }
    return f915;
}
void Menu::waiting_list() {                                                 // the members who wait outside the party
    std::vector<int> found{0};
    for (int k = 0; k < 24; ++k)
        if ((g_.f1005[std::size_t(k / 8)] >> (k % 8) & 1) && g_.slot_of(k) == -1) found.push_back(k);
    f915 = int(found.size());
    std::vector<int> unique;
    for (int v : found) if (std::find(unique.begin(), unique.end(), v) == unique.end()) unique.push_back(v);
    for (std::size_t k = 0; k < unique.size(); ++k) f919[k] = unique[k];
    f919[0] = -1;
}
void Menu::sort(std::vector<int>& values, int from, int to) {               // an in-place quicksort: equal keys keep its own order
    if (from >= to) return;
    std::vector<std::pair<int, int>> todo{{from, to}};
    auto& key = f922;
    while (!todo.empty()) {
        const auto [lo, hi] = todo.back();
        todo.pop_back();
        if (lo >= hi) continue;
        int a = lo, b = hi;
        const std::int64_t pivot = (key[std::size_t(lo)] + key[std::size_t(lo + (hi - lo) / 2)] + key[std::size_t(hi)]) / 3;
        for (;;) {
            while (key[std::size_t(a)] < pivot) ++a;
            while (key[std::size_t(b)] > pivot) --b;
            if (a >= b || key[std::size_t(a)] == key[std::size_t(b)]) break;
            std::swap(key[std::size_t(a)], key[std::size_t(b)]);
            std::swap(values[std::size_t(a)], values[std::size_t(b)]);
        }
        if (lo + 1 < hi && a != lo) {
            if (lo < a - 1) todo.push_back({lo, a - 1});
            if (a < hi) todo.push_back({a, hi});
        }
    }
}
void Menu::sort_bag() {                                                     // method_883
    static const int first[6][2] = {{0, 1}, {0, 8}, {24, 0}, {0, 4}, {15, 0}, {0, 0}};   // field_874
    auto& have = g_.items[std::size_t(g_.item_side)];
    auto& row = g_.item_order[std::size_t(g_.item_side)];
    std::vector<int> order(640, 0);
    for (int k = 0; k < 640; ++k) order[std::size_t(k)] = row[std::size_t(k)];
    int n = 0;
    for (int id = 0; id < 640; ++id) {
        f922[std::size_t(id)] = INT_MAX;
        if (have[std::size_t(id)] <= 0) continue;
        const mdata::Item* it = item(id);
        if (!it || it->f258 >= 25) { have[std::size_t(id)] = 0; continue; }
        int rank = 0;
        for (int k = 5; k >= 0; --k) if (it->f258 != first[k][0] || (it->f266 & first[k][1]) != 0) rank = k;
        const int group = it->f258 > 0 && it->f258 <= 14 ? 1 : it->f258 >= 16 && it->f258 <= 23 ? 2 : 0;
        f922[std::size_t(n)] = ((group - g_.f996 + 3) % 3 << 28) + (it->f258 << 20) + (rank << 10) + id;
        order[std::size_t(n++)] = id;
    }
    sort(order, 0, n - 1);
    for (int k = 0; k < 640; ++k) row[std::size_t(k)] = k < n ? order[std::size_t(k)] : 0;
}
void Menu::known_abilities(const Member& m) {                               // the best of each family
    f1003 = 0;
    f1004.fill(0);
    for (int id = 3; id < int(t_.abilities.size()); ++id) {
        if (!prog_.ability_learned(m, id)) continue;
        const auto& a = t_.abilities[std::size_t(id)];
        bool merged = false;
        if (a.f40 > 0)
            for (int k = 0; k < f1003; ++k) {
                const auto& b = t_.abilities[std::size_t(f1004[std::size_t(k)])];
                if (id == f1004[std::size_t(k)] || (a.f40 == b.f40 && a.f41 > b.f41)) { f1004[std::size_t(k)] = id; merged = true; break; }
            }
        if (!merged) f1004[std::size_t(f1003++)] = id;
    }
}
void Menu::sort_abilities(int order) {
    static const int keys[3] = {24, 14, 15};
    const int by = keys[std::clamp(order, 0, 2)];
    std::vector<int> ids(f1004.begin(), f1004.end());
    for (int k = 0; k < f1003; ++k) {
        const int id = ids[std::size_t(k)];
        const auto& a = t_.abilities.at(std::size_t(id));
        std::int32_t v = 0;
        if (by & 1) v |= std::int32_t(268435456u * std::uint32_t(a.f36 + 1));
        if (by & 4) v |= 65536 * (a.f50 + 1);
        if (by & 2) v |= 16777216 * ((a.f51 & 1) ? 1 : 2);
        if (by & 8) v |= id + 1;
        if (by & 16) {                                                      // by the job level that teaches it
            int job = 0, level = 0;
            for (int j = 0; j < 20 && std::size_t(j) < t_.jobs.size(); ++j) {
                int found = -1;
                for (int l = 0; l < 20; ++l) {
                    const auto& rec = t_.jobs[std::size_t(j)];
                    if (rec.f252[std::size_t(l)] != 1) continue;
                    const int taught = rec.f253[std::size_t(l)];
                    if (taught < 0 || std::size_t(taught) >= t_.abilities.size()) continue;
                    const auto& b = t_.abilities[std::size_t(taught)];
                    if (b.f40 > 0 ? b.f40 == a.f40 : taught == id) { found = l; break; }
                }
                if (found != -1) { job = j; level = found; break; }
            }
            v |= 65536 * (job * 21 + level + 1);
        }
        f922[std::size_t(k)] = v;
    }
    sort(ids, 0, f1003 - 1);
    std::copy(ids.begin(), ids.end(), f1004.begin());
}
void Menu::used_abilities(const Member& m) {
    f921.fill(0);
    for (int k = 0; k < f1003; ++k) {
        const int id = f1004[std::size_t(k)];
        if (id <= 0) continue;
        const auto& a = t_.abilities[std::size_t(id)];
        bool free = true;
        const auto covers = [&](int other) {
            if (other <= 0) return false;
            const auto& b = t_.abilities[std::size_t(other)];
            return id == other || (a.f40 > 0 && a.f40 == b.f40 && a.f41 < b.f41);
        };
        for (int j = 0; j < m.f229 && j < 6; ++j) if (covers(m.f230[std::size_t(j)])) { free = false; break; }
        for (int j = 0; j < m.f231 && j < 6; ++j) if (covers(m.f232[std::size_t(j)])) { free = false; break; }
        if (!free) show(id - 1);
    }
}
bool Menu::removes_slots(int id) const { return id > 0 && (t_.abilities.at(std::size_t(id)).f46 & 7) != 0; }
bool Menu::would_remove(const Member& m, int slot, int id) const {
    if (slot < 0 || id <= 0 || !prog_.slot_fits(m, slot, id)) return false;
    for (int k = 0; k < t_.abilities.at(std::size_t(id)).f36 && slot + k < 6; ++k) if (removes_slots(m.f232[std::size_t(slot + k)])) return true;
    return false;
}
int Menu::room_for(Member& m, int slot, int id) {
    const int size = t_.abilities.at(std::size_t(id)).f36, held = m.f232[std::size_t(slot)];
    if (held != 0) prog_.clear_slot(m, slot);
    int found = -1;
    for (int k = 0; k < size && found < 0; ++k) {
        const int from = std::max(0, std::min(m.f231 - 1 - k, slot - k));
        if (!prog_.slot_fits(m, from, id)) continue;
        bool taken = false;
        for (int j = 0; j < size && from + j < 6; ++j) if (m.f232[std::size_t(from + j)] != 0) { taken = true; break; }
        if (!taken) found = from;
    }
    if (held != 0) prog_.set_slot(m, slot, held);
    return found;
}
void Menu::magic_commands(const Member& m) {
    std::fill(f1022.begin(), f1022.end(), char(0));
    std::fill(f1023.begin(), f1023.end(), 0);
    int set = 0, any = 0, schools = 0;
    const auto command = [&](int ability) -> const mdata::Command* {
        const int c = t_.abilities.at(std::size_t(ability)).f42;
        return c > 0 ? &t_.commands.at(std::size_t(c)) : nullptr;
    };
    const auto equipped = [&](int ability) {
        if (ability <= 0 && ability != 0) return;
        if (const auto* c = command(ability); c && t_.abilities[std::size_t(ability)].f43 != 0) { set |= c->f510; any |= c->f510; }
    };
    for (int k = 0; k < m.f229 && k < 6; ++k) equipped(m.f230[std::size_t(k)]);
    for (int k = 0; k < m.f231 && k < 6; ++k) if (m.f232[std::size_t(k)] > 0) equipped(m.f232[std::size_t(k)]);
    for (int id = 0; id < int(t_.abilities.size()); ++id) if (prog_.ability_learned(m, id)) if (const auto* c = command(id)) any |= c->f510;
    for (int id = 0; id < int(t_.magic.size()); ++id) if (prog_.magic_learned(m, id)) schools |= 1 << t_.magic[std::size_t(id)].f150;
    int n = 0;
    for (int k = 0; k < int(t_.commands.size()); ++k) {
        const auto& c = t_.commands[std::size_t(k)];
        if (!(c.f516 & 1) || (c.f514 != 0 && !(c.f514 & m.side_mask))) continue;
        const bool on = ((c.f516 & 2) && (any & c.f510)) || ((c.f516 & 4) && (schools & c.f510));
        if (!on) continue;
        if (set & c.f510) f1022[std::size_t(k)] = 1;
        f1023[std::size_t(n)] = k;
        f922[std::size_t(n++)] = c.f515;
    }
    sort(f1023, 0, n - 1);
    f1021 = n;
}
int Menu::command_list(const Member& m, int command, bool all) {            // the entries into field_919
    f915 = 0;
    if (command == 0 || std::size_t(command) >= t_.commands.size()) return 0;
    const auto& c = t_.commands[std::size_t(command)];
    const bool hide_unknown = (c.f516 & 8) != 0;
    const int columns = (c.f509 & 4) ? 3 : 2;
    int filled = 0;
    for (int school = 0; school < 20; ++school) {
        if (!(c.f510 & (1 << school))) continue;
        if (school == 0) continue;                                          // the bag: a battle command's list, not shown here
        for (int id = 0; id < int(t_.magic.size()); ++id) {
            if (t_.magic[std::size_t(id)].f150 != school) continue;
            if (prog_.magic_learned(m, id)) {
                if (all || !(c.f509 & 8192) || (m.f228[std::size_t(id / 8)] >> (id % 8) & 1)) {
                    f919.at(std::size_t(f915++)) = id;
                    filled = std::max(filled, f915);
                }
            } else if (!hide_unknown) f919.at(std::size_t(f915++)) = 0;
        }
        while (filled % columns != 0) f919.at(std::size_t(filled++)) = 0;
        f915 = filled;
    }
    return f915;
}
void Menu::magic_list(const Member& m, int command) {
    f914 = 2; f916 = f917 = f918 = 0;
    std::fill(f919.begin(), f919.end(), 0);
    f921.fill(0);
    const int n = command_list(m, command, true);
    if (n <= 0) return;
    const auto& c = t_.commands[std::size_t(command)];
    int icon = 0;
    if (c.f510 & 2) icon = 24;
    else if (c.f510 & 4) icon = 25;
    else if (c.f510 & 8) icon = 26;
    else if (c.f510 & 1) return;
    f914 = (c.f509 & 4) ? 3 : 2;
    for (int k = 0; k < n; ++k) {
        f920[std::size_t(k)] = icon;
        const int id = f919[std::size_t(k)];
        if (!(m.f228[std::size_t(id / 8)] >> (id % 8) & 1)) continue;        // method_1003
        const auto& s = t_.magic[std::size_t(id)];
        if (!(s.f158 & 1) || s.f154 > m.mp || (m.condition & 200)) continue;
        if ((m.condition & 32) && !(s.f162 == 1 && (s.f163 & 32))) continue;
        if (s.f159[9] == 7 && !field_.exit_allowed()) continue;             // leave the dungeon: only inside one
        show(k);
    }
    if (f915 % f914 > 0) f915 += f914 - f915 % f914;
}
bool Menu::magic_input(int columns) {
    int step = 0;
    if (pressed(k_ok)) {
        if (shown(f916)) { se(1); return true; }
        se(3);
    } else if (repeat(k_left)) step = -1;
    else if (repeat(k_right)) step = 1;
    else if (repeat(k_up)) step = -columns;
    else if (repeat(k_down)) step = columns;
    if (step != 0 && f916 + step >= 0 && f916 + step < f915) {
        se(1);
        f916 += step;
        if (f916 / columns < f918) f918 = f916 / columns;
        else if (f916 / columns > f918 + 7) f918 = f916 / columns - 7;
    }
    return false;
}
int Menu::equip_input(int height) {
    const int rows = (height - 10) / 14, seen = std::min(f915 - f918, rows);
    const int top = f918, row = f916;
    int chosen = -1;
    if (pressed(k_ok)) { se(1); chosen = f919[std::size_t(f918 + f916)]; }
    else if (repeat(k_up)) {
        if (f916 > 0) { se(1); --f916; } else if (f918 > 0) { se(1); --f918; }
    } else if (repeat(k_down)) {
        if (f916 + 1 < seen) { se(1); ++f916; }
        else if (f918 < f915 - rows) { se(1); if (++f918 + f916 >= f915) f916 = f915 - f918 - 1; }
    } else if (repeat(k_left)) {
        f918 = std::max(0, f918 - rows);
        if (f918 == top && f916 > 0) f916 = 0;
        if (top != f918 || row != f916) se(1);
    } else if (repeat(k_right)) {
        f918 = std::min(std::max(0, f915 - rows), f918 + rows);
        if (f918 == top) {
            if (f918 == 0 && f915 < rows) f916 = f915 - 1;
            else if (f916 < rows - 1) f916 = rows - 1;
        }
        if (top != f918 || row != f916) se(1);
    }
    f917 = f916;
    return chosen;
}
void Menu::sell_input() {
    const int seen = std::min(f915 - f918, 20);
    const auto fix = [&] { if (f918 + f916 >= f915) f916 = f915 - f918 - 1; };
    if (pressed(k_ok)) se(1);
    else if (repeat(k_left)) {
        if (f916 > 0) { se(1); --f916; } else if (f918 - 1 > 0) { se(1); ++f916; f918 -= 2; }
    } else if (repeat(k_right)) {
        if (f916 + 1 < seen) { se(1); ++f916; } else if (f918 < f915 - 20) { se(1); --f916; f918 += 2; fix(); }
    } else if (repeat(k_up)) {
        if (f916 - 1 > 0) { se(1); f916 -= 2; } else if (f918 - 1 > 0) { se(1); f918 -= 2; }
    } else if (repeat(k_down)) {
        if (f916 + 2 < seen) { se(1); f916 += 2; } else if (f918 < f915 - 20) { se(1); f918 += 2; fix(); }
    } else if (repeat(650) && f915 > 20) {
        const int step = repeat(k_prev) ? -20 : 20, last = f915 - seen, at = f918 + f916;
        const int to = std::min(std::max(at + step, 0), f915 - 1);
        f918 = std::min(to - (to & 1), last + (last & 1));
        f916 = to - f918;
        if (to != at) se(1);
    }
}

// ------------------------------------------------------------------------------- sprites
int Menu::sprite(const Member& m, int k, int slot, bool field, bool jobs, int condition) {
    int animation, sheet, palette = m.gfx_palette;
    if (condition & 32) { animation = 3; sheet = 2; }
    else if (condition & 16) { animation = 0; sheet = 4; }
    else if (m.custom_gfx) { animation = m.f195; sheet = m.f193; palette = m.f194; }
    else {
        const auto& job = t_.jobs.at(std::size_t(m.job));
        animation = job.f245.at(std::size_t(m.f173)); sheet = job.f244.at(std::size_t(m.f173));
        if (!jobs || sheet <= 0 || (field && (condition & 128))) { animation = m.gfx_base; sheet = m.sheet; palette = m.palette; }
    }
    const int key = animation << 24 | palette << 16 | sheet;
    auto& pic = f143[std::size_t(k)];
    if (key == f144[std::size_t(k)]) return key;
    const doja::Bytes* chpk = field_.chapter().find("chpk.dat");
    if (!chpk) return key;
    const doja::Bytes& pack = *chpk;                                        // method_646: a sheet the chapter lacks is entry 2
    const auto u32 = [&](std::size_t p) { return p + 4 <= pack.size() ? std::int64_t(std::uint32_t(pack[p]) << 24 | pack[p + 1] << 16 | pack[p + 2] << 8 | pack[p + 3]) : 0; };
    const bool present = sheet >= 0 && std::size_t(sheet) * 4 + 8 <= pack.size() && u32(std::size_t(sheet) * 4 + 4) - u32(std::size_t(sheet) * 4) > 0;
    sheets_[std::size_t(slot)] = {present ? sheet : 2, palette, true};
    if (!sheet_image(slot)) { if (!pic.slots.empty()) pic.bind(0, slot); return key; }   // no picture: the animation stays as it was
    const auto be32 = [&](std::size_t p) { return p + 4 <= btlanm_.size() ? int(std::uint32_t(btlanm_[p]) << 24 | btlanm_[p + 1] << 16 | btlanm_[p + 2] << 8 | btlanm_[p + 3]) : 0; };
    const int bank = be32(0);
    pic.load(btlanm_, bank + be32(std::size_t(bank + (animation << 2))));   // method_633(picture, 0, animation)
    if (!pic.slots.empty()) pic.bind(0, slot);
    return key;
}
const Image* Menu::sheet_image(int slot) const {
    if (slot < 0 || std::size_t(slot) >= sheets_.size() || !sheets_[std::size_t(slot)].valid) return nullptr;
    const std::pair<int, int> key{sheets_[std::size_t(slot)].sheet, sheets_[std::size_t(slot)].palette};
    auto it = images_.find(key);
    if (it == images_.end()) {
        std::optional<Image> img;
        if (const doja::Bytes* pack = field_.chapter().find("chpk.dat")) {
            try { img = doja::assets::pack_entry_image(*pack, mfx::jar_entry(*pack, key.first), key.second); } catch (const std::exception&) {}
        }
        it = images_.emplace(key, std::move(img)).first;
    }
    return it->second ? &*it->second : nullptr;
}
void Menu::party_sprites(bool jobs) { for (int k = 0; k < 5; ++k) party_sprite(k, jobs); }
void Menu::party_sprite(int slot, bool jobs) {
    const Member* m = at(slot);
    if (!m) return;
    f144[std::size_t(slot)] = sprite(*m, slot, slot + 2, true, jobs, m->condition & 128);
    play(slot, 0);
    f104[std::size_t(slot)] = slot;
}
void Menu::field_sprite(const Member& m, int slot, int k) {
    const int key = sprite(m, k, slot, true, false, 0);
    play(k, 16);
    f144[std::size_t(k)] = key;
    f104[std::size_t(k)] = k;
}
void Menu::drop_sprite(int k) {
    sheets_[std::size_t(k + 2)] = {};
    f144[std::size_t(k)] = -1;
    f143[std::size_t(k)].reset();
}

// ------------------------------------------------------------------------------- small rules
bool Menu::mastered(const Member& m, int job) const { return (t_.jobs.at(std::size_t(job)).f255 & 1) && m.job_level[std::size_t(job)] >= 20; }
bool Menu::row_enabled(int k) const {
    if (!(field_.menu_rows & (1 << k))) return false;
    return (k >= 1 && k <= 9) || (k == 10 && field_.save_allowed());
}
bool Menu::bag_has_room(int member) const {
    const Member& m = g_.members[std::size_t(member)];
    for (std::size_t k = 0; k < 5; ++k) {
        if (m.equip[k] <= 0) continue;
        if (k == 0 && m.equip[0] == m.equip[1] && count_of(m.equip[k]) >= 98) return false;
        if (count_of(m.equip[k]) >= 99) return false;
    }
    return true;
}
int Menu::strip(int slot) {
    Member& m = *at(slot);
    if (!bag_has_room(m.id)) { se(3); return 1; }
    for (std::size_t k = 0; k < 5; ++k)
        if (!(m.equip_lock & (1 << k)) && m.equip[k] > 0) { const int id = m.equip[k]; m.equip[k] = 0; prog_.add_item(id, 1); }
    prog_.equip_status(g_.members[std::size_t(m.id)]);
    return 0;
}
bool Menu::two_handed(int slot, int member) const {
    const Member& m = g_.members[std::size_t(member)];
    if (slot > 1 || m.equip[std::size_t(slot)] == 0) return false;
    const auto* it = item(m.equip[std::size_t(slot)]);
    return it && ((it->f269 & 1) || ((m.f206 & 2) && (it->f269 & 2)));
}
void Menu::equip_list(int slot, int member, bool none, int order) {
    f915 = 0;
    if (none) { f919[0] = 0; show(0); f915 = 1; }
    for (int k = 0; k < 640; ++k) {
        const int id = bag_at(k);
        if (id != 0 && prog_.can_equip(id, slot, member, false)) { f919[std::size_t(f915)] = id; show(f915); ++f915; }
    }
    for (int pass = 0; pass < 3; ++pass) {                                  // kind, then the wanted value, then the other
        std::int64_t top = 0;
        int rank = 0;
        for (int k = 0; k < f915; ++k) {
            auto& key = f922[std::size_t(k)];
            if (f919[std::size_t(k)] == 0) { key = 0; continue; }
            if (pass != 0) {
                if (top < key >> 10) { top = key >> 10; ++rank; }
                key = std::int64_t(rank) << 32;
            } else key = 0;
            const auto& it = t_.items[std::size_t(f919[std::size_t(k)])];
            int v = 0;
            if (pass == 0) {
                v = ((it.f258 <= 0 || it.f258 > 15) ? 1 : 0) ^ (order & 1);
                v <<= 8;
                if (order & 2) v += it.f258;
            } else {
                const bool attack = ((order & 4) == 0) != (pass == 2);
                const std::size_t base = attack ? 0 : 2;
                v = ((255 - it.f275[base]) << 8) + (255 - it.f275[base + 1]);
            }
            key += std::int64_t(v) << 10;
            key += f919[std::size_t(k)];
        }
        sort(f919, none ? 1 : 0, f915 - 1);
    }
    f914 = 5; f916 = f917 = f918 = 0;
}
bool Menu::refit(Member& m) {                                               // the best gear from the bag
    const int hp = m.hp, mp = m.mp;
    for (std::size_t k = 0; k < 5; ++k) if (m.equip[k] != 0 && count_of(m.equip[k]) >= 99) return false;
    for (std::size_t k = 0; k < 5; ++k)
        if (!(m.equip_lock & (1 << k)) && m.equip[k] != 0) { const int id = m.equip[k]; m.equip[k] = 0; prog_.add_item(id, 1); }
    prog_.equip_status(m);
    for (int k = 0; k < 5; ++k) {
        if (m.equip_lock & (1 << k)) continue;
        const int slot = k <= 1 && m.hand == 1 ? k ^ 1 : k;
        if (m.equip[std::size_t(slot)] != 0) continue;
        equip_list(slot, m.id, false, refit_orders[slot]);
        if (f915 > 0) prog_.equip(f919[0], slot, m.id);
    }
    prog_.equip_status(m);
    m.hp = std::min(hp, m.totals[0]); m.mp = std::min(mp, m.totals[1]);
    return true;
}
void Menu::stats(const Member& m, bool after) { auto& to = after ? f121 : f120; for (std::size_t k = 0; k < 7; ++k) to[k] = m.f211[k]; }
void Menu::stats_of(int member) {
    const Member& m = g_.members.at(std::size_t(member));
    for (std::size_t k = 0; k < 13; ++k) f121[k] = k == 7 ? power(m) : m.totals[k];
}
void Menu::stats_before(int member) { stats_of(member); f120 = f121; }
void Menu::preview(int member, int slot, int id) {
    Member& m = g_.members.at(std::size_t(member));
    int other = -1, held = 0;
    if (slot <= 1) {
        const auto* it = item(id);
        if (it && ((it->f269 & 1) || ((m.f206 & 2) && (it->f269 & 2)))) {
            const int o = slot == 0 ? 1 : 0;
            if (m.equip[std::size_t(o)] != 0) { other = o; held = m.equip[std::size_t(o)]; m.equip[std::size_t(o)] = 0; }
        }
    }
    const int before = m.equip[std::size_t(slot)];
    m.equip[std::size_t(slot)] = id;
    prog_.equip_status(m);
    stats_of(member);
    m.equip[std::size_t(slot)] = before;
    if (other >= 0) m.equip[std::size_t(other)] = held;
    prog_.equip_status(m);
}
void Menu::job_list(Member& m) {
    f123 = 0;
    if (!(m.chara_flags & 1)) return;
    for (int j = 1; j < int(t_.jobs.size()) && f123 < 20; ++j) if (prog_.job_unlocked(j) && (m.side_mask & t_.jobs[std::size_t(j)].f243)) f122[std::size_t(f123++)] = j;
    const auto rank = [&](int k) { return t_.jobs[std::size_t(f122[std::size_t(k)])].f254; };
    for (int a = 0; a < f123 - 1; ++a) for (int b = a; b < f123; ++b) if (rank(b) < rank(a)) std::swap(f122[std::size_t(a)], f122[std::size_t(b)]);
    for (int k = 0; k < 14; ++k) drop_sprite(k + 5);
    const int now = m.job;
    int own = -1;
    f104[5] = 0;
    for (int k = 0; k < f123 && k < 14; ++k) {
        if (now == f122[std::size_t(k)]) { f104[5] = k; own = k + 5; }
        m.job = f122[std::size_t(k)];
        f144[std::size_t(k + 5)] = sprite(m, k + 5, k + 7, false, true, 0);
        play(k + 5, 0);
    }
    m.job = now;
    if (own >= 0) f143[19].copy_from(f143[std::size_t(own)]);
}
int Menu::step_value(int v, int n, bool wrap) const {
    if (repeat(k_up)) --v; else if (repeat(k_down)) ++v;
    if (wrap) return v < 0 ? n - 1 : n <= v ? 0 : v;
    return v < 0 ? 0 : n <= v ? n - 1 : v;
}
int Menu::step_count(int v, int limit) const {
    if (repeat(k_left)) --v; else if (repeat(k_right)) ++v; else if (repeat(k_up)) v += 10; else if (repeat(k_down)) v -= 10;
    if (limit <= v) v = limit;
    return v <= 0 ? 1 : v;
}
void Menu::scroll(int v, int n, int rows) {
    const int last = n - rows, at = v - f113;
    if (last <= 0) return;
    if (rows - 1 < v && rows <= at) f113 = v - (rows - 1);
    else if (at < 0) f113 += at;
    if (f113 >= last) f113 = last;
}
bool Menu::member_input(int mode) {
    if (pressed(k_ok)) return true;
    int slot = f98;
    if (pressed(k_soft2)) { se(1); f94 = 0; }
    else {
        if (mode != 1) return false;
        if (repeat(k_prev)) slot = slot_from(slot - 1, -1); else if (repeat(k_next)) slot = slot_from(slot + 1, 1);
        if (slot == f98) return false;
        se(1);
        prog_.equip_status(g_.members[std::size_t(g_.member_at(slot))]);
        f98 = slot;
        stats_before(g_.member_at(slot));
    }
    f136 = true;
    return false;
}

// ------------------------------------------------------------------------------- opening, closing
void Menu::open(const mfield::Field::UiRequest& r) {
    labels.clear();
    want = Want::none;
    int code = 0;
    switch (r.kind) {
    case mfield::Field::menu: code = 0; break;
    case mfield::Field::party_swap:
        code = 14; f147 = {0, 0, r.args[0], 0, 0, g_.side}; f113 = 0;   // method_125
        break;
    case mfield::Field::shop: code = 13; magic_shop_ = r.magic_shop; goods_ = r.goods; goods_.resize(16, 0); stock_ = int(r.goods.size()); keeper_ = r.title; break;
    case mfield::Field::name_input: code = 15; f133 = r.initial; name_reset(); f134 = r.member; f135 = r.title; break;
    case mfield::Field::help: code = 11; open_help(r.args[0], r.args[1], -1, r.args[2] != 0); break;
    default: throw std::runtime_error("menu_screen_" + std::to_string(r.kind));
    }
    start(code);
}
void Menu::start(int code) {
    f91_ = true; f92_ = false;
    f97.fill(0);
    f100 = 0; f101 = -1;
    for (auto& pic : f143) pic = mfx::Picture{};
    f144.fill(-1);
    f118 = false; f119 = 0;
    switch (code) {
    case 0: party_sprites(false); f97[0] = 2; f137 = 0; break;
    case 13: party_sprites(true); f113 = 0; f116 = bag_list() > 0; break;
    case 14: waiting_list(); for (int k = 0; k < 20; ++k) { field_sprite(g_.members[std::size_t(k)], k + 2, k); play(k, 0); } break;
    case 15: field_sprite(g_.members[std::size_t(std::clamp(f134, 0, 19))], 2, 0); name_table(0); f97[3] = 8; f97[4] = 9; break;
    default: break;
    }
    f94 = f93 = code;
    f136 = true;
}
void Menu::resume(bool done) {
    const Want was = want;
    want = Want::none;
    if (was != Want::suspend) return;
    if (done) { se(2); ask(0, sys(40), 101, 0, true); dialog_.keep = true; f100 = 2; }
    else { f94 = 0; f100 = 0; }
}
bool Menu::update(const Input& in) {
    if (!f91_) return false;
    if (want != Want::none) return true;
    if (volume_step_) { volume_step_ = false; volume = (volume + 1) % 4; volume_changed = true; }
    in_ = in;
    labels.clear();
    if (dialog_.on) { labels.set(0, dialog_.keys == 1 ? 2 : dialog_.keys == 2 ? 1 : 0); dialog_frame(); return true; }
    if (!f92_) {
        f92_ = step();
        if (volume_key_ && pressed(k_soft1)) volume_step_ = true;           // the main loop, after the paint (method_863)
        if (volume_key_) labels.volume((volume + (volume_step_ ? 1 : 0)) % 4);
        volume_key_ = false;
        return true;
    }
    f91_ = false;                                                           // method_86
    for (int k = 0; k < 19; ++k) drop_sprite(k);
    return false;
}
bool Menu::step() {
    if (f94 != f93) enter();
    if (f118) {                                                             // the "who can wear it" sheet
        labels.set(0, 1);
        if (in_.pressed != 0) { se(1); f118 = false; }
        return false;
    }
    bool leave = false;
    switch (f93) {
    case 0: main_screen(); leave = f92_; break;
    case 1: jobs_screen(); break;
    case 2: abilities_screen(); break;
    case 3: leave = items_screen(); break;
    case 4: leave = magic_screen(); break;
    case 5: equip_screen(); break;
    case 6:
        labels.set(0, 1);
        if (f100 == 0) {
            member_input(1);
            const int turn = pressed(k_left) ? -1 : pressed(k_right) ? 1 : 0;
            if (turn != 0) { se(1); f128 = (f128 + turn + 2) % 2; f136 = true; }
        }
        break;
    case 7: order_screen(); break;
    case 8: options_screen(); break;
    case 9: suspend_screen(); break;
    case 11: leave = help_screen(); break;
    case 13: leave = shop_screen(); break;
    case 14: leave = party_screen(); break;
    case 15: leave = name_screen(); break;
    default: break;
    }
    for (auto& pic : f143) pic.tick();
    ++f95;
    return leave;
}
void Menu::enter() {                                                        // method_88: the screen field_94 names
    f95 = 0;
    f93 = f94;
    switch (f93) {
    case 0: party_sprites(f137 == 1); break;
    case 1: f97[1] = f97[2] = 0; job_list(*at(f98)); break;
    case 2: {
        Member& m = *at(f98);
        f1048 &= -2;
        if (f101 == 2) {                                                    // coming from a job change
            prog_.change_job(m, f122[std::size_t(f97[2])], true);
            f1048 |= 1;
            party_sprite(f98, true);
            for (int k = 0; k < 14; ++k) drop_sprite(k + 5);
            f143[19].reset();
            ask(0, sys(43), 101, 0, true);
            f101 = 0;
        }
        open_abilities(m);
        f97[2] = m.f231 <= 0 ? 0 : m.f229;                                  // method_94
        break;
    }
    case 3:
        f97[1] = f97[2] = f97[3] = f97[4] = 0;
        bag_list();
        f106 = f107 = 0; f108 = false; f110 = 0; g_.f996 = 0;
        bag_rows();
        break;
    case 4: {
        Member& m = *at(f98);
        prog_.equip_status(m);
        f97[2] = 0; f113 = 0;
        magic_commands(m);
        f915 = 0;
        if (f1021 > 0) magic_list(m, f1023[std::size_t(f97[2])]);
        break;
    }
    case 5:
        f97[2] = 0;
        prog_.equip_status(*at(f98));
        f113 = 0;
        stats_before(g_.member_at(f98));
        f1048 &= -3;
        if (f101 == 3) {
            f1048 |= 2;
            refit(*at(f98));
            stats_before(g_.member_at(f98));
            ask(0, sys(46), 101, 0, true);
            f101 = 0;
        }
        break;
    case 6: prog_.equip_status(*at(f98)); f128 = 0; break;
    case 7: f97[1] = slot_from(0, 1); f97[2] = -1; break;
    case 8: f97[1] = f97[2] = 0; break;
    case 9: f97[5] = 1; break;
    case 12: f94 = f146[4]; enter(); if (f146[4] == 8) f97[2] = 6; break;
    case 13: party_sprites(true); f113 = 0; f97[1] = f97[2] = f97[3] = f97[4] = 0; f116 = bag_list() > 0; break;
    default: break;
    }
    f100 = 0;
    f136 = true;
    if (f101 >= 0) f100 = f101;
    f101 = -1;
    dialog_.keep = false;
}

// ------------------------------------------------------------------------------- 0: the main menu
void Menu::main_screen() {
    bool go = false;
    f92_ = false;
    const auto flip = [&] { se(1); f136 = true; f137 ^= 1; party_sprites(f137 == 1); };
    if (f100 == 0 || f100 == 1) labels.set(9, 1);
    if (f100 == 0) {
        if (pressed(k_ok)) {
            if (row_enabled(f97[0] + 1)) {
                se(1);
                if (picks_member[f97[0]]) { f100 = 1; f98 = slot_from(0, 1); } else go = true;
            } else se(3);
        } else if (pressed(k_soft1)) flip();
        else if (pressed(k_soft2)) { se(1); f92_ = true; }
        else if (repeat(k_up)) { se(1); f97[0] = (f97[0] + 9) % 10; }
        else if (repeat(k_down)) { se(1); f97[0] = (f97[0] + 1) % 10; }
    } else if (f100 == 1) {
        int slot = f98;
        if (pressed(k_ok)) { go = true; se(1); }
        else if (pressed(k_soft1)) flip();
        else if (pressed(k_soft2)) { se(1); f100 = 0; }
        else if (repeat(k_up)) slot = slot_from(slot - 1, -1);
        else if (repeat(k_down)) slot = slot_from(slot + 1, 1);
        if (slot != f98) { se(1); f98 = slot; }
    }
    if (!go) return;
    if (f97[0] + 1 == 10) { want = Want::save; f136 = true; }
    else f94 = f97[0] + 1;
}

// ------------------------------------------------------------------------------- 1: jobs
void Menu::jobs_screen() {
    const int slot = f98;
    Member& m = *at(slot);
    const int max_level = g_.max_job_level;
    labels.set(0, 1);
    switch (f100) {
    case 0:
        if (!pressed(k_ok)) {
            if (member_input(1)) {                                          // (as the jar: only a confirm that also leaves frees them)
                if (f94 != 1) { for (int k = 0; k < 14; ++k) drop_sprite(k + 5); f143[19].reset(); }
            } else if (slot != f98) { job_list(*at(f98)); f97[2] = 0; f136 = true; }
            else if (repeat(k_sides)) { se(1); f97[1] = (f97[1] + 1) % 2; }
            return;
        }
        if (!(m.chara_flags & 1)) { se(3); return; }
        se(1);
        break;
    case 1: {
        if (pressed(k_soft2)) { se(1); f100 = 0; f136 = true; return; }
        if (member_input(1)) {
            const int job = f122[std::size_t(f97[2])];
            if (f97[1] == 0) {
                if (!(m.chara_flags & 1)) se(3);
                else {
                    se(1);
                    f100 = 2; f97[3] = f97[4] = 0; f113 = 0; f136 = true;
                    // What the job would make of the member: change, read, change back.
                    const int hp = m.hp, mp = m.mp, now = m.job;
                    stats(m, false);
                    const auto gear = m.equip;
                    const auto slots = m.f232;
                    m.equip.fill(0);
                    prog_.change_job(m, job, true);
                    stats(m, true);
                    prog_.change_job(m, now, true);
                    m.equip = gear;
                    for (int k = 0; k < 6; ++k) if (slots[std::size_t(k)] != 0) prog_.set_slot(m, k, slots[std::size_t(k)]);
                    m.hp = hp; m.mp = mp;
                    prog_.equip_status(m);
                    m.hp = std::min(hp, m.totals[0]); m.mp = std::min(mp, m.totals[1]);
                    play(5 + f97[2], m.job != job ? 14 : 0);
                }
            } else if (m.hero > 0 && (t_.jobs[std::size_t(job)].f255 & 1) && m.job_cap[std::size_t(job)] < max_level) {
                u_int_[0] = job;
                se(1);
                ask(1, text(110), 100, 2, true);
                dialog_.sound = 2;                                          // method_1126
                f100 = 10;
            } else se(3);
            f136 = true;
        } else if (slot != f98) {
            if (at(f98)->chara_flags & 1) { job_list(*at(f98)); f97[2] = 0; } else f100 = 0;
            f136 = true;
        } else if (f123 > 1) {                                              // the figures stand in rows of 4, 4 and 4
            int& cur = f97[2];
            int to = cur;
            if (repeat(k_right)) { se(1); cur = (cur + 1) % f123; }
            else if (repeat(k_left)) { se(1); if (--cur < 0) cur = f123 - 1; }
            else if (repeat(k_up)) {
                if (cur < 4) {
                    bool below = true;
                    if (8 < f123) { to = cur + 8; if (to < f123) below = false; }
                    if (4 < f123 && below) to = cur + 4;
                    if (f123 <= to) to = cur;
                } else if (cur < 8) to = std::min(cur - 4, 3);
                else to = std::min(cur - 4, 7);
                if (to != cur) { se(1); cur = to; }
            } else if (repeat(k_down)) {
                if (cur < 4) { to = cur + 4; if (f123 <= to) to = cur; }
                else if (cur < 8) { to = cur + 4; if (f123 <= to) to = cur - 4; }
                else to = std::min(cur - 8, 3);
                if (to != cur) { se(1); cur = to; }
            }
        }
        return;
    }
    case 2: {
        const int job = f122[std::size_t(f97[2])];
        if (pressed(k_ok)) {
            if (m.job != job) {
                if (strip(slot) != 0) { se(3); ask(0, sys(50), 101, 2, true); }
                else { se(1); f94 = 2; f101 = 2; }
            } else se(3);
        } else if (pressed(k_sides) && f123 > 0) {
            if (job > 1) {
                int best = 0;
                for (int k = 0; k < 5; ++k) if (const Member* o = at(k)) best = std::max(best, o->job_level[std::size_t(job)]);
                f141 = best;
                se(1);
                f97[3] ^= 1;
                f136 = true;
            }
        } else if (pressed(k_soft2)) { se(1); f100 = 1; f136 = true; play(5 + f97[2], 0); }
        else if (f97[3] == 1) {
            const int rows = std::min(max_level + 1, 21);
            if (rows > 8) { const int was = f97[4]; f97[4] = step_value(f97[4], rows - 8, false); if (was != f97[4]) se(1); }
        }
        return;
    }
    case 10:
        if (dialog_.result == 100) {
            const std::size_t job = std::size_t(f122[std::size_t(f97[2])]);
            ++m.job_cap[job]; --m.hero;
            f136 = true;
        }
        break;
    default: return;
    }
    f100 = 1;
}

// ------------------------------------------------------------------------------- 2: abilities
void Menu::open_abilities(Member& m) {
    known_abilities(m);
    sort_abilities(std::max(f111, 0));
    f125 = f1003 + 1;
    f97[3] = 0; f113 = 0;
    used_abilities(m);
    f126 = hand_flags(m);
    f1048 &= -3;
}
bool Menu::strip_and_refit(Member& m) {
    if (strip(f98) == 0) { refit(m); ask(0, sys(47), 101, 0, true); dialog_.keep = true; return true; }
    se(3);
    ask(0, sys(50), 101, 2, true);
    return false;
}
void Menu::abilities_screen() {
    if (dialog_.on) return;                                                 // method_1130: entering the screen opened a dialog
    Member& m = *at(f98);
    const auto resort = [&](int state) {
        se(1);
        f111 = (f111 + 1) % 3;
        sort_abilities(f111);
        used_abilities(m);
        f113 = 0; f97[3] = 0; f100 = state;
    };
    const auto full = [&] { se(3); ask(0, sys(50), 101, 2, true); };
    switch (f100) {
    case 20: if (!pressed(k_any)) break; [[fallthrough]];
    case 0: {
        if (pressed(k_soft1)) { resort(20); break; }
        bool choose = false;
        int slot = f98;
        labels.set(18, (f1048 & 3) ? 14 : 1);
        if (!(f1048 & 3)) {
            if (pressed(k_ok)) choose = true;
            else if (pressed(k_soft2)) {
                se(1);
                if (f126 != hand_flags(m)) { if (strip_and_refit(m)) f94 = 5; }
                else { prog_.job_status(m, false); f94 = 0; }
            } else if (repeat(k_prev)) slot = slot_from(f98 - 1, -1);
            else if (repeat(k_next)) slot = slot_from(f98 + 1, 1);
            if (slot != f98) {
                se(1);
                f99 = slot;
                if (f126 != hand_flags(m)) { if (strip_and_refit(m)) f94 = 5; }
                else { f98 = slot; Member& o = *at(slot); open_abilities(o); f97[2] = o.f231 <= 0 ? 0 : o.f229; }
            }
        } else if (pressed(k_ok)) choose = true;
        else if (pressed(k_soft2)) {                                        // after a job change: on to the equipment
            if (strip(f98) != 0) full();
            else { se(1); f1048 |= 2; f94 = 5; f101 = 3; }
            f136 = true;
        }
        if (f100 == 20 && f94 == 2) f100 = 0;
        const Member& now = *at(f98);
        if (choose) { se(1); if (f97[2] < now.f229) se(3); else f100 = 1; break; }
        const int step = repeat(k_up) ? -1 : repeat(k_down) ? 1 : 0, rows = now.f229 + now.f231;
        if (step != 0) {
            int row = f97[2];
            const auto covered = [&](int r) { return r >= now.f229 && now.f232[std::size_t(r - now.f229)] < 0; };
            while (row >= 0 && row < rows) { row += step; if (row < 0 || row >= rows || !covered(row)) break; }
            if (row >= 0 && row < rows && row != f97[2] && !covered(row)) { se(1); f97[2] = row; }
        }
        break;
    }
    case 21: if (!pressed(k_any)) break; [[fallthrough]];
    case 1: {
        labels.set(18, 1);
        if (pressed(k_soft1)) { resort(21); break; }
        const int top = f113, row = f97[3];
        if (pressed(k_ok)) {
            se(1);
            const int slot = f97[2] - m.f229;
            bool done = false;
            if (f97[3] == 0) {                                              // take it off
                const int id = m.f232[std::size_t(slot)];
                if (id > 0) {
                    if (removes_slots(id) && !bag_has_room(m.id)) full();
                    else { prog_.clear_slot(m, slot); done = true; }
                } else se(3);
            } else if (const int id = f1004[std::size_t(f97[3] - 1)]; !ability_used(id)) {
                if ((removes_slots(id) || removes_slots(m.f232[std::size_t(slot)])) && !bag_has_room(m.id)) full();
                else if (prog_.slot_fits(m, slot, id)) {
                    if (would_remove(m, slot, id) && !bag_has_room(m.id)) full();
                    else { prog_.set_slot(m, slot, id); done = true; }
                } else if (const int other = room_for(m, slot, id); other >= 0 && prog_.set_slot(m, other, id)) { f97[2] = other + m.f229; done = true; }
                else se(3);
            } else se(3);
            if (done) { prog_.equip_status(m); used_abilities(m); f100 = 0; }
        } else if (pressed(k_soft2)) { se(1); f100 = 0; }
        else if (repeat(k_left)) {
            f113 = std::max(0, f113 - 10);
            f97[3] = f97[3] >= f113 + 10 ? std::max(0, f97[3] - 10) : 0;
            scroll(f97[3], f125, 10);
            if (top != f113 || row != f97[3]) se(1);
        } else if (repeat(k_right)) {
            f113 = std::min(std::max(f125 - 10, 0), f113 + 10);
            f97[3] = f97[3] < f113 ? std::min(f125 - 1, f97[3] + 10) : f125 - 1;
            scroll(f97[3], f125, 10);
            if (top != f113 || row != f97[3]) se(1);
        } else {
            f97[3] = step_value(f97[3], f125, false);
            if (row != f97[3]) { se(1); scroll(f97[3], f125, 10); }
        }
        if (f100 == 21 && f94 == 2) f100 = 1;
        break;
    }
    default: break;
    }
}

// ------------------------------------------------------------------------------- 3: items
void Menu::bag_rows() {
    f109 = 2;
    for (int k = 0; k < 640; ++k) if (bag_at(k) != 0) f109 = k + 1;
    f109 = std::max(f109 + f109 % 2, 2);
    if (f97[2] >= f109 - 1) {
        f97[2] = f109 - 1;
        const int last = std::max(0, (f109 - 1) / 2 - 14);
        if (f107 > last) f107 = last;
    }
}
bool Menu::discard(int row, bool ask_first) {
    const int id = bag_at(row);
    if (id <= 0) { se(3); return false; }
    if (item(id)->f269 & 8) se(3);
    else if (ask_first) { se(1); u_int_[15] = id; ask(1, text(48), 101, 2, true); }
    else prog_.add_item(id, -1);
    return true;
}
void Menu::open_seed() {                                                    // the item that adds to the magic levels
    static const int who[4] = {0, 3, 1, 2};
    f145.fill(0);
    for (int id : who) {
        const int k = 5 + f145[1];
        field_sprite(g_.members[std::size_t(id)], k + 2, k);
        play(k, 0);
        ++f145[1];
    }
}
bool Menu::items_screen() {
    bool cleanup = false;
    int step = 0;
    auto& bag = g_.item_order[std::size_t(g_.item_side)];
    labels.set(0, 1);
    switch (f100) {
    case 0: case 1: {
        const bool sheet = f100 == 0 && wearable(item(bag_at(f97[2])));
        if (sheet) labels.set(12, 1);
        if (pressed(k_ok)) {
            se(1);
            if (f100 == 0) { f97[3] = f97[2]; f100 = 1; break; }
            if (f97[2] != f97[3]) {                                         // change places
                std::swap(bag[std::size_t(f97[2])], bag[std::size_t(f97[3])]);
                bag_rows();
                f100 = 0;
                break;
            }
            if (f106 == 0) {
                const int id = bag_at(f97[2]);
                const mdata::Item* it = item(id);
                bool usable = false;
                if (id != 0 && it) {
                    if ((it->f266 & 8) && row_enabled(10)) usable = true;
                    else if (!(it->f266 & 2) || !field_.map_flag(2048)) usable = (it->f266 & 1) || wearable(it);
                }
                if (usable) {
                    if (wearable(it)) { f100 = 4; break; }
                    if (it->f262 > 0) field_.use_event(it->f262 - 1);
                    if (it->f266 & 32) { prog_.add_item(id, -1); return true; }
                    if (it->f260 < 9) { f108 = it->f260 == 4; f97[4] = slot_from(0, 1); party_sprites(f137 == 1); f100 = 5; }
                    else if (it->f260 == 17) { f97[4] = 0; f100 = 6; open_seed(); }
                } else se(3);
                f136 = true;
            } else if (f106 == 2) f100 = discard(f97[2], true) ? 3 : 0;
        } else if (pressed(k_soft1) && sheet) { se(1); f100 = 4; }
        else if (pressed(k_soft2)) {
            se(1);
            if (f100 == 0) { f97[2] = f97[3] = f97[4] = 0; f107 = 0; f100 = 2; } else f100 = 0;
        } else if (repeat(k_left)) step = -1;
        else if (repeat(k_right)) step = 1;
        else if (repeat(k_up)) step = -2;
        else if (repeat(k_down)) step = 2;
        else if (repeat(k_prev) && f109 > 30) {
            if (f107 > 0) { se(1); f107 = std::max(0, f107 - 15); }
            if (f97[2] > 0) { se(1); f97[2] = std::max(0, f97[2] - 30); }
        } else if (repeat(k_next) && f109 > 30) {
            const int last = std::max(0, f109 / 2 - 15);
            if (f107 < last) { se(1); f107 = std::min(last, f107 + 15); }
            if (f97[2] < f109 - 1) { se(1); f97[2] = std::min(f109 - 1, f97[2] + 30); }
        }
        if (step != 0 && f97[2] + step >= 0 && f97[2] + step < f109) {
            se(1);
            f97[2] += step;
            if (f97[2] / 2 < f107) f107 = f97[2] / 2;
            else if (f97[2] / 2 > f107 + 14) f107 = f97[2] / 2 - 14;
        }
        break;
    }
    case 3:
        if (dialog_.result == 100) { discard(f97[2], false); bag_rows(); }
        f100 = 0;
        break;
    case 4: if (in_.pressed != 0) { se(1); f100 = 0; f136 = true; } break;
    case 5: {
        const int id = bag_at(f97[2]);
        const mdata::Item* it = item(id);
        if (repeat(k_up) && !f108) { const int s = slot_from(f97[4] - 1, -1); if (s != f97[4]) { se(1); f97[4] = s; } }
        else if (repeat(k_down) && !f108) { const int s = slot_from(f97[4] + 1, 1); if (s != f97[4]) { se(1); f97[4] = s; } }
        else if (pressed(k_soft2)) { se(1); f100 = 0; f108 = false; f136 = true; }
        else if (pressed(k_ok)) {
            bool used = false;
            Member* m = at(f97[4]);
            if (m && it) {
                const bool down = (m->condition & 192) != 0;
                if (it->f260 == 7) {
                    if (!down && m->totals[0] < 9999) { se(2); m->hp_bonus = std::min(std::max(m->hp_bonus + it->f275[0], 0), 9999); prog_.job_status(*m, false); prog_.job_status(*m, false); used = true; }
                } else if (it->f260 == 8) {
                    if (!down && m->totals[1] < 999) { se(2); m->mp_bonus = std::min(std::max(m->mp_bonus + it->f275[0], 0), 999); prog_.job_status(*m, false); prog_.job_status(*m, false); used = true; }
                } else if (it->f263 != 0) used = cast(it->f263, false);
                if (used) prog_.add_item(id, -1);
            }
            if (!used) se(3);
            if (count_of(id) <= 0) { f102 = 6; f100 = 10; }
            bag_rows();
        }
        break;
    }
    case 6: {
        const int id = bag_at(f97[2]);
        const int each = item(id) ? item(id)->f275[0] : 0;
        if (f145[0] == 0) {
            const int row = step_value(f97[4], 6, true);
            if (row != f97[4]) { se(1); f97[4] = row; }
            if (pressed(k_ok)) {
                if (row == 5) {
                    if (f145[7] > 0) { se(1); ask(1, text(348), 101, 2, true); dialog_.keep = true; f145[0] = 1; } else se(3);
                }
            } else if (repeat(k_sides)) {
                if (row < 5) {
                    const int one = repeat(k_left) ? -1 : 1, left = count_of(id) - (f145[7] + one), add = one * each;
                    const int pool = g_.memory_pool[std::size_t(row)], total = f145[std::size_t(row + 2)] + add + pool;
                    if (left >= 0 && total >= pool && total - 99 < each) { f145[std::size_t(row + 2)] += add; f145[7] += one; se(1); } else se(3);
                }
            } else if (pressed(k_soft2)) { se(1); f100 = 0; f136 = true; cleanup = true; }
        } else {
            dialog_.keep = false;
            if (dialog_.result == 100) {
                prog_.add_item(id, -f145[7]);
                for (std::size_t k = 0; k < 5; ++k) { int& pool = g_.memory_pool[k]; if (pool < 99) pool = std::min(99, pool + f145[k + 2]); }
                for (int k = 0; k < g_.member_count; ++k) prog_.equip_status(g_.members[std::size_t(k)]);
                f100 = 0; f136 = true; cleanup = true;
            } else f145[0] = 0;
        }
        break;
    }
    case 10: if (--f102 <= 0) { f100 = 0; f136 = true; f108 = false; } break;
    case 12: if (!pressed(k_any)) break; [[fallthrough]];
    case 2:                                                                 // use / sort / throw away
        if (pressed(k_ok)) {
            se(1);
            f97[2] = f97[3] = f97[4] = 0; f107 = 0;
            f136 = true;
            if (f106 == 1) { sort_bag(); bag_rows(); f110 = g_.f996; g_.f996 = (g_.f996 + 1) % 3; f100 = 12; break; }
            f100 = 0;
        } else if (pressed(k_soft2)) { se(1); f94 = 0; f136 = true; }
        else if (repeat(k_right)) step = 1;
        else if (repeat(k_left)) step = -1;
        if (step != 0) { se(1); f106 = (f106 + step + 3) % 3; }
        if (f100 == 12 && f94 == 3) f100 = 2;
        break;
    default: break;
    }
    if (cleanup) for (int k = 0; k < f145[1]; ++k) drop_sprite(k + 5);
    return false;
}

// What a spell or a medicine does in the menu (method_162): HP / MP, conditions, full restores.
bool Menu::cast(int id, bool pay_cost) {
    const auto& s = t_.magic.at(std::size_t(id));
    const auto& e = s.f159;
    auto& rng = field_.rng();
    const int from = f105 == 1 ? 0 : f97[4], to = f105 == 1 ? 5 : from + 1;
    Member* caster = at(f98);
    if (caster) prog_.equip_status(*caster);
    bool changed = false, done = false;
    int amount = 0;
    if ((e[0] == 1 || e[0] == 2) && e[1] == 2 && caster) {
        bool varies = false, shared = false;
        if (e[3] == 6) amount = e[4] * e[5];
        else {
            int stat = 1;
            if (e[3] == 1) stat = caster->totals[5]; else if (e[3] == 2) stat = caster->totals[6];
            const int base = ((caster->level + 1 + stat + stat) << 8) / 9 + 256;
            int power = e[4];
            if (e[5] > 0) power *= e[5];
            amount = base * power >> 8;
            varies = !(s.f164 & 32);
            shared = true;
        }
        if (f105 == 1 && shared) {
            int hurt = 0;
            for (int k = from; k < to; ++k) if (const Member* m = at(k); m && !(m->condition & 192) && m->hp != m->totals[0]) ++hurt;
            if (hurt > 1) amount = amount * 500 / 1000;                     // class_16.method_696(0, ..)
        }
        for (int k = from; k < to; ++k) {
            Member* m = at(k);
            if (!m || (m->condition & 192)) continue;
            int n = amount;
            const Member& of = e[2] == 2 ? *m : *caster;
            switch (e[3]) {
            case 3: n = of.totals[0] * e[4] / 100; break;
            case 4: n = of.hp * e[4] / 100; break;
            case 5: n = (of.totals[0] - of.hp) * e[4] / 100; break;
            case 7: n = rng.rand(std::max(e[4], 0)) + e[5]; break;
            default: break;
            }
            if (varies) n += rng.rand(std::max(2, amount * 3 / 100));
            if (e[0] == 1) { if (m->hp != m->totals[0]) { heal_hp(k, n); done = true; se(2); } }
            else if (m->mp != m->totals[1]) { heal_mp(k, n); done = true; se(2); }
        }
    }
    if (s.f162 == 1) {
        for (int k = from; k < to; ++k) {
            Member* m = at(k);
            if (!m || (m->condition & 192)) continue;
            const int was = m->condition, turn = s.f163 & 48;
            m->condition ^= turn;
            m->condition |= s.f163 & -49;
            if (m->condition != was) { changed = done = true; if (s.f163 & 8192) se2(55); if (turn != 0) se2(17); }
        }
    } else if (s.f162 == 2) {
        for (int k = from; k < to; ++k) {
            Member* m = at(k);
            if (!m) continue;
            if (m->condition & 128) {
                if (!(s.f163 & 128)) continue;
                const int part = m->totals[0] / 16;
                heal_hp(k, std::max<int>(part + rng.rand(std::max(0, part)), 1));
            } else if ((m->condition & 64) && !(s.f163 & 64)) continue;
            const int was = m->condition;
            m->condition &= ~s.f163;
            if (m->condition != was) { changed = done = true; se((s.f163 & 128) ? 60 : 2); }
        }
    }
    for (int k = from; k < to; ++k) {
        Member* m = at(k);
        if (!m || (m->condition & 192)) continue;
        const bool hp = m->hp != m->totals[0], mp = m->mp != m->totals[1];
        if (e[9] == 1 && hp) { heal_hp(k, 9999); done = true; se((s.f163 & 128) ? 60 : 2); }
        else if (e[9] == 2 && mp) { heal_mp(k, 999); done = true; se(2); }
        else if (e[9] == 3 && (hp || mp)) { heal_hp(k, 9999); heal_mp(k, 999); done = true; se(2); }
    }
    if (changed) party_sprites(f137 == 1);
    if (pay_cost && done) heal_mp(f98, -s.f154);
    return done;
}

// ------------------------------------------------------------------------------- 4: magic
bool Menu::magic_screen() {
    int slot = f98;
    Member& m = *at(slot);
    const auto reload = [&](Member& who) { f915 = 0; if (f1021 > 0) magic_list(who, f1023[std::size_t(f97[2])]); };
    switch (f100) {
    case 0:
        labels.set(0, 1);
        if (member_input(1)) {
            if (f1021 > 0) { se(1); f917 = 0; f100 = 1; f97[3] = 0; f105 = 0; }
        } else if (f1021 > 0) {
            const int was = f97[2];
            f97[2] = step_value(f97[2], f1021, false);
            if (was != f97[2]) { se(1); scroll(f97[2], f1021, 10); reload(m); }
        }
        if (slot != f98) {
            Member& now = *at(f98);
            magic_commands(now);
            if (f97[2] >= f1021) f97[2] = std::max(0, f1021 - 1);
            f113 = std::min(f113, std::max(f1021 - 10, 0));
            reload(now);
        }
        break;
    case 1:
        labels.set(0, 1);
        if (pressed(k_soft2)) { se(1); f100 = 0; f918 = f916 = 0; break; }
        if (repeat(k_prev)) slot = slot_from(slot - 1, -1);
        else if (repeat(k_next)) slot = slot_from(slot + 1, 1);
        else if (magic_input(f914)) {
            if (shown(f916)) {
                se(1);
                const auto& s = t_.magic[std::size_t(f919[std::size_t(f916)])];
                if (s.f160 > 0) {                                           // a spell the field carries out
                    if (m.mp >= s.f154) { field_.use_event(s.f160 - 1); heal_mp(f98, -s.f154); if (s.f158 & 16) return true; }
                    else se(3);
                    break;
                }
                f100 = 2; f97[4] = slot_from(0, 1); party_sprites(f137 == 1); f136 = true;
            } else se(3);
        }
        if (slot != f98) {
            se(1);
            f98 = slot;
            Member& now = *at(slot);
            magic_commands(now);
            f97[2] = 0; f113 = 0; f918 = f916 = 0;
            reload(now);
            f100 = 0; f136 = true;
        }
        break;
    case 2: {
        const int id = f919[std::size_t(f916)];
        const bool group = (t_.magic[std::size_t(id)].f165 & 2) != 0;
        labels.set(group ? 15 + f105 : 0, 1);
        if (pressed(k_ok)) {
            const int top = f918, row = f916;
            if (cast(id, true)) { f100 = 3; magic_list(m, f1023[std::size_t(f97[2])]); f918 = top; f916 = row; } else se(3);
        } else if (pressed(k_soft2)) { se(1); f100 = 1; f105 = 0; f136 = true; }
        else if (!pressed(k_left | k_right | k_soft1) && (f105 != 1 || !repeat(k_vertical))) {
            if (repeat(k_up) && f105 == 0) { se(1); f97[4] = slot_from(f97[4] - 1, -1); }
            else if (repeat(k_down) && f105 == 0) { se(1); f97[4] = slot_from(f97[4] + 1, 1); }
        } else if (group) { se(1); f105 ^= 1; }
        break;
    }
    case 3:
        if (m.mp < t_.magic[std::size_t(f919[std::size_t(f916)])].f154) { f100 = 1; f105 = 0; f136 = true; } else f100 = 2;
        break;
    default: break;
    }
    return false;
}

// ------------------------------------------------------------------------------- 5: equipment
void Menu::equip_screen() {
    if (dialog_.on) return;                                                 // method_1130
    int slot = f98;
    const int member = g_.member_at(slot);
    Member& m = *at(slot);
    bool full = false, relist = false, show_preview = false;
    int step = 0;
    const auto next_order = [&] { do f112 = (f112 + 1) % 3; while (equip_orders[f97[3] * 3 + f112] == -1); };
    const auto no_room = [&] { ask(0, sys(50), 101, 2, true); };
    switch (f100) {
    case 0:
        labels.set(0, (f1048 & 2) ? 2 : 1);
        if (member_input((f1048 & 2) ? 2 : 1)) {
            se(1);
            if (f97[2] == 0) { f97[3] = 0; relist = true; f100 = 1; }
            else if (f97[2] == 1) { if (!refit(m)) { no_room(); se(3); } else f97[2] = 1; stats_before(member); }
            else if (strip(f98) != 0) { se(3); no_room(); }
            else { prog_.equip_status(m); stats_before(member); }
        } else if (repeat(k_left)) { se(1); f97[2] = (f97[2] + 2) % 3; }
        else if (repeat(k_right)) { se(1); f97[2] = (f97[2] + 1) % 3; }
        if (slot != f98) f136 = true;
        break;
    case 10: labels.set(18, 1); if (!pressed(k_any)) break; [[fallthrough]];
    case 1: {
        labels.set(18, 1);
        bool turn = false;
        if (pressed(k_ok)) {
            if (f97[2] == 0) {
                if (prog_.slot_free(f97[3], m.id)) { se(1); relist = show_preview = true; f100 = 2; } else se(3);
            }
        } else if (pressed(k_soft1)) { next_order(); se(1); relist = true; f100 = 10; break; }
        else if (pressed(k_soft2)) { se(1); f100 = 0; }
        else if (!(f1048 & 2) && repeat(k_prev)) { slot = slot_from(slot - 1, -1); turn = true; }
        else if (!(f1048 & 2) && repeat(k_next)) { slot = slot_from(slot + 1, 1); turn = true; }
        else if (repeat(k_up)) step = -1;
        else if (repeat(k_down)) step = 1;
        if (step != 0) { se(1); f97[3] = (f97[3] + step + 5) % 5; relist = true; }
        if (turn && slot != f98) {
            se(1);
            prog_.equip_status(*at(slot));
            relist = true;
            f98 = slot;
            stats_before(g_.member_at(slot));
            f136 = true;
        }
        if (f100 == 10 && f94 == 5) f100 = 1;
        break;
    }
    case 11: labels.set(18, 1); if (!pressed(k_any)) break; [[fallthrough]];
    case 2:
        labels.set(18, 1);
        if (pressed(k_soft1)) { next_order(); se(1); relist = show_preview = true; f100 = 11; break; }
        {
            const std::size_t record = 185 * 12 + 2 + 9;                    // method_960(185, 7): the list window's height
            const int height = layout_.size() >= record + 2 ? std::int16_t(layout_[record] << 8 | layout_[record + 1]) : 0;
            const int chosen = equip_input(height);
            if (chosen == -1) { if (pressed(k_soft2)) { se(1); relist = true; f100 = 1; } }
            else {
                const auto worn = [&] { se(1); prog_.equip_status(m); relist = true; f100 = 1; f120 = f121; };
                if (chosen == 0) {
                    if (prog_.unequip(f97[3], member)) worn();
                    else { se(3); if (m.equip[std::size_t(f97[3])] != 0) full = true; }
                } else {
                    f105 = 0;
                    prog_.equip_refused = 0;
                    if (prog_.equip(chosen, f97[3], member)) worn();
                    else { se(3); if (prog_.equip_refused) full = true; }
                }
                if (full) { no_room(); prog_.equip_status(m); relist = true; f100 = 1; }
            }
            if (f97[4] != f918 + f916) { f97[4] = f918 + f916; preview(g_.member_at(f98), f97[3], f919[std::size_t(f97[4])]); }
            if (f100 == 11 && f94 == 5) f100 = 2;
        }
        break;
    default: break;
    }
    if (!relist) return;
    equip_list(f97[3], g_.member_at(f98), true, equip_orders[f97[3] * 3 + std::max(0, f112)]);
    f97[4] = 0;
    if (f915 > 1) { f97[4] = 1; f917 = f916 = 1; }
    if (show_preview) preview(g_.member_at(f98), f97[3], f919[std::size_t(f97[4])]);
}

// ------------------------------------------------------------------------------- 7: formation
void Menu::order_screen() {
    labels.set(0, f100 < 2 ? 1 : 0);
    if (f100 < 2) {
        if (pressed(k_ok)) {
            if (f100 == 0) { se(1); f97[2] = f97[1]; f100 = 1; return; }
            if ((g_.member_at(f97[1]) == -1 && g_.member_at(f97[2]) == -1) || f97[1] == f97[2]) { se(3); return; }
            se(1);
            labels.set(0, 0);
            f102 = 0; f103 = std::abs(f97[1] - f97[2]) * 3; f100 = 2;
            return;
        }
        if (pressed(k_soft2)) { se(1); if (f100 == 0) { f94 = 0; f136 = true; } else { f97[2] = -1; f100 = 0; } return; }
        if (repeat(k_up)) { se(1); f97[1] = (f97[1] + 4) % 5; return; }
        if (repeat(k_down)) { se(1); f97[1] = (f97[1] + 1) % 5; return; }
        Member* m = at(f97[1]);
        if (pressed(k_right)) { if (m && f100 == 0 && m->row == 0) { se(1); m->row = 1; } }
        else if (pressed(k_left) && m && f100 == 0 && m->row == 1) { se(1); m->row = 0; }
        return;
    }
    if (f100 == 2) { if (++f102 > 0) { f102 = 0; f100 = 3; } }
    else if (f100 == 3) { if (++f102 >= f103) { f102 = 0; f100 = 4; } }
    else if (f100 == 4 && ++f102 > 0) {
        Member *a = at(f97[1]), *b = at(f97[2]);
        const int ra = a ? a->row : 0, rb = b ? b->row : 0;
        field_.swap_members(f97[1], f97[2]);
        std::swap(f104[std::size_t(f97[1])], f104[std::size_t(f97[2])]);
        if (Member* m = at(f97[1])) m->row = rb;
        if (Member* m = at(f97[2])) m->row = ra;
        f97[2] = -1;
        f100 = 0;
    }
}

// ------------------------------------------------------------------------------- 8, 9: options, quitting
void Menu::options_screen() {
    const int row = f97[2];
    labels.set(0, 1);
    volume_key_ = true;                                                    // method_863
    if (f100 == 1) {
        if (dialog_.result == 100) { want = Want::title; return; }
        f100 = 0; dialog_.keep = false;
        return;
    }
    if (pressed(k_ok)) {
        if (f97[2] == 7) { se(1); ask(1, sys(52), 101, 2, true); dialog_.keep = true; f100 = 1; }
    } else if (pressed(k_soft2)) { se(1); f94 = 0; f136 = true; }
    else if (repeat(k_up)) { se(1); f97[2] = (f97[2] + 7) % 8; }
    else if (repeat(k_down)) { se(1); f97[2] = (f97[2] + 1) % 8; }
    const int side = repeat(k_right) ? 1 : repeat(k_left) ? -1 : 0;
    const auto cycle = [&](int& v, int n) { se(1); v = (v + side + n) % n; };
    if (row == 0) { if (side) { cycle(volume, 4); volume_changed = true; } }
    else if (row == 1) { if (side) { se(1); g_.f974 ^= 1; } }
    else if (row == 2) { if (side) cycle(g_.battle_speed, 6); }
    else if (row == 3) { if (side) cycle(g_.message_speed, 6); }
    else if (row == 4) { if (side) { se(1); g_.f977 ^= 1; } }
    else if (row == 5) { if (side) { se(1); g_.f978 ^= 1; } }
    else if (row == 6 && repeat(k_ok)) { se(1); f94 = 11; }
}
void Menu::suspend_screen() {
    if (f100 == 0) { labels.set(9, 1); ask(1, sys(39), 101, 2, true); dialog_.keep = true; f100 = 1; }
    else if (f100 == 1) {
        dialog_.keep = false;
        if (dialog_.result == 100) want = Want::suspend; else f94 = 0;
    } else want = Want::title;
}

// ------------------------------------------------------------------------------- 11: help
void Menu::open_help(int topic, int page, int back, bool index) {
    f146 = {index ? 1 : 2, index ? 1 : 2, index ? 0 : topic, index ? 0 : page, back, index ? 1 : 0};
}
bool Menu::help_back() { se(1); if (f146[5] & 1) { f146[1] = 1; return false; } f146[1] = 0; return true; }
bool Menu::help_screen() {
    labels.set(0, 1);
    if (f146[0] != f146[1]) { f146[0] = f146[1]; f146[3] = 0; f136 = true; }
    const auto pages = [&](int k) { return (int(help_.at(std::size_t(k)).size()) - 1 + 16) / 17; };
    switch (f146[0]) {
    case 0: open_help(0, 0, 8, true); f136 = true; return false;
    case 1:
        if (pressed(k_ok)) { f146[1] = 2; se(1); }
        else if (repeat(k_vertical)) { const int n = std::max(int(help_.size()), 1); f146[2] = (f146[2] + (repeat(k_up) ? -1 : 1) + n) % n; se(1); }
        else if (pressed(k_soft2)) { se(1); f146[1] = 0; if (f146[4] == -1) return true; f94 = 12; }
        return false;
    case 2:
        if (repeat(k_ok | k_left | k_right)) {
            const int step = repeat(k_left) ? -1 : 1, n = pages(f146[2]);
            if (repeat(k_ok) && f146[3] + step == n) return help_back();
            if (n > 1) { f146[3] = (f146[3] + step + n) % n; f136 = true; se(1); }
        } else if (pressed(k_soft2)) return help_back();
        return false;
    default: return true;
    }
}

// ------------------------------------------------------------------------------- 13: shops
bool Menu::shop_info(int id) {
    if (magic_shop_ || !wearable(item(id))) return false;
    labels.set(12, 1);
    if (!pressed(k_soft1)) return false;
    se(1); f118 = true; f119 = id;
    return true;
}
void Menu::shop_reset() { f97[1] = f97[2] = f97[3] = f97[4] = 0; f114.fill(0); scroll(0, stock_, 10); }
void Menu::shop_magic(int id) {
    const auto& s = t_.magic.at(std::size_t(id));
    for (int k = 0; k < 5; ++k) {
        f114[std::size_t(k)] = 0;
        const Member* m = at(k);
        if (!m) continue;
        const int pic = f104[std::size_t(k)];
        const bool can = s.f150 >= 0 && s.f150 < 20 && (m->f227[std::size_t(s.f150)] & 1 << (s.f151 - 1)) != 0;
        if (!can) play(pic, 0); else if (f143[std::size_t(pic)].anim != 14) play(pic, 14);
    }
}
void Menu::shop_item(int id, int sell) {
    static const int rank[5] = {4, 2, 0, 1, 3};
    const int kind = t_.items.at(std::size_t(id)).f258;
    f115 = 0;
    for (int k = 0; k < 5; ++k) {
        const int was = f114[std::size_t(k)];
        f114[std::size_t(k)] = 0;
        const int who = g_.member_at(k);
        if (who == -1) continue;
        Member& m = g_.members[std::size_t(who)];
        for (int slot = 0; slot < 5; ++slot) {
            if (!prog_.can_equip(id, slot, who, false)) continue;
            int mark = 0;
            if (m.equip[std::size_t(slot)] == id) { ++f115; mark = 4; }
            if (sell == 1) continue;
            if (mark == 0) {                                                // try it on
                prog_.equip_status(m);
                const int held = m.equip[std::size_t(slot)];
                m.equip[std::size_t(slot)] = id;
                int other = -1, other_held = 0;
                if (kind > 0 && kind <= 14 && slot <= 1 && (t_.items[std::size_t(id)].f269 & 1)) { other = slot ^ 1; other_held = m.equip[std::size_t(other)]; m.equip[std::size_t(other)] = 0; }
                prog_.equip_status(m);
                stats_of(who);
                m.equip[std::size_t(slot)] = held;
                if (other >= 0) m.equip[std::size_t(other)] = other_held;
                prog_.equip_status(m);
                int now = 0, then = 0;
                if (kind > 0 && kind <= 14) { now = power(m); then = f121[7]; }
                else if (kind >= 16 && kind <= 23) { now = m.totals[9]; then = f121[9]; }
                if ((kind > 0 && kind <= 14) || (kind >= 16 && kind <= 23)) mark = now < then ? 2 : now == then ? 1 : 3;
            }
            if (rank[mark] < rank[f114[std::size_t(k)]]) f114[std::size_t(k)] = mark;
        }
        if (f114[std::size_t(k)] == 0) play(f104[std::size_t(k)], 0);
        else if (was == 0) play(f104[std::size_t(k)], 14);
    }
    f117 = kind >= 1 && kind <= 23 && kind != 15;
}
bool Menu::shop_screen() {
    const int stock = stock_;
    const auto show_goods = [&](int id) { if (magic_shop_) shop_magic(id); else shop_item(id, 0); };
    const auto tell = [&](int id) { ask(0, sys(id), 101, 0, true); };       // method_116
    static constexpr int right[9] = {1, 1, 1, -1, 0, 0, 1, 1, 0};
    if (f100 >= 0 && f100 < 9 && right[f100] >= 0) labels.set(0, right[f100]);
    switch (f100) {
    case 0:
        if (pressed(k_ok)) {
            se(1);
            f136 = true;
            if (f97[0] == 0) { shop_reset(); f100 = 1; f97[3] = goods_[0]; show_goods(f97[3]); }
            else if (f97[0] == 1) {
                if (f116) { shop_reset(); f100 = 6; bag_list(); f97[3] = f919[0]; shop_item(f97[3], 1); } else se(3);
            } else return true;
        } else if (repeat(k_sides)) { se(1); f97[0] = (f97[0] + (repeat(k_left) ? -1 : 1) + 3) % 3; }
        else if (pressed(k_soft2)) { se(1); return true; }
        return false;
    case 1: {
        if (shop_info(goods_[std::size_t(f97[1])])) return false;
        const int row = step_value(f97[1], stock, false);
        if (row != f97[1]) { se(1); f97[1] = row; f97[3] = goods_[std::size_t(row)]; show_goods(f97[3]); scroll(row, stock, 10); }
        else if (pressed(k_ok)) {
            const int id = goods_[std::size_t(row)];
            const int price = magic_shop_ ? t_.magic.at(std::size_t(id)).f152 : t_.items.at(std::size_t(id)).f259;
            const bool full = !magic_shop_ && count_of(id) >= 99;
            const bool known = magic_shop_ && id < 256 && (g_.side_magic[std::size_t(g_.item_side)][std::size_t(id / 8)] >> (id % 8) & 1);
            if (full) { se(3); tell(195); }
            else if (known) { se(3); tell(198); }
            else if (gil() < price) { se(3); tell(194); }
            else { se(1); f97[2] = 1; f97[3] = id; f97[4] = price; f100 = magic_shop_ ? 3 : 2; }
            f136 = true;
        } else if (pressed(k_soft2)) { se(1); f100 = 0; f136 = true; }
        return false;
    }
    case 2: {
        const int id = f97[3];
        if (shop_info(id)) return false;
        const int price = t_.items.at(std::size_t(id)).f259;
        if (repeat(k_left | k_right | k_up | k_down)) {
            int n = step_count(f97[2], 99 - count_of(id));
            if (n > 1 && gil() < price * n) n = std::max(price > 0 ? gil() / price : n, 1);
            if (n != f97[2]) { se(1); f97[2] = n; f97[4] = price * n; }
        } else if (pressed(k_ok)) { se(4); pay(-f97[4]); prog_.add_item(id, f97[2]); f100 = 4; f116 = true; f124 = 0; f136 = true; }
        else if (pressed(k_soft2)) { se(1); f100 = 1; f136 = true; }
        return false;
    }
    case 3:
        if (pressed(k_ok)) {
            se(4);
            pay(-f97[4]);
            if (const int id = f97[3]; id < 256) { auto& b = g_.side_magic[std::size_t(g_.item_side)][std::size_t(id / 8)]; b = std::uint8_t(b | 1 << id % 8); }
            f100 = 5; f124 = 0; f136 = true;
        } else if (pressed(k_soft2)) { se(1); f100 = 1; f136 = true; }
        return false;
    case 4: case 5: if (++f124 >= 10) { f100 = 1; f97[2] = 0; f136 = true; } return false;
    case 6: {
        const int id = f97[3];
        if (shop_info(id)) return false;
        const int was = f97[1];
        sell_input();
        const int now = f918 + f916;
        if (was != now) { f97[1] = now; f97[3] = f919[std::size_t(now)]; shop_item(f97[3], 1); }
        else if (pressed(k_ok)) {
            const auto& it = t_.items.at(std::size_t(id));
            if (it.f269 & 8) se(3);
            else if (id > 0) { se(1); f100 = 7; shop_item(id, 1); f97[2] = 1; f97[4] = sell_price(it); f136 = true; }
        } else if (pressed(k_soft2)) { se(1); f100 = 0; f136 = true; }
        return false;
    }
    case 7: {
        const int id = f97[3];
        if (shop_info(id)) return false;
        if (repeat(k_left | k_right | k_up | k_down)) {
            const int n = step_count(f97[2], count_of(id));
            if (n != f97[2]) { se(1); f97[2] = n; f97[4] = sell_price(t_.items[std::size_t(id)]) * n; }
        } else if (pressed(k_ok)) { se(4); f100 = 8; f124 = 0; f136 = true; }
        else if (pressed(k_soft2)) { se(1); f100 = 6; f136 = true; }
        return false;
    }
    case 8: {
        if (++f124 < 10) return false;
        const int id = f97[3];
        pay(f97[4]);
        prog_.add_item(id, -f97[2]);
        if (count_of(id) == 0) {
            const int row = f97[1], top = f918;
            f116 = bag_list() > 0;
            const int at_row = std::min(std::max(f915 - 1, 0), row);
            int first = std::min(std::max(top, at_row - 19), at_row);
            first = std::max(first - (std::max(20 - (f915 - first), 0) / 2 << 1), 0);
            f916 = at_row - first; f918 = first;
            if (f116) { f97[1] = at_row; f97[3] = f919[std::size_t(at_row)]; shop_item(f97[3], 1); }
        }
        if (f915 == 0) { f100 = 0; f136 = true; } else f100 = 6;
        return false;
    }
    default: return true;
    }
}

// ------------------------------------------------------------------------------- 14: choosing the party
bool Menu::party_screen() {
    bool leave = false;
    const bool status = f147[0] != 0;
    if (f147[0] == 0) {
        if (pressed(k_ok)) {
            if (f147[1] == 0) {
                const int who = g_.member_at(f147[3]);
                if (who != -1 && (g_.members[std::size_t(who)].ability_selection & 128)) { se(3); ask(0, text(347), 0, 0, true); }
                else { se(1); f147[1] = 1; f136 = true; }
            } else {
                const int in = f919[std::size_t(f147[4])], out = g_.member_at(f147[3]);
                int count = 0;
                for (int k = 0; k < 5; ++k) count += g_.member_at(k) != -1;
                if (in == -1 && !(count > 1 && out != -1)) se(3);
                else {
                    field_.put_member(f147[3], in);
                    se(1);
                    if (in == -1) { if (out != -1) { f919[std::size_t(f915++)] = out; scroll(f147[4], f915, 6); } }
                    else {
                        f919[std::size_t(f147[4])] = out;
                        if (out == -1) {
                            --f915;
                            for (int k = f147[4]; k < f915; ++k) f919[std::size_t(k)] = f919[std::size_t(k + 1)];
                            f147[4] = std::min(std::max(f147[4], 0), f915 - 1);
                            if (f113 > 0 && f915 <= f113 + 6) f113 -= f113 + 6 - f915;
                        }
                    }
                    f147[1] = 0;
                    f136 = true;
                }
            }
        } else if (pressed(k_soft1)) {
            if ((f147[1] == 0 ? g_.member_at(f147[3]) : f919[std::size_t(f147[4])]) != -1) { se(1); f128 = 0; f147[0] = 1; f136 = true; }   // (the jar also turns to the first page)
        } else if (pressed(k_soft2)) {
            se(1);
            if (f147[1] == 0) leave = true; else { f147[1] = 0; f136 = true; }   // (the jar paints the still parts again)
        } else if (pressed(10)) {
            if (f147[1] == 0 && f147[2] > 0) { g_.side = (g_.side + (pressed(2) ? -1 : 1) + f147[2]) % f147[2]; f136 = true; }
        } else {
            const int was = f147[1] == 1 ? f147[4] : f147[3], n = f147[1] == 1 ? f915 : 5, now = step_value(was, n, true);
            if (now != was) {
                if (f147[1] == 0) f147[3] = now; else { f147[4] = now; scroll(now, n, 6); }
                se(1);
                f136 = true;
            }
        }
    } else if (pressed(k_soft1 | k_soft2)) { se(1); f147[0] = 0; f136 = true; }
    else if (repeat(10)) {
        int count = 0;
        for (int k = 0; k < 5; ++k) count += g_.member_at(k) != -1;
        if (f147[1] == 0 ? count > 1 : f915 > 2) {
            const int step = repeat(2) ? -1 : 1;
            se(1);
            if (f147[1] == 0) f147[3] = slot_from(f147[3] + step, step);
            else { const int n = f915 - 1; f147[4] = 1 + (f147[4] - 1 + step + n) % n; scroll(f147[4], n, 6); }
            f136 = true;
        }
    } else if (const int turn = pressed(k_left) ? -1 : pressed(k_right) ? 1 : 0; turn != 0) {   // (the jar: the status pages turn here too)
        se(1);
        f128 = (f128 + turn + 2) % 2;
        f136 = true;
    }
    if (status) labels.set(13, 1);
    else if (!leave) labels.set((f147[1] == 0 ? g_.member_at(f147[3]) : f919[std::size_t(f147[4])]) == -1 ? 0 : 12, 1);
    if (leave) g_.side = f147[5];
    return leave;
}

// ------------------------------------------------------------------------------- 15: a name
void Menu::name_reset() {
    f129.fill(std::string());
    name_length_ = lang::active() ? 9 : 5;
    const auto chars = characters(f133);
    f131 = int(chars.size());
    for (std::size_t k = 0; k < chars.size() && k < std::size_t(name_length_); ++k) f129[k] = chars[k];
    if (f131 >= name_length_) f131 = name_length_ - 1;
}
void Menu::name_table(int hiragana) {
    for (auto& row : f130) row.fill(0);
    const bool latin_keys = lang::active() || sys(213).empty();
    static constexpr const char* latin[10] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ", "abcdefghij", "klmnopqrst", "uvwxyz", "0123456789", "'-.!?", "", ""};
    for (std::size_t r = 0; r < 10; ++r) {
        const auto chars = characters(latin_keys ? std::string(latin[r]) : sys(int(r) + 213));
        for (std::size_t c = 0; c < chars.size() && c < 10; ++c) {
            int cp = code_point(chars[c]);
            if (hiragana == 1 && cp >= 12449 && cp <= 12531) cp -= 96;
            if (cp != 12288 && cp != ' ') f130[r][c] = cp;
        }
    }
    for (std::size_t c = 5; c < 10; ++c) { f130[7][c] = -1; f130[8][c] = c < 8 ? -2 : -3; f130[9][c] = c < 8 ? -4 : -5; }
    if (latin_keys) for (std::size_t c = 5; c < 10; ++c) f130[8][c] = 0;
}
bool Menu::name_screen() {
    if (f100 == 1) {
        if (dialog_.result == 100) { g_.members[std::size_t(std::clamp(f134, 0, 19))].name = f132; return true; }
        f100 = 0;
        return false;
    }
    bool erase = false, accept = false;
    labels.set(19, 2);
    if (pressed(k_soft1)) erase = true;
    else if (pressed(k_soft2)) accept = true;
    else if (pressed(k_ok)) {
        const int key = f130[std::size_t(f97[4])][std::size_t(f97[3])];
        se(1);
        if (key == -1) name_reset();
        else if (key == -2 || key == -3) { name_table(key == -3); f136 = true; }
        else if (key == -4) erase = true;
        else if (key == -5) accept = true;
        else if (key > 0 && f131 < name_length_) {
            se(1);
            f129[std::size_t(f131)] = utf8(key);
            if (++f131 >= name_length_) { --f131; f97[3] = 8; f97[4] = 9; }
        }
    }
    if (accept) {
        if (f131 <= 0) se(3);
        else {
            se(1);
            f132.clear();
            for (std::size_t k = 0; k < std::size_t(name_length_) && !f129[k].empty(); ++k) f132 += f129[k];
            ask(1, f132 + (sys(212).empty() ? " OK?" : sys(212)), 101, 2, true);
            dialog_.sound = 2;
            f100 = 1;
        }
        return false;
    }
    if (erase) {
        auto& here = f129[std::size_t(f131)];
        if (!here.empty()) { se(1); here.clear(); return false; }
        if (f131 > 0) --f131;
        auto& before = f129[std::size_t(f131)];
        if (!before.empty()) { se(1); before.clear(); } else se(3);
        return false;
    }
    const int dy = repeat(k_up) ? -1 : repeat(k_down) ? 1 : 0, dx = dy != 0 ? 0 : repeat(k_left) ? -1 : repeat(k_right) ? 1 : 0;
    if (dx == 0 && dy == 0) return false;
    const auto cell = [&] { return f130[std::size_t(f97[4])][std::size_t(f97[3])]; };
    const int was = cell();
    for (int guard = 0; guard < 20; ++guard) {
        if (dy) f97[4] = (f97[4] + dy + 10) % 10; else f97[3] = (f97[3] + dx + 10) % 10;
        if (cell() != 0 && cell() != was) break;
    }
    se(1);
    const int now = cell();
    while (f97[3] > 0 && now == f130[std::size_t(f97[4])][std::size_t(f97[3] - 1)]) --f97[3];
    return false;
}

// ------------------------------------------------------------------------------- diagnostics
std::vector<std::pair<std::string, std::vector<int>>> Menu::observe() const {
    std::vector<std::pair<std::string, std::vector<int>>> out;
    auto put = [&](const std::string& name, const auto& values) { std::vector<int> v; for (auto x : values) v.push_back(int(x)); out.emplace_back(name, std::move(v)); };
    auto one = [&](const char* name, int v) { put(name, std::array<int, 1>{v}); };
    one("want", int(want)); one("91", f91_); one("92", f92_); one("93", f93); one("94", f94); one("95", f95); put("97", f97); one("98", f98); one("100", f100);
    one("105", f105); one("106", f106); one("107", f107); one("108", f108); one("109", f109); one("111", f111); one("112", f112); one("113", f113);
    put("114", f114); one("115", f115); one("116", f116); one("118", f118); put("120", f120); put("121", f121);
    one("123", f123); one("128", f128); put("122", std::vector<int>(f122.begin(), f122.begin() + std::clamp(f123, 0, 20)));
    one("131", f131); one("137", f137); put("144", f144); put("145", f145); put("146", f146); put("147", f147);
    one("914", f914); one("915", f915); one("916", f916); one("917", f917); one("918", f918);
    put("919", std::vector<int>(f919.begin(), f919.begin() + std::clamp(f915, 0, 640)));
    one("1003", f1003); put("1004", std::vector<int>(f1004.begin(), f1004.begin() + std::clamp(f1003, 0, 128)));
    one("1021", f1021); one("1048", f1048);
    put("1052", std::array<int, 5>{dialog_.on, dialog_.keep, dialog_.state, dialog_.result, dialog_.cursor});
    for (int k = 0; k < 5; ++k) if (const Member* m = g_.at(k)) {
        std::vector<int> v{m->hp, m->mp, m->condition, m->job, m->row, m->hero, m->f206};
        for (int x : m->equip) v.push_back(x);
        for (int x : m->totals) v.push_back(x);
        for (int x : m->f232) v.push_back(x);
        out.emplace_back("m" + std::to_string(k), std::move(v));
    }
    put("999", g_.gil);
    put("998", g_.slots[std::size_t(g_.side)]);
    std::vector<int> bag;
    for (int k = 0; k < 640; ++k) if (bag_at(k) > 0) { bag.push_back(bag_at(k)); bag.push_back(count_of(bag_at(k))); }
    put("1008", bag);
    put("options", std::array<int, 6>{(volume + (volume_step_ ? 1 : 0)) % 4, g_.f974, g_.battle_speed, g_.message_speed, g_.f977, g_.f978});
    return out;
}
}  // namespace trainman::mmenu
