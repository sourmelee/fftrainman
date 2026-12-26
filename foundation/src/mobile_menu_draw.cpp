// The Mobile menus' pictures (class_5.method_135 and class_20's layout records, method_957..967),
// from FFOracle's jar-verified model ffd/mobile/menu_text.py. A screen paints its still parts into
// an off-screen image when field_136 asks, then copies it and paints the moving parts.
#include "trainman/language.hpp"
#include "trainman/mobile_menu.hpp"
#include <algorithm>
#include <cstdlib>

namespace trainman::mmenu {
namespace {
constexpr std::uint32_t white = 0xFFFFFFFFu, black = 0xFF000000u, grey = 0xFF808080u, yellow = 0xFFFFFF00u, orange = 0xFFFFCC00u, cyan = 0xFF00E9FFu;
constexpr std::uint32_t better = std::uint32_t(-11862198), worse = std::uint32_t(-114118), worse_gear = std::uint32_t(-48582), green = 0xFF00FF00u, red = 0xFFFF0000u;
constexpr int icon_of_kind[26] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 26, 0};
constexpr int sort_messages[15] = {64, 65, 69, 64, 65, 69, 67, 68, 69, 67, 68, 69, 67, 68, 69};   // field_89
std::string pad(int v, int n) { std::string s = std::to_string(v); while (int(s.size()) < n) s = " " + s; return s; }   // method_969
}  // namespace

struct MenuDraw {
    Menu& m;
    const field::PanelFont& font;
    Image& screen;
    Image* g;
    std::uint32_t ink = white;
    const Member* member = nullptr;                             // field_1078
    std::array<mfx::Picture*, 16> pic_{};                       // field_1079
    bool raw_level = false;

    MenuDraw(Menu& menu, const field::PanelFont& f, Image& s) : m(menu), font(f), screen(s), g(&s) {}
    mui::Painter ui() { mui::Painter p(*g, font, m.jar_); p.colour(ink); return p; }
    void color(std::uint32_t c) { ink = c; }
    void fill(int x, int y, int w, int h) { ui().fill(x, y, w, h); }
    void line(int a, int b, int c, int d) { ui().line(a, b, c, d); }
    void icon(int x, int y, int sx, int sy, int w, int h, int alpha = 255) { ui().icon(x, y, sx, sy, w, h, 0, alpha); }
    void text(const std::string& s, int x, int y, int fl) { ui().text(s, x, y, fl); }
    void num(int v, int x, int y) { text(std::to_string(v), x, y, 12); }
    void window(int x, int y, int w, int h) { ui().window(x, y, w, h); }
    std::vector<std::string> split(const std::string& s, int width) const {            // method_1045
        std::vector<std::string> out;
        std::string row;
        for (std::size_t i = 0; i < s.size();) {
            const unsigned char c = static_cast<unsigned char>(s[i]);
            if (c == '\n') { out.push_back(row); row.clear(); ++i; continue; }
            const std::size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
            const std::string ch = s.substr(i, n);
            if (!row.empty() && int(font.measure(row + ch)) > width) { out.push_back(row); row.clear(); }
            row += ch;
            i += n;
        }
        if (!row.empty() || out.empty()) out.push_back(row);
        return out;
    }
    void lines(const std::string& s, int x, int y, int fl, int width = 240) {           // method_988
        const auto rows = split(s, width);
        const int n = int(rows.size()), h = n * 12 + ((n - 1) << 1);
        if (fl & 16) y -= h >> 1; else if (fl & 32) y -= h;
        for (int k = 0; k < n; ++k) text(rows[std::size_t(k)], x, y + k * 14, (fl & 7) | 8);
    }
    void picture(const mfx::Picture& p) {
        mfx::Canvas cv{*g};
        mfx::draw_picture(cv, p, [&](int slot) { return m.sheet_image(slot); });
    }
    void cursor(int x, int y, int alpha = 255, bool sway = false) {
        if (sway && !(m.frame & 8)) x += 2;
        if (m.jar_.icon_all) { icon(x, y, 8, 40, 16, 16, alpha); return; }
        // The hand lives in the optional JAR. Keep a pointer without that sheet.
        const auto saved = ink;
        color(yellow);
        for (int i = 0; i < 6; ++i) fill(x + 6 + i, y + 2 + i, 1, 11 - 2 * i);
        color(saved);
    }
    int blink() const { return 64 + 128 * (m.f95 & 1); }
    int beat() const { return m.f95 / 6 % 2; }

    // ---- layout records
    int s16(std::size_t p) const { return p + 2 <= m.layout_.size() ? int(std::int16_t(m.layout_[p] << 8 | m.layout_[p + 1])) : 0; }
    int u8(std::size_t p) const { return p < m.layout_.size() ? m.layout_[p] : 0; }
    int P(int i, int k) const {                                                         // method_960
        if (i < 0 || i >= s16(0)) return -1;
        const std::size_t p = std::size_t(i) * 12 + 2;
        switch (k) {
        case 0: return u8(p); case 1: return s16(p + 1); case 2: return u8(p + 3); case 3: return s16(p + 4);
        case 4: return u8(p + 6); case 5: return u8(p + 7); case 6: return u8(p + 8); case 7: return s16(p + 9); case 8: return u8(p + 11);
        default: return -1;
        }
    }
    std::array<int, 4> box(int i) const { return {P(i, 2), P(i, 3), P(i, 6), P(i, 7)}; }
    void L(int a, int b, int dx = 0, int dy = 0) { for (; a <= b; ++a) R(a, dx, dy); }  // method_959
    std::string field(const Member& w, int k) const {                                   // record kind 5: a member's value
        const auto& jobs = m.t_.jobs;
        const int own = w.job, other = m.u_int_[0];
        const auto job_of = [&](int j) -> const mdata::Job& { return jobs.at(std::size_t(j)); };
        const int cap = m.g_.max_job_level;
        const auto lv = [&](int j) { return w.job_level.at(std::size_t(j)); };
        const auto points = [&](int j) { return w.job_points.at(std::size_t(j)); };
        const auto limit = [&](int j) { return w.job_cap.at(std::size_t(j)); };
        switch (k) {
        case 0: return w.name;
        case 1: return job_of(own).name;
        case 2: return std::to_string(w.level + 1);
        case 3: case 10: {
            const int j = k == 3 ? own : other;
            if (!(job_of(j).f255 & 1)) return "--";
            return lv(j) >= 20 && !raw_level ? m.sys(105) : std::to_string(lv(j));
        }
        case 4: return std::to_string(w.hp);
        case 5: return std::to_string(w.totals[0]);
        case 6: return std::to_string(w.mp);
        case 7: return std::to_string(w.totals[1]);
        case 8: case 9: case 11: case 12: {
            const int j = k <= 9 ? own : other;
            if (!(job_of(j).f255 & 1) || lv(j) + 1 >= cap || lv(j) + 1 >= limit(j)) return "----";
            return std::to_string(k == 8 || k == 11 ? points(j) : job_of(j).f251.at(std::size_t(lv(j))));
        }
        case 13: case 14: {
            const int j = k == 13 ? own : other;
            if ((job_of(j).f255 & 1) && lv(j) < 20 && lv(j) < cap && lv(j) < limit(j))
                return pad(points(j), 4) + m.sys(3) + pad(job_of(j).f251.at(std::size_t(lv(j))), 4);
            return m.sys(12) + m.sys(3) + m.sys(12);
        }
        case 15: return std::to_string(w.exp);
        case 16: return w.level >= 99 || w.level + 1 >= m.g_.max_level ? m.sys(119) : std::to_string(m.prog_.level_row(w.level + 1, 3) - w.exp);
        case 17: case 18: {
            const int j = k == 17 ? own : other;
            return (job_of(j).f255 & 1) ? pad(lv(j), 2) + "/" + pad(cap, 2) : std::string("----");
        }
        case 26: return std::to_string(m.power(w));
        case 32: return std::to_string(w.hero);
        case 33: case 34: { const int j = k == 33 ? own : other; return (job_of(j).f255 & 1) ? std::to_string(limit(j)) : std::string("----"); }
        default: return k >= 19 && k <= 31 ? std::to_string(w.totals[std::size_t(k - 19)]) : std::string();
        }
    }
    void R(int i, int dx = 0, int dy = 0) {                                             // method_958 / 957
        if (i < 0 || i >= s16(0)) return;
        const std::size_t p = std::size_t(i) * 12 + 2;
        const int kind = u8(p), v = s16(p + 1), v6 = u8(p + 6), v7 = u8(p + 7), v8 = u8(p + 8), v9 = s16(p + 9), flags = u8(p + 11), fl = flags & 63;
        int x = u8(p + 3) + dx;
        const int y = s16(p + 4) + dy;
        const auto out = [&](const std::string& s) { if (flags & 64) lines(s, x, y, fl); else text(s, x, y, fl); };
        const std::size_t r = std::size_t(std::clamp(v, 0, 15));
        const int slow = m.frame >> 3 & 1;
        switch (kind) {
        case 1: out(m.sys(v)); break;
        case 2: if (v == 0) icon(x, y, v6, v7, v8, v9); else if (v == 1) ui().system(x, y, v6, v7, v8, v9); break;
        case 3: window(x, y, v8, v9); break;
        case 4: out(m.u_str_[r]); break;
        case 5: if (member) out(field(*member, v)); break;
        case 6: if (pic_[r]) { pic_[r]->x = x; pic_[r]->y = y; picture(*pic_[r]); } break;
        case 7: {
            const int t = m.u_int_[r], h = t / 3600, mm = t / 60 % 60;
            text(std::to_string(h), x + 12, y, 12);
            if ((m.frame & 15) > 3 || !(flags & 128)) text(m.sys(4), x + 12, y, 9);
            text((mm < 10 ? "0" : "") + std::to_string(mm), x + 18, y, 9);
            break;
        }
        case 8: text(std::to_string(m.u_int_[r]), x, y, fl); break;
        case 9:
            if (v == 0) icon(x, y, 8, 40, 16, 16);
            else if (v <= 2) icon(x, y, 64 + ((v - 1) << 3) + (slow << 4), 0, 8, 8);
            else if (v <= 4) icon(x, y, 152 + (v - 3) * 6 + slow * 12, 0, 6, 8);
            break;
        case 10: for (int k = 0; k < 22; ++k) if (m.u_int_[r] & (1 << k)) { icon(x, y, k << 3, 8, 8, 8); x += 8; } break;
        case 11:
            if (const auto* it = m.item(m.u_int_[r]); it && m.u_int_[r] > 0) {
                if (const int ic = icon_of_kind[std::clamp(it->f258, 0, 25)]) icon(x, y + 2, (ic - 1) << 3, 8, 8, 8);
                text(it->name, x + 10, y, 9);
            }
            break;
        case 12: out(std::to_string((v < 13 ? m.f120 : m.f121)[std::size_t(v % 13)])); break;
        case 13: {
            static const int region[4][4] = {{136, 48, 29, 8}, {168, 48, 23, 8}, {128, 0, 8, 8}, {160, 40, 29, 8}};
            const auto& q = region[v & 3];
            icon(x, y, q[0], q[1], q[2], q[3]);
            break;
        }
        default: break;
        }
    }

    // ---- shared parts
    void begin() { g = &m.buffer_; color(black); fill(0, 0, 240, 320); }
    void blit() { g = &screen; screen = m.buffer_; }
    static std::uint32_t hp_colour(const Member& w) { return w.hp == 0 ? red : w.hp <= w.totals[0] / 8 ? std::uint32_t(-891614) : white; }
    static void pose(const Member& w, mfx::Picture& p) { p.play(w.hp != 0 && !(w.condition & 128) ? (w.hp <= w.totals[0] / 8 ? 3 : 0) : 9); }
    mfx::Picture* sprite(int slot) { return &m.f143[std::size_t(m.f104[std::size_t(slot)])]; }
    void main_panel(const Member* w, mfx::Picture* p, int y, int jobs) {                // method_1084
        if (!w) return;
        member = w;
        color(white);
        L(31, 34, 0, y);
        if (jobs == 0) for (int k = 35; k < 43; ++k) { color(k == 36 ? hp_colour(*w) : white); R(k, 0, y); }
        else for (int k = 43; k < 47; ++k) { color(k == 44 && m.mastered(*w, w->job) ? yellow : white); R(k, 0, y); }
        color(white);
        if (p) { pose(*w, *p); pic_[0] = p; R(47, w->row << 4, y); }
        for (int k = 1; k < 16; ++k) if (w->condition & (1 << (k - 1))) R(k, 0, y);
    }
    void side_panel(const Member* w, mfx::Picture* p, int y) {                          // method_1085
        if (!w) return;
        member = w;
        color(white);
        L(48, 51, 0, y);
        for (int k = 52; k < 60; ++k) { color(k == 53 ? hp_colour(*w) : white); R(k, 0, y); }
        if (p) { pose(*w, *p); pic_[0] = p; R(60, 0, y); }
        for (int k = 16; k < 31; ++k) if (w->condition & (1 << (k - 16))) R(k, 0, y);
    }
    void targets(int x, int y, int row, bool all) {                                     // method_139
        for (int k = 0; k < 5; ++k) if (m.at(k)) side_panel(m.at(k), sprite(k), 24 + k * 42);
        x += 2; y += 22;
        if (all) { for (int k = 0; k < 5; ++k) if (m.at(k)) cursor(x, y + k * 42, blink()); }
        else cursor(x, y + row * 42);
    }
    void party_arrows(int y, int x1, int x2, bool on) {                                 // method_149
        int count = 0;
        for (int k = 0; k < 5; ++k) count += m.at(k) != nullptr;
        if (!on && count <= 1) return;
        const int b = (m.f95 & 6) == 0 ? 1 : 0;
        icon(x1 + 1, y + 2, 70, 40, 15, 10); icon(x1, y + b, 40, 40, 15, 10);
        icon(x2 + 1, y + 2, 70, 40, 15, 10); icon(x2, y + b, 55, 40, 15, 10);
    }
    void equip_items(int x, int y, int top, int h, bool cur) {                          // method_877
        const int n = (h - 10) / 14;
        for (int k = 0; k < n && m.f918 + k < m.f915; ++k) {
            const bool on = m.shown(m.f918 + k);
            const int id = m.f919[std::size_t(m.f918 + k)];
            color(on ? white : grey);
            std::string s;
            if (id == 0) s = m.f914 == 4 ? std::string() : m.sys(113);
            else {
                const auto& it = m.t_.items[std::size_t(id)];
                s = it.name;
                if (const int ic = icon_of_kind[std::clamp(it.f258, 0, 25)]) icon(x - 10, y + 2 + k * 14, (ic - 1) << 3, on ? 8 : 16, 8, 8);
                num(m.count_of(id), x + 108, y + k * 14);
            }
            text(s, x, y + k * 14, 9);
        }
        if (!cur) return;
        cursor(x - 16, y - 2 + m.f917 * 14);
        const int a = 64 + ((m.frame >> 3 & 1) << 4);
        if (m.f918 > 0) icon(62, top, a, 0, 8, 6);
        if (m.f918 < m.f915 - n) icon(62, top + h - 6, a + 8, 0, 8, 6);
    }
    void sell_items(int y, int h) {                                                     // method_879
        const int n = (h - 6) / 16 << 1;
        for (int k = 0; k < n && m.f918 + k < m.f915; ++k) {
            const int i = m.f918 + k, x = 4 + k % 2 * 116, id = m.f919[std::size_t(i)], at = y + 10 + ((k / 2) << 4);
            const bool on = m.shown(i);
            if (const int ic = m.f920[std::size_t(i)]) icon(x, at + 2, (ic - 1) << 3, on ? 8 : 16, 8, 8);
            color(on ? white : grey);
            if (id != 0) { text(m.t_.items[std::size_t(id)].name, x + 8, at, 9); num(m.count_of(id), x + 116, at); }
        }
        cursor(m.f916 % 2 * 116, y + 10 + ((m.f916 / 2) << 4));
        const int a = 64 + ((m.frame >> 3 & 1) << 4);
        if (m.f918 > 0) icon(116, y, a, 0, 8, 6);
        if (m.f918 < m.f915 - n) icon(116, y + h - 6, a + 8, 0, 8, 6);
    }
    void spells(int y0, int y1, int h, bool arrows) {                                   // method_880
        const int cols = m.f914 == 3 ? 3 : 2, x0 = m.f914 == 3 ? 20 : 10, dx = m.f914 == 3 ? 72 : 120;
        const int last = std::max(0, m.f915 / cols + (m.f915 % cols > 0) - 8);
        for (int k = 0; k < cols << 3; ++k) {
            const int i = m.f918 * cols + k, x = x0 + k % cols * dx, y = y0 + k / cols * 18;
            if (i >= m.f915) break;
            const bool on = m.shown(i);
            if (const int id = m.f919[std::size_t(i)]; id != 0) {
                if (const int ic = m.f920[std::size_t(i)]) icon(x, y + 2, (ic - 1) << 3, on ? 8 : 16, 8, 8);
                color(on ? white : grey);
                text(m.t_.magic[std::size_t(id)].name, x + 8, y, 9);
            }
            if (i == m.f916) cursor(x - (m.f914 == 3 ? 16 : 8), y);
        }
        if (!arrows) return;
        const int a = 64 + ((m.frame >> 3 & 1) << 4);
        if (m.f918 > 0) icon(116, y1 + 5, a, 0, 8, 6);
        if (m.f918 < last) icon(116, y1 + h - 11, a + 8, 0, 8, 6);
    }
    void ability_row(int id, int x, int y, std::uint32_t c) {                           // method_137
        color(c);
        if (id > 0 || id == -100) {
            const auto& a = m.t_.abilities.at(std::size_t(id));
            if (a.f51 & 1) icon(x, y + 1, 91, 40, 3, 10);
            if (!(a.f47 & 2)) icon(x + 3, y + 2, (a.f36 - 1) << 3, 32, 8, 8);
            text(a.name, x + 12, y, 9);
        } else text(m.sys(9), x + 12, y, 9);
    }
    int ability_windows(const Member& w, int x, int y, int sel) {                       // method_138
        int found = -1, y2 = y;
        if (w.f229 > 0) {
            const int h = (w.f229 << 4) + 16;
            window(x, y, 120, h);
            icon(x + 8, y + 4, 96, 40, 62, 8);
            for (int k = 0; k < w.f229; ++k) {
                const int ry = y + 14 + (k << 4);
                const int id = w.f230[std::size_t(k)];
                ability_row(id, x + 7, ry, orange);
                if (k == sel) found = ry;
            }
            y2 = y + h;
        }
        if (w.f231 > 0) {
            window(x, y2, 120, w.f231 * 24 + 16);
            icon(x + 8, y2 + 4, 96, 48, 40, 8);
            for (int k = 0; k < w.f231; ++k) {
                const int id = w.f232[std::size_t(k)], size = id > 0 ? m.t_.abilities.at(std::size_t(id)).f36 : 1;
                int ry = y2 + 12 + k * 24;
                color(0xFF8888E0u);
                line(x + 2, ry, x + 116, ry);
                ry += size * 24 / 2 - 6;
                ability_row(id, x + 7, ry, white);
                if (k + w.f229 == sel) found = ry;
                if (id > 0) k += size - 1;
            }
        }
        return found;
    }
    void who_wears(const mdata::Item& it) {                                             // method_141
        std::vector<int> jobs;
        for (int k = 0; k < 20 && std::size_t(k) < m.t_.jobs.size(); ++k) if (m.prog_.job_unlocked(k) && (m.t_.jobs[std::size_t(k)].f255 & 2)) jobs.push_back(k);
        const int rows = (int(jobs.size()) - 1) / 3 + 1, h = 42 + rows * 12 + (rows - 1) * 6;
        int y = (308 - h) / 2;
        color(0x80000000u);
        fill(0, 0, 240, 320);
        window(0, y, 240, h);
        y += 10;
        if (it.f258 > 0 && it.f258 <= 24) if (const int ic = icon_of_kind[it.f258]; ic > 0 && ic < 27) icon(8, y + 2, 8 * (ic - 1), 8, 8, 8);
        color(white);
        text(it.name, 16, y, 9);
        text(m.sys(117), 136, y, 9);
        y += 22;
        for (std::size_t n = 0; n < jobs.size(); ++n) {
            const int k = jobs[n], t = it.f258;
            const auto& job = m.t_.jobs[std::size_t(k)];
            const bool no = t <= 0 || t > 23 || t == 15 || !(job.f246 & (1 << (t - 1))) || (it.f276 != 0 && !(it.f276 & (1 << k)));
            color(no ? grey : white);
            text(job.name, 8 + int(n) % 3 * 76, y + int(n) / 3 * 18, 9);
        }
    }
    std::string recipe_part(int kind, int id) const {                                   // method_143
        if (kind == 1) return m.t_.commands.at(std::size_t(id)).name;
        if (kind == 2) return m.t_.magic.at(std::size_t(id)).name;
        return {};
    }
    void spell_info(int id, int x, int y) {                                             // method_142
        if (id <= 0) return;
        const auto& s = m.t_.magic.at(std::size_t(id));
        color(white);
        text(s.name, x + 12, y + 6, 9);
        if (s.f150 > 0 && s.f150 <= 3) text(m.sys(136 + s.f150 - 1) + (lang::active() ? " LV" : "ＬＶ") + m.sys(230 + s.f151), x + 12, y + 22, 9);
        else if (s.f150 == 16)
            for (const auto& r : m.t_.sec6) if (r.f439 == id) {                         // a spell two members cast together
                const std::string a = recipe_part(r.f441[0], r.f441[1]), b = recipe_part(r.f441[2], r.f441[3]);
                text(a, x + 60 - int(font.measure(a)) / 2, y + 22, 9);
                text(m.sys(7), 120, y + 22, 10);
                text(b, x + 180 - int(font.measure(b)) / 2, y + 22, 9);
                break;
            }
        if (s.f153 == 1 || s.f153 == 2) { text(m.sys(s.f153 == 1 ? 139 : 140), x + 160, y + 6, 9); text(std::to_string(s.f154), x + 228, y + 6, 12); }
        lines(s.description, x + 12, y + 38, 9);
    }
    void figure(int k, int x, int y) {                                                  // method_148
        auto& p = m.f143[std::size_t(k)];
        p.x = x + 8; p.y = y + 12; p.prio = 8;
        picture(p);
    }

    // ---- the screens
    void run() {
        if (m.buffer_.width != 240) m.buffer_ = Image(240, 320, black);
        if (screen.width != 240 || screen.height != 320) screen = Image(240, 320, black);
        switch (m.f93) {
        case 0: main(0); break;
        case 1: jobs(); break;
        case 2: abilities(); break;
        case 3: items(); break;
        case 4: magic(); break;
        case 5: equipment(); break;
        case 6: status(m.at(m.f98), m.f143[std::size_t(m.f98)]); party_arrows(48, 0, 224, false); break;
        case 7: main(7); break;
        case 8: options(); break;
        case 9: main(9); break;
        case 11: help(); break;
        case 13: shop(); break;
        case 14: party(); break;
        case 15: name(); break;
        default: break;
        }
        g = &screen;
        if (m.dialog_.on || m.dialog_.keep) dialog();
    }
    void dialog() {                                                                     // method_1132
        const auto& d = m.dialog_;
        const int rows = int(split(d.text, 217).size());
        const int h = rows * 14 + 32 + (d.choice == 1 ? 44 : 0), top = (320 - h) / 2;
        if (d.dim) { color(0x80000000u); fill(0, 0, 240, 320); }
        window(6, top, 228, h);
        color(white);
        lines(d.text, 120, top + 16, 10, 217);
        const int sway = (m.frame & 8) ? 0 : 2;
        if (d.choice == 1) {
            const int y = top + h - 40;
            for (int k = 0; k < 2; ++k) {
                const auto label = m.sys(k + 1);
                color(d.cursor == k + 100 ? yellow : white);
                text(label.empty() ? (k ? "No" : "Yes") : label, 100, y + k * 14, 9);
            }
            color(white);
            cursor(82 - sway, y + (d.cursor - 100) * 14);
        } else icon(215, top + h - 12 - sway, 26, 49, 12, 7);
    }
    void main(int mode) {                                                               // method_136
        if (m.f136) {
            begin();
            color(white);
            L(67, 71);
            if (mode == 7) { color(white); R(87); color(orange); R(88); }
            else for (int k = 0; k < 10; ++k) { color(m.row_enabled(k + 1) ? white : grey); R(k + 77); }
            color(white);
            m.u_int_[0] = m.gil();
            L(62, 64);
            m.u_str_[0] = lang::tr(lang::place, m.field_.map_name());
            if (lang::active()) m.u_str_[0] = lang::wrap(m.u_str_[0], 14);
            R(61);
            m.f136 = false;
        }
        blit();
        if (mode == 0) cursor(P(77 + m.f97[0], 2) - 18, P(77 + m.f97[0], 3) - 2, m.f100 == 0 ? 255 : blink());
        color(white);
        m.u_int_[0] = int(m.play_seconds);
        R(66);
        for (int k = 0; k < 5; ++k)
            if (m.at(k)) main_panel(m.at(k), mode != 7 || m.f100 < 2 || (k != m.f97[1] && k != m.f97[2]) ? sprite(k) : nullptr, k * 63, m.f137);
        if (mode == 0) { if (m.f100 == 1) cursor(1, 31 + 63 * m.f98); return; }
        if (mode != 7) return;
        if (m.f100 == 0) { color(orange); R(89); }
        if (m.f100 >= 2) {                                                              // two members change places
            const int a = m.f97[1], b = m.f97[2], t = m.f102;
            const Member *wa = m.at(a), *wb = m.at(b);
            const int ka = m.f104[std::size_t(a)], kb = m.f104[std::size_t(b)];
            int ya = 31 + 63 * a, yb = 31 + 63 * b, xa = wa && wa->row ? 16 : 0, xb = wb && wb->row ? 16 : 0;
            if (m.f100 == 2) { xa = xa + 17 + (18 - xa) * t; xb = xb + 17 - (14 - xb) * t; }
            else if (m.f100 == 3) { const int n = std::max(m.f103, 1); xa = 35; ya += (b - a) * 63 * t / n; xb = 3; yb += (a - b) * 63 * t / n; }
            else { xa = 35 - (18 - xa) * t; xb = 3 + (14 - xb) * t; std::swap(ya, yb); }
            if (wa) figure(ka, xa, ya);
            if (wb) figure(kb, xb, yb);
        }
        if (m.f97[2] != -1) cursor(5, 31 + 63 * m.f97[2], blink());
        cursor(1, 31 + 63 * m.f97[1]);
    }
    void jobs() {                                                                       // case 1
        const Member& w = *m.at(m.f98);
        const auto& table = m.t_.jobs;
        const bool hero = (w.chara_flags & 1) != 0;
        if (m.f136) {
            begin();
            color(white);
            L(90, 94);
            member = &w;
            L(97, 99);
            R(104);
            if (m.mastered(w, w.job)) { color(yellow); R(109); } else { color(white); L(105, 108); }
            pic_[0] = sprite(m.f98);
            R(110);
            m.u_int_[0] = table.at(std::size_t(w.job)).f246;
            R(111);
            if (hero) { color(cyan); L(102, 103); color(white); } else color(grey);
            L(95, 96);
            if (m.f100 == 2 && m.f97[3] == 0) {
                const int pick = m.f122[std::size_t(m.f97[2])];
                color(white);
                m.u_str_[0] = table[std::size_t(w.job)].name; R(121);
                m.u_str_[1] = table[std::size_t(pick)].name; R(125);
                if (m.mastered(w, w.job)) { color(yellow); R(124); } else { color(white); L(122, 123); }
                if (m.mastered(w, pick)) { color(yellow); R(128); } else { color(white); m.u_int_[0] = pick; L(126, 127); }
                color(white);
                L(129, 135);
                for (int k = 0; k < 7; ++k) {
                    const int dy = P(k + 129, 3), was = m.f120[std::size_t(k)], now = m.f121[std::size_t(k)];
                    m.u_int_[0] = was; m.u_int_[1] = now;
                    color(white);
                    R(136, 0, dy);
                    const int d = was < now ? 0 : was > now ? 2 : 1;
                    color(d == 0 ? better : d == 2 ? worse : white);
                    R(d + 137, 0, dy);
                    R(140, 0, dy);
                }
            }
            m.f136 = false;
        }
        blit();
        cursor(P(95 + m.f97[1], 2) - 18, P(95 + m.f97[1], 3) - 2, m.f100 == 0 ? 255 : blink());
        member = &w;
        const int job = hero ? m.f122[std::size_t(m.f97[2])] : w.job;
        const auto& rec = table.at(std::size_t(job));
        const int lv = (rec.f255 & 1) ? w.job_level[std::size_t(job)] : 0;
        color(white);
        if (m.f100 == 0) { m.u_str_[0] = m.sys(106 + m.f97[1]); m.u_str_[1] = m.sys(108 + m.f97[1]); L(113, 114); }
        else {
            m.u_str_[0] = rec.name; m.u_str_[1] = rec.description;
            L(113, 114);
            m.u_int_[0] = job;
            if (m.mastered(w, job)) { color(yellow); R(119); } else L(115, 118);
            color(white);
            R(112);
            m.u_int_[0] = rec.f246;
            R(120);
        }
        if (m.f100 == 2) {
            if (rec.f255 & 1) L(143, 144);
            if (m.f97[3] == 0) { pic_[0] = &m.f143[19]; pic_[1] = &m.f143[std::size_t(5 + m.f97[2])]; L(141, 142); return; }
            const int top = m.g_.max_job_level;
            for (int k = 0; k < 8; ++k) {                                               // what each job level teaches
                const int i = m.f97[4] + k;
                if (top <= i || i >= 20) break;
                const int kind = rec.f252[std::size_t(i)], id = rec.f253[std::size_t(i)];
                std::string s = m.sys(111);
                if (m.f141 <= i) s = m.sys(104);
                else if (kind == 1) s = m.t_.abilities.at(std::size_t(id)).name;
                else if (kind == 2) s = m.t_.magic.at(std::size_t(id)).name;
                else if (kind == 3 && id == 1) s = m.sys(18);
                const int dy = k << 4;
                m.u_int_[0] = i + 1; m.u_str_[0] = s;
                color(lv < i ? grey : white);
                L(146, 147, 0, dy);
                R(148, 0, dy);
                if (lv <= i) { m.u_int_[0] = lv == i ? w.job_points[std::size_t(job)] : 0; m.u_int_[1] = rec.f251[std::size_t(i)]; L(149, 151, 0, dy); }
                else { color(yellow); R(152, 0, dy); }
            }
            if (m.f97[4] > 0) R(153);
            if (m.f97[4] < top - 8) R(154);
            return;
        }
        party_arrows(24, 0, 224, false);
        if (!hero) { color(white); R(145); return; }
        static const int rows[3][2] = {{52, 126}, {52, 170}, {32, 214}};
        for (int k = 0; k < m.f123; ++k) {
            const int row = k < 4 ? 0 : k < 8 ? 1 : 2, x = rows[row][0] + (k - row * 4) * 40, y = rows[row][1], j = m.f122[std::size_t(k)];
            figure(k + 5, x, y);
            bool crown = m.mastered(w, j);
            if (j == 1 && !crown) {                                                     // the first job counts when every other is mastered
                crown = true;
                for (int t = 2; t < int(table.size()); ++t) if ((w.side_mask & table[std::size_t(t)].f243) && !m.mastered(w, t)) { crown = false; break; }
            }
            if (crown) icon(x, y - 12, 56, 32, 16, 8);
            else if (!(table[std::size_t(j)].f255 & 1)) { color(white); text("--/--", x + 8, y - 14, 10); }
            else {
                const int level = w.job_level[std::size_t(j)], limit = w.job_cap[std::size_t(j)], xx = x + 5;
                color(level < limit ? white : grey);
                num(level, xx, y - 14);
                color(white);
                text("/", xx, y - 14, 9);
                color(limit < m.g_.max_job_level ? cyan : grey);
                num(limit, xx + 18, y - 14);
            }
            if (m.f100 == 1 && m.f97[2] == k) cursor(x - 18, y + 4);
        }
    }
    void abilities() {                                                                  // case 2
        const Member& w = *m.at(m.f98);
        if (m.f136) { begin(); color(white); L(155, 159); m.f136 = false; }
        blit();
        const int st = m.f100, yc = ability_windows(w, 0, 80, m.f97[2]);
        if (yc > 0 && st < 22) cursor(0, yc, st == 0 || st == 20 || st == 2 ? 255 : blink());
        if ((w.chara_flags & 1) || w.f231 > 0) {
            for (int k = 0; k < 10 && m.f113 + k < m.f125; ++k) {
                const int i = m.f113 + k, y = 89 + k * 16;
                color(white);
                if (i == 0) text(m.sys(113), 138, y, 9);
                else { const int id = m.f1004[std::size_t(i - 1)]; ability_row(id, 127, y, m.ability_used(id) ? grey : white); }
            }
            if (st == 1 || st == 21) cursor(120, 89 + ((m.f97[3] - m.f113) << 4));
            if (m.f113 > 0) R(160);
            if (m.f113 < m.f125 - 10) R(161);
        } else { color(white); lines(m.sys(44), 136, 152, 9); }
        side_panel(&w, sprite(m.f98), 24);
        if (!(m.f1048 & 3) && (st == 0 || st == 20)) party_arrows(24, 0, 224, false);
        color(white);
        if (st == 20 || st == 21) { text(m.sys(70 + m.f111), 12, 288, 17); return; }
        int id = 0;
        if (st == 0) id = m.f97[2] < w.f229 ? w.f230[std::size_t(m.f97[2])] : m.f97[2] - w.f229 < 6 ? w.f232[std::size_t(m.f97[2] - w.f229)] : 0;
        else if (st == 1 && m.f97[3] != 0) id = m.f1004[std::size_t(m.f97[3] - 1)];
        if (id <= 0) return;
        const auto& a = m.t_.abilities.at(std::size_t(id));
        if (!(a.f47 & 2)) { text(m.sys(114), 192, 302, 12); text(m.sys(230 + a.f36), 216, 302, 9); }
        lines(a.description, 12, 264, 9);
    }
    bool greyed(const mdata::Item& it) const {                                          // an item that does nothing here
        if (it.f266 & 8) return !m.row_enabled(10);
        const bool out = (it.f266 & 2) && m.field_.map_flag(2048);
        if (it.f266 & 1) {
            if (it.f260 == 0) return true;
            if (it.f260 == 14) return m.field_.exit_allowed() ? out : true;
            return out;
        }
        return it.f258 > 0 && it.f258 <= 23 && it.f258 != 15 ? out : true;
    }
    void items() {                                                                      // case 3
        const int st = m.f100;
        const bool listing = st <= 4 || st == 12 || st == 13;
        const int held = m.bag_at(m.f97[2]);
        if (m.f136) {
            begin();
            color(white);
            L(162, 163);
            L(168, 171);
            if (listing) L(164, 165);
            else if (st == 5 || st == 10) L(166, 167);
            else if (st == 6) {
                L(492, 494);
                const int h = P(90, 7);
                color(black); fill(0, 0, 240, h);
                R(90);
                color(white);
                text(m.text(349), P(97, 2), P(97, 3), 18);
                window(0, h, 240, P(492, 3) - h);
                color(white);
                for (int k = 0; k < m.f145[1]; ++k) { pic_[0] = &m.f143[std::size_t(k + 5)]; R(495, k * P(496, 2), 0); }
                if (const auto* it = m.item(held)) { m.u_str_[0] = it->name; R(172); m.u_str_[0] = it->description; R(174); }
            }
            m.f136 = false;
        }
        blit();
        color(white);
        if (listing) {
            for (int k = 0; k < 30; ++k) {
                const int i = (m.f107 << 1) + k, x = 4 + 116 * (k % 2), y = 40 + 15 * (k / 2);
                if (i >= 640) break;
                const int id = m.bag_at(i);
                if (const auto* it = id > 0 ? m.item(id) : nullptr) {
                    const bool off = greyed(*it);
                    if (it->f258 > 0 && it->f258 <= 24) if (const int ic = icon_of_kind[it->f258]; ic > 0 && ic < 27) icon(x, y + 2, 8 * (ic - 1), off ? 16 : 8, 8, 8);
                    color(off ? grey : white);
                    text(it->name, x + 7, y, 9);
                    num(m.count_of(id), x + 115, y);
                }
                if (st != 2 && st != 12) {
                    if (st == 1 && i == m.f97[3]) cursor(x - 2, y + 2, blink());
                    if (i == m.f97[2]) cursor(x - 4, y - 2);
                }
            }
            if (m.f109 > 30) {
                if (st == 0 || st == 1) party_arrows(24, 0, 224, true);
                if (m.f107 > 0) icon(116, 24, 64 + (beat() << 4), 0, 8, 6);
                if (m.f107 < m.f109 / 2 - 15) icon(116, 266, 72 + (beat() << 4), 0, 8, 6);
            }
        }
        if (st == 5 || st == 10) { const auto r = box(166); targets(r[0], r[1], m.f97[4], m.f108); }
        else if (st == 6) seed(held);
        color(white);
        if (st == 12) { m.u_str_[0] = m.text(61 + m.f110); R(174); }
        else if (st == 2) { m.u_str_[0] = m.text(128 + m.f106); R(174); }
        else if (st != 6) {
            if (const auto* it = held > 0 ? m.item(held) : nullptr) {
                if (st == 5 || st == 10) { m.u_str_[0] = it->name; m.u_int_[0] = m.count_of(held); L(172, 173); }
                m.u_str_[0] = it->description;
                R(174);
            }
        }
        if (st != 6) cursor(P(169 + m.f106, 2) - 16, P(169 + m.f106, 3) - 8, st != 2 && st != 12 ? blink() : 255);
        if (st == 4) if (const auto* it = held > 0 ? m.item(held) : nullptr) who_wears(*it);
    }
    void seed(int held) {                                                               // items, state 6: the levels' magic counts
        const auto& f = m.f145;
        const int each = m.item(held) ? m.item(held)->f275[0] : 0, row = m.f97[4], x2 = P(507, 2), h = P(507, 3);
        const auto pool = [&](int k) { return m.g_.memory_pool[std::size_t(k)]; };
        if (row < 5) {
            const int dy = row * h, d = (m.f95 & 8) ? 0 : 2;
            R(503, 0, dy);
            if (f[std::size_t(row + 2)] > 0) R(501, -d, dy);
            if (f[std::size_t(row + 2)] + each + pool(row) - 99 < each) R(502, d, dy);
        } else R(503, 0, P(500, 3) - P(503, 3));
        for (int k = 0; k < 5; ++k) {
            const int dy = k * h, add = f[std::size_t(k + 2)];
            color(add + each + pool(k) - 99 < each ? white : grey);
            m.u_str_[0] = m.text(k + 92); R(497, 0, dy);
            color(white);
            R(498, 0, dy);
            m.u_str_[0] = std::to_string(std::min(add, 99 - pool(k))); R(499, 0, dy);
        }
        for (int k = 0; k < 5; ++k) {
            const int dy = k * h, add = f[std::size_t(k + 2)];
            m.u_str_[0] = m.text(k + 92); R(497, x2, dy);
            m.u_str_[0] = std::to_string(pool(k)); R(504, 0, dy);
            if (add != 0) { R(506, 0, dy); color(green); m.u_str_[0] = std::to_string(std::min(add + pool(k), 99)); R(505, 0, dy); color(white); }
        }
        color(f[7] > 0 ? white : grey);
        R(500);
        color(white);
        m.u_int_[0] = m.count_of(held) - f[7];
        R(173);
    }
    void magic() {                                                                      // case 4
        const Member& w = *m.at(m.f98);
        const bool aim = m.f100 >= 2;
        if (m.f136) {
            static const bool plain[7] = {true, true, true, true, false, false, false};
            begin();
            color(white);
            for (int k = 0; k < 7; ++k) if ((k == 1 || k == 2 || k == 5 || k == 6) ? plain[k] != aim : plain[k]) R(k + 175);
            if (aim) { const auto r = box(180); color(white); text(w.name, r[0] + r[2] / 2, r[1] + 6, 10); }
            m.f136 = false;
        }
        blit();
        std::string title;
        if (!aim) {
            side_panel(&w, sprite(m.f98), 24);
            const auto r = box(177);
            window(r[0], r[1], r[2], r[3]);
            spells(r[1] + 14, r[1], r[3], m.f100 == 1);
        }
        const int command = m.f1023[std::size_t(std::clamp(m.f97[2], 0, int(m.f1023.size()) - 1))];
        if (m.f100 == 0) {
            title = m.sys(26);
            party_arrows(24, 0, 224, false);
            const auto r = box(179);
            window(r[0], r[1], r[2], r[3]);
            const int n = m.f1021;
            color(white);
            for (int k = 0; k < 10 && m.f113 + k < int(m.f1023.size()) && k < n; ++k) {
                const int id = m.f1023[std::size_t(m.f113 + k)];
                if (m.f1022[std::size_t(id)]) icon(15, 86 + (k << 4) + 2, 176, 24, 8, 9);
                text(m.t_.commands[std::size_t(id)].name, 24, 86 + (k << 4), 9);
            }
            if (n > 0) cursor(0, 84 + ((m.f97[2] - m.f113) << 4));
            const int x = r[0] + r[2] / 2 - 4;
            if (m.f113 > 0) icon(x, r[1], 64 + (beat() << 4), 0, 8, 6);
            if (m.f113 < n - 10) icon(x, r[1] + r[3] - 6, 72 + (beat() << 4), 0, 8, 6);
            color(white);
            lines(m.t_.commands[std::size_t(command)].description, 12, 254, 9);
        } else {
            title = m.t_.commands[std::size_t(command)].name;
            if (m.f100 == 1) party_arrows(24, 0, 224, false);
            const auto r = box(178);
            spell_info(m.f919[std::size_t(m.f916)], r[0], r[1]);
            if (aim) { const auto q = box(166); targets(q[0], q[1], m.f97[4], m.f105 == 1); }
        }
        const auto r = box(175);
        color(white);
        text(title, r[0] + r[2] / 2, r[1] + 6, 10);
    }
    void gear_rows(const Member& w, int label, int row, int dy) {                       // the five worn items
        for (int k = 0; k < 5; ++k) {
            color(m.prog_.slot_free(k, w.id) ? white : grey);
            m.u_str_[0] = m.sys(m.two_handed(k, w.id) ? 73 : k + 74);
            R(k + label);
            if (w.equip[std::size_t(k)] != 0) { m.u_int_[0] = w.equip[std::size_t(k)]; R(row, 0, dy * k); }
        }
        color(white);
    }
    void equipment() {                                                                  // case 5
        const Member& w = *m.at(m.f98);
        member = &w;
        if (m.f136) {
            begin();
            color(white);
            L(182, 187);
            pic_[0] = sprite(m.f98);
            L(188, 191);
            L(197, 209);
            if (w.f206 & 2) R(210); else if (w.f206 & 4) R(211);
            m.f136 = false;
        }
        blit();
        const int st = m.f100, step = P(193, 3) - P(192, 3);
        cursor(P(189 + m.f97[2], 2) - 16, P(189 + m.f97[2], 3) - 6, st == 0 ? 255 : blink());
        gear_rows(w, 192, 212, step);
        L(213, 222);
        std::string note;
        bool list = false, cur = false;
        const int message = sort_messages[m.f97[3] * 3 + std::clamp(m.f112, 0, 2)];
        if (st == 1 || st == 10) {
            cursor(P(212, 2) - 10, P(212, 3) + step * m.f97[3]);
            if (st == 1) { if (const int id = w.equip[std::size_t(m.f97[3])]) note = m.t_.items[std::size_t(id)].description; }
            else note = m.text(message);
            list = true;
        } else if (st == 2 || st == 11) {
            cursor(P(212, 2) - 10, P(212, 3) + step * m.f97[3], blink());
            if (m.shown(m.f97[4])) {
                const int dy = P(201, 3) - P(200, 3);
                for (int k = 0; k < 10; ++k) {
                    const std::size_t i = std::size_t(std::clamp(P(k + 213, 1), 0, 12));
                    const int d = m.f120[i] < m.f121[i] ? 0 : m.f120[i] > m.f121[i] ? 2 : 1;
                    color(white);
                    R(d + 223, 0, dy * k);
                    color(d == 0 ? better : d == 2 ? worse_gear : white);
                    m.u_int_[0] = m.f121[i];
                    R(226, 0, dy * k);
                }
            }
            if (st == 2) { if (const int id = m.f919[std::size_t(m.f97[4])]) note = m.t_.items[std::size_t(id)].description; }
            else note = m.text(message);
            list = cur = true;
        }
        if (list) equip_items(P(185, 2) + 19, P(185, 3) + 6, P(185, 3), P(185, 7), cur);
        if (!note.empty()) { color(white); m.u_str_[0] = note; R(227); }
        if (st != 2 && !(m.f1048 & 2)) party_arrows(24, 0, 224, false);
    }
    void status(const Member* w, mfx::Picture& p) {                                     // method_144
        member = w;
        pic_[0] = &p;
        if (m.f136 && w) {
            begin();
            color(white);
            L(228, 230);
            m.u_str_[0] = m.text(151 + m.f128);
            L(231, 233);
            pose(*w, p);
            R(234);
            const auto& job = m.t_.jobs.at(std::size_t(w->job));
            const int lv = w->job < 20 ? w->job_level[std::size_t(w->job)] : 0;       // guests' jobs have no levels
            if (m.f128 == 0) {
                for (int k = 235; k <= 284; ++k) {
                    color(white);
                    if (k == 238) { color(grey); m.u_int_[0] = m.g_.max_level; }
                    else if (k == 244) color(cyan);
                    else if (k == 246) {
                        R(246);
                        if (!(job.f255 & 1)) R(250);
                        else if (lv >= 20) { color(yellow); R(285); }
                        else { R(247); R(248); color(w->job_cap[std::size_t(w->job)] == m.g_.max_job_level ? grey : cyan); R(249); }
                        k = 250;
                        continue;
                    } else if (k == 253 || k == 254) {
                        if (!(job.f255 & 1) || lv <= 0) continue;
                        if (k == 254) { m.u_int_[0] = lv; m.u_str_[0] = m.text(91); }
                    } else if (k == 256) color(hp_colour(*w));
                    else if (k >= 264 && k <= 272 && k % 2 == 0) {
                        const std::size_t i = std::size_t((k - 264) / 2 + 2);
                        const int d = w->totals[i] - w->f211[i];
                        color(d > 0 ? green : d < 0 ? red : white);
                    } else if (k == 284) m.u_int_[0] = job.f246;
                    R(k);
                }
            } else {
                gear_rows(*w, 293, 298, P(294, 3) - P(293, 3));
                ability_windows(*w, 8, 136, -1);
                color(white);
                L(299, 301);
                for (int k = 0; k < w->f235 && k < 64; ++k) text(m.t_.commands.at(std::size_t(w->f236[std::size_t(k)])).name, 148, 166 + (k << 4), 9);
            }
            m.f136 = false;
        }
        blit();
        color(white);
        R(302);
        R(303);
    }
    void options() {                                                                    // method_145
        const auto at_row = [&](int k) { return P(308 + k, 3); };
        if (m.f136) {
            begin();
            color(white);
            L(304, 315);
            color(grey);
            L(317, 320, 0, at_row(0));
            L(321, 322, 0, at_row(1));
            for (int k = 2; k <= 3; ++k) { color(white); L(323, 324, 0, at_row(k)); color(grey); L(325, 330, 0, at_row(k)); }
            L(331, 332, 0, at_row(4));
            L(333, 334, 0, at_row(5));
            m.f136 = false;
        }
        blit();
        color(white);
        R(317 + m.volume, 0, at_row(0));
        R(321 + m.g_.f974, 0, at_row(1));
        R(325 + m.g_.battle_speed, 0, at_row(2));
        R(325 + m.g_.message_speed, 0, at_row(3));
        R(331 + m.g_.f977, 0, at_row(4));
        R(333 + m.g_.f978, 0, at_row(5));
        const int row = m.f97[2];
        cursor(P(308 + row, 2) - 16, at_row(row));
        color(white);
        m.u_str_[0] = m.text(161 + row);
        R(316);
    }
    void help() {                                                                       // method_107
        const auto frame = [&] { color(black); fill(0, 0, 240, 320); color(white); L(508, 509); };
        const auto& book = m.help_;
        const std::size_t topic = std::size_t(std::clamp(m.f146[2], 0, std::max(int(book.size()) - 1, 0)));
        if (m.f146[0] <= 1) {
            if (m.f136) {
                begin(); frame();
                R(510);
                for (std::size_t k = 0; k < book.size(); ++k) { m.u_str_[0] = book[k].empty() ? std::string() : book[k][0]; R(511, 0, int(k) * P(513, 3)); }
            }
            blit();
            R(512, 0, m.f146[2] * P(513, 3));
        } else if (m.f146[0] == 2 && !book.empty()) {
            const auto& t = book[topic];
            const int count = int(t.size()) - 1, pages = (count + 16) / 17, page = m.f146[3];
            if (m.f136) {
                begin(); frame();
                m.u_str_[0] = t.empty() ? std::string() : t[0];
                R(514);
                for (int k = 0; k < 17 && page * 17 + k < count; ++k) { m.u_str_[0] = t[std::size_t(page * 17 + k + 1)]; R(515, 0, k * P(516, 3)); }
                m.u_str_[0] = std::to_string(page + 1); m.u_str_[1] = std::to_string(pages);
                L(519, 521);
            }
            blit();
            if (pages > 1) L(517, 518);
        }
        m.f136 = false;
    }
    void shop() {                                                                       // method_117
        static const int titles[9] = {189, 190, 191, 196, 197, 197, 192, 193, 197};
        const int st = m.f100, stock = m.stock_;
        if (m.f136) {
            begin();
            color(white);
            L(388, 391);
            for (int k = 0; k < 4; ++k) text(m.sys(k + 200), 20 + k * 40, 54, 9);
            if (!m.f116) { color(grey); text(m.sys(201), 60, 54, 9); }
            const auto r = box(388);
            color(white);
            text(m.keeper_, r[0] + r[2] / 2, r[1] + 6, 10);
            if (m.buying()) { R(392); R(393); if (m.magic_shop_) R(397); else L(394, 395); }
            else if (m.selling()) { R(396); L(394, 395); }
            m.f136 = false;
        }
        blit();
        color(white);
        text(m.text(titles[std::clamp(st, 0, 8)]), 12, 30, 9);
        num(m.gil(), 228, 54);
        cursor(4 + 40 * m.f97[0], 54, st == 0 ? 255 : (m.f95 & 1) ? 64 : 192);
        const auto price_tag = [&] { color(white); num(m.f97[4], 150, 115); text(m.sys(203), 150, 115, 9); };
        const auto owned = [&] { if (m.f117) { color(white); text(m.sys(209), 12, 254, 9); num(m.f115, 114, 254); } };
        const auto in_bag = [&] { color(white); text(m.sys(204), 134, 254, 9); num(m.f97[3] >= 0 ? m.count_of(m.f97[3]) : 0, 222, 254); };
        const auto worth = [&] { color(white); text(m.sys(207), 134, 254, 9); num(m.sell_price(m.t_.items[std::size_t(m.f97[3])]), 202, 254); text(m.sys(203), 202, 254, 9); };
        const auto note = [&] {                                                         // method_120
            if (m.magic_shop_ && !m.selling()) { spell_info(m.goods_[std::size_t(m.f97[1])], P(397, 2), P(397, 3)); return; }
            const int id = m.buying() ? m.goods_[std::size_t(m.f97[1])] : m.f919[std::size_t(m.f97[1])];
            color(white);
            lines(m.t_.items[std::size_t(id)].description, 12, 296, 17);
        };
        const auto customers = [&] {                                                    // method_118
            static const int sway[4] = {0, 1, 2, 2};
            const int b = sway[m.f95 % 8 / 2];
            for (int k = 0; k < 5; ++k) {
                if (!m.at(k)) continue;
                const int y = 84 + (k << 5), mark = m.f114[std::size_t(k)];
                figure(m.f104[std::size_t(k)], 204, y);
                if (mark == 4) icon(195, y + 7, 176, 24, 8, 9);
                else if (mark == 2) icon(195, y + 3 - b, 96, 0, 8, 8);
                else if (mark == 1) icon(195, y + 9, 144, 0, 8, 8);
                else if (mark == 3) icon(195, y + 15 + b, 104, 0, 8, 8);
            }
        };
        const auto amount = [&] {                                                       // method_119
            const int x = (st == 7 || st == 8 ? 24 : 0) + 36;
            const auto& it = m.t_.items[std::size_t(m.f97[3])];
            if (const int ic = icon_of_kind[std::clamp(it.f258, 0, 25)]) icon(x - 10, 97, (ic - 1) << 3, 8, 8, 8);
            color(white);
            text(it.name, x, 95, 9);
            cursor(x - 28, 95);
            text(m.sys(208), x + 112, 95, 9);
            num(m.f97[2], x + 136, 95);
            price_tag();
            for (int k = 0; k < 2; ++k) text(m.sys(k + 205), 40, 160 + k * 14, 9);
        };
        if (st == 1) {
            customers();
            const int n = std::min(stock, 10);
            for (int k = 0; k < n; ++k) {
                const int id = m.goods_[std::size_t(m.f113 + k)], y = 82 + k * 16;
                std::string s; int price, ic;
                color(white);
                if (!m.magic_shop_) { const auto& it = m.t_.items[std::size_t(id)]; s = it.name; price = it.f259; ic = icon_of_kind[std::clamp(it.f258, 0, 25)]; }
                else {
                    const auto& sp = m.t_.magic[std::size_t(id)];
                    if (id < 256 && (m.g_.side_magic[std::size_t(m.g_.item_side)][std::size_t(id / 8)] >> (id % 8) & 1)) color(grey);
                    s = sp.name; price = sp.f152; ic = 24 + sp.f150 - 1;
                }
                text(s, 24, y, 9);
                if (ic != 0) icon(16, y + 2, (ic - 1) << 3, 8, 8, 8);
                num(price, 176, y);
                if (m.f97[1] == m.f113 + k) cursor(2, y);
            }
            if (n < stock) {
                const auto r = box(m.magic_shop_ ? 396 : 392);
                const int a = 64 + ((m.f95 / 8 & 1) << 4), x = r[0] + r[2] / 2 - 4;
                if (m.f113 > 0) icon(x, r[1], a, 0, 8, 6);
                if (m.f113 + (10 - stock) != 0) icon(x, r[1] + r[3] - 6, a + 8, 0, 8, 6);
            }
            note();
            if (!m.magic_shop_) { owned(); in_bag(); }
        } else if (st == 2 || st == 4) { customers(); amount(); note(); if (!m.magic_shop_) { owned(); in_bag(); } }
        else if (st == 3 || st == 5) {
            customers();
            const auto& sp = m.t_.magic[std::size_t(m.f97[3])];
            if (const int ic = 24 + sp.f150 - 1) icon(26, 97, (ic - 1) << 3, 8, 8, 8);
            color(white);
            text(sp.name, 36, 95, 9);
            cursor(8, 95);
            price_tag();
            note();
        } else if (st == 6) {
            const auto r = box(392);
            sell_items(r[1], r[3]);
            if (m.f915 > 20) party_arrows(P(398, 3), P(398, 2), P(399, 2), true);
            note(); owned(); worth();
        } else if (st == 7 || st == 8) { amount(); note(); owned(); worth(); }
        if (m.f118) if (const auto* it = m.item(m.f119)) who_wears(*it);
    }
    void party() {                                                                      // case 14, method_146
        const auto& f = m.f147;
        int count = 0;
        for (int k = 0; k < 5; ++k) count += m.at(k) != nullptr;
        if (f[0] == 1) {
            const int who = f[1] == 0 ? m.g_.member_at(f[3]) : m.f919[std::size_t(f[4])];
            if (who >= 0) status(&m.g_.members[std::size_t(who)], m.f143[std::size_t(who)]);
            if (f[1] == 0 ? count > 1 : m.f915 > 2) party_arrows(P(490, 3), P(490, 2), P(491, 2), true);
            m.f136 = false;
            return;
        }
        if (m.f136) {
            begin();
            color(white);
            L(453, 458);
            const auto show = [&](int who) { auto& w = m.g_.members[std::size_t(who)]; auto& p = m.f143[std::size_t(who)]; pose(w, p); pic_[0] = &p; member = &w; };
            if (const int who = f[1] == 0 ? m.g_.member_at(f[3]) : m.f919[std::size_t(f[4])]; who != -1) { show(who); raw_level = true; L(459, 473); raw_level = false; }
            m.u_str_[0] = m.text(f[2] > 1 ? 345 + m.g_.side : 344);
            R(474);
            for (int k = 0; k < 5; ++k) if (const int who = m.g_.member_at(k); who != -1) {
                show(who);
                color(m.g_.members[std::size_t(who)].ability_selection & 128 ? grey : white);
                L(477, 479, 0, k * P(480, 3));
            }
            color(white);
            for (int k = 0; k < 6 && k < m.f915; ++k) {
                if (m.f113 + k == 0) { color(count > 1 && m.g_.member_at(f[3]) != -1 ? white : grey); R(481); color(white); }
                else if (const int who = m.f919[std::size_t(m.f113 + k)]; who != -1) { show(who); L(482, 484, 0, k * P(485, 3)); }
            }
            m.f136 = false;
        }
        blit();
        if (f[2] > 1) party_arrows(P(475, 3), P(475, 2), P(476, 2), true);
        if (f[1] == 1) { if (m.f113 > 0) R(486); if (m.f915 - m.f113 > 6) R(487); }
        cursor(P(488, 2), P(488, 3) + f[3] * P(480, 3), f[1] == 1 ? blink() : 255);
        if (f[1] == 1) cursor(P(489, 2), P(489, 3) + (f[4] - m.f113) * P(485, 3) + (m.f919[std::size_t(f[4])] == -1 ? 6 : 0));
    }
    static std::string glyph(int cp) {
        std::string s;
        if (cp < 0x80) s += char(cp);
        else if (cp < 0x800) { s += char(0xC0 | cp >> 6); s += char(0x80 | (cp & 0x3F)); }
        else { s += char(0xE0 | cp >> 12); s += char(0x80 | (cp >> 6 & 0x3F)); s += char(0x80 | (cp & 0x3F)); }
        return s;
    }
    void name() {                                                                       // method_147
        // Incomplete chapters can lack section 15 as well as the JAR. Keep
        // the labels and their selection boxes on the same fallback grid.
        const bool layout = s16(0) >= 412 && m.layout_.size() >= 2 + 412 * 12;
        const int x0 = layout ? P(403, 2) : 0, y0 = layout ? P(403, 3) : 104;
        const auto key_x = [&](int i) { return x0 + (layout ? P(i, 2) : (i == 409 || i == 411 ? 192 : 132)); };
        const auto key_y = [&](int i) { return y0 + (layout ? P(i, 3) : (i == 407 ? 128 : i <= 409 ? 144 : 160)); };
        if (m.f136) {
            begin();
            color(white);
            if (layout) L(400, 403);
            else { window(4, 36, 232, 60); window(4, y0, 232, 188); }
            m.u_str_[0] = m.f135;
            if (layout) L(404, 405);
            for (int i = 407; i <= 411; ++i) {
                if ((i == 408 || i == 409) && !m.f130[8][5]) continue;
                if (!layout || m.sys(P(i, 1)).empty()) {
                    static const char* labels[] = {"Reset", "カナ", "かな", "Del", "OK"};
                    text(labels[i - 407], key_x(i), key_y(i), 9);
                } else R(i, x0, y0);
            }
            for (int r = 0; r < 10; ++r) for (int c = 0; c < 10; ++c)
                if (const int cp = m.f130[std::size_t(r)][std::size_t(c)]; cp > 0) text(glyph(cp), x0 + 20 + c * 20 + (c >= 5 ? 12 : 0), y0 + 16 + (r << 4), 9);
            m.f136 = false;
        }
        blit();
        const int key = m.f130[std::size_t(m.f97[4])][std::size_t(m.f97[3])];
        int x, y;
        if (key < 0) { const int k = 407 + std::abs(key + 1); x = key_x(k); y = key_y(k); }
        else { x = x0 + 20 + m.f97[3] * 20 + (m.f97[3] >= 5 ? 12 : 0); y = y0 + 16 + (m.f97[4] << 4); }
        // Outline the active key without hiding the glyph, even on a one-pixel display.
        const int right = std::min(239, x + (key < 0 ? (key == -1 ? 60 : key == -5 || key == -3 ? 26 : 40) : 13));
        color(yellow);
        line(x - 2, y - 2, right, y - 2);
        line(x - 2, y + 13, right, y + 13);
        line(x - 2, y - 2, x - 2, y + 13);
        line(right, y - 2, right, y + 13);
        color(white);
        cursor(x - 16, y - 2, 255, true);
        pic_[0] = &m.f143[0];
        if (layout) R(406);
        const int nx = layout ? P(406, 2) + 20 : 32, ny = layout ? P(406, 3) - 6 : 58;
        color(white);
        const int n = m.name_length_, pitch = n > 5 ? 7 : 12;
        for (int k = 0; k < n; ++k) { const auto& s = m.f129[std::size_t(k)]; if (s.empty()) text(n > 5 ? "_" : "＿", nx + k * pitch, ny + 2, 9); else text(s, nx + k * pitch, ny, 9); }
        const int ax = nx + std::min(m.f131, n - 1) * pitch + (n > 5 ? -1 : 2), a = 64 + ((m.f95 >> 3 & 1) << 4);
        icon(ax, ny - 9, a + 8, 0, 8, 6);
        icon(ax, ny + 16, a, 0, 8, 6);
    }
};

void Menu::draw(Image& screen, const field::PanelFont& font) {
    if (!f91_) return;
    MenuDraw{*this, font, screen}.run();
}
}  // namespace trainman::mmenu
