// trainman_story_probe Chapter.sp game.jar [--ticks N] [--quiet N] [--level N] [--gear] [--heal] [--sustain]
//                      [--order S] [--world FOLDER [--only CHAPTER:MAP]... [--pages CLEAR_SAVE]...] [--avoid MAP:EVENT]... [--teleport EVENT] [--from SAVE [--raise | --resume]] [--save-out FILE] [--seed S] [--map ID] [--skip-battles]
//                      [--carry-on] [--battle-limit N] [--flee-after N] [--trace]
// Plays the chapter natively from New Game with a simple explorer in place of a player, to find
// what stops it. The field runs its scripts; battles are fought by the battle port; name entries
// keep their defaults and shops are left at once.
//
// On the field the explorer walks to whatever event of the map it has tried least in the current
// state (the story's flags and variables, the party, the map's own flags): talk, bump, step in,
// stand in, confirm in, or "select on the spot" (leaving a vehicle). Aboard something that flies
// or sails, with nothing on its own layer in reach, it presses select beside what lies below, to
// land. It answers choices in turn. Now and then it takes any of the least tried instead of the
// first, since a fixed order can circle for ever; --order S gives another order.
//
// In battle it confirms Fight on every turn. An enemy that eight attacks in a row have not hurt
// is passed over for another target; with no such target left, or nothing hurt for --flee-after
// frames, or a battle of more than 8,000 frames, it holds the escape keys (and cancels an open
// target choice) for a while.
//
// It reports each new map, each battle and its end, and stops at the chapter's end, at an error
// of the field or the battle, at a dead end (nothing on the map can be reached), or when nothing
// new has happened for --quiet frames; it then prints where it stands, what it tried, the
// formations met, what the battle port skipped and which battles it fled.
//
// Diagnostic only: the output holds ids and numbers, no game text. Cheats, so that weak play does
// not hide a stop in the engine: --level raises every member's level first; --gear puts the best
// weapon and armour of the whole item table on each member before a battle; --heal restores the
// party after each battle; --sustain keeps living members at full HP during a battle; --carry-on
// takes a lost battle, or one not ended within --battle-limit frames, as won and lists it;
// --skip-battles takes every battle as won. --avoid keeps the explorer from one event.
// --teleport N: at a dead end with a return point set, start field use event N (the Teleport
// spell's, 3 in Chapter 1) as a player casting it would.
// --from SAVE (CHAPTER.sp:SLOT = a dump's save, or a file of --save-out) starts the chapter with
// that save, as the original carries a party over (class_20.method_1099; --raise takes the
// recommended level) and --with SAVE adds the second save that Dusk asks for; with --resume it continues from it instead (a save of the same chapter).
// --save-out FILE writes the chapter's clear save (a 4,450-byte slot image), so that chapters can
// be played one after another.
// Environment: TRAINMAN_STORY_STEPS=1|2 (with --trace: each step, each frame),
// TRAINMAN_STORY_TRACE_AT=tick and TRAINMAN_STORY_TRACE_N=frames (the script commands run),
// TRAINMAN_STORY_BATTLE_LOG=formation (each change of HP, state and phase),
// TRAINMAN_STORY_AROUND=1 (the cells around the player at the end).
#include "trainman/language.hpp"
#include "trainman/mobile_battle.hpp"
#include "trainman/mobile_menu.hpp"
#include "trainman/mobile_shelf.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace trainman;

namespace {
constexpr std::uint32_t dir_key[4] = {mfield::keys::up, mfield::keys::down, mfield::keys::left, mfield::keys::right};

struct Plan {
    int id = -1, kind = 0;
    std::vector<int> path;                  // directions to the standing cell
    int face = -1;                          // then: face this way (talk / bump), -1 = nothing
    bool confirm = false;                   // then: press select
    int waited = 0;
    int key = 0;                            // what is counted as tried: the event, or one cell of its region
};

struct Bot {
    std::map<std::pair<int, int>, int> numbers;                    // (map, first cell in reach) -> number of the part
    int world = 0;                                                 // added to the numbers of a visited chapter's maps, whose numbers are its own
    int here() const { return f.map_id() < 0 ? -1 : world + f.map_id(); }
    mfield::Field& f;
    std::map<std::tuple<int, std::uint64_t, int>, int> tried;      // (map, story, event) -> times
    std::map<std::pair<int, int>, int> tried_ever;                 // (map, event) -> times
    std::map<std::tuple<int, std::uint64_t, int>, int> answered;   // (map, story, options) -> next answer
    std::set<std::pair<int, int>> avoid;                           // (map, event): never tried (--avoid)
    std::map<std::pair<int, int>, long> refused;                   // (map, event) -> until which plan: the last try could not be walked (someone stood in the way)
    long plans = 0;
    Plan plan;
    bool have_plan = false;
    int stand_ticks = 0, last_x = -1, last_y = -1;
    int choice_goal = -1;
    bool want_leader = false;                                      // everything here was tried three times in this state
    int verbose = 0, rest = 0, alone = 0;
    std::uint64_t plan_state = 0;
    long order = 0;

    explicit Bot(mfield::Field& field) : f(field) {}
    std::uint64_t random_ = 0x2545F4914F6CDD1Dull;
    std::uint32_t next_random() { random_ ^= random_ << 13; random_ ^= random_ >> 7; random_ ^= random_ << 17; return std::uint32_t(random_ >> 24); }
    // Banks 1, 3 and 4 (variables 1 and 4), and with other chapters at hand those of all five pages, whichever is turned up.
    bool all_pages = false;
    template <class F> void each_page(F&& take) const {
        if (!all_pages) { take(f.state.flags[1], f.state.flags[3], f.state.flags[4], f.state.variables[1], f.state.variables[4]); return; }
        static const field::EventState::Page none;
        for (int k = 0; k < 5; ++k)
            if (k == f.state.page) take(f.state.flags[1], f.state.flags[3], f.state.flags[4], f.state.variables[1], f.state.variables[4]);
            else { const auto it = f.state.pages.find(k); const auto& p = it == f.state.pages.end() ? none : it->second; take(p.f1, p.f3, p.f4, p.v1, p.v4); }
    }
    template <class F> void each_flag(F&& take) const { each_page([&](const auto& a, const auto& b, const auto& c, const auto&, const auto&) { for (auto w : a) take(w); for (auto w : b) take(w); for (auto w : c) take(w); }); }
    template <class F> void each_variable(F&& take) const { each_page([&](const auto&, const auto&, const auto&, const auto& a, const auto& b) { for (auto v : a) take(v); for (auto v : b) take(v); }); }
    std::uint64_t story() const {                                  // the flags and variables that outlive a map
        std::uint64_t h = 1469598103934665603ull;
        const auto mix = [&](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
        std::size_t at = 0;
        each_flag([&](auto w) { mix(w & (at < still_flags.size() ? still_flags[at] : ~0u)); ++at; });
        at = 0;
        each_variable([&](auto v) { mix(at < var_changes.size() && var_changes[at] > 12 ? 0u : std::uint32_t(v)); ++at; });
        for (int k = 0; k < 5; ++k) mix(std::uint64_t(f.party.member_at(k) + 1));
        return h;
    }
    // What changes again and again (the flag of an open door, a counter of steps) is no progress: a flag is
    // left out of the story after eight changes, a variable after twelve.
    std::vector<std::uint32_t> last_flags, still_flags;
    std::vector<std::int32_t> last_vars;
    std::vector<int> var_changes;
    std::map<std::pair<std::size_t, int>, int> flag_changes;
    void observe() {
        std::vector<std::uint32_t> now;
        each_flag([&](auto w) { now.push_back(w); });
        std::vector<std::int32_t> vars;
        each_variable([&](auto v) { vars.push_back(v); });
        if (last_flags.empty()) { still_flags.assign(now.size(), ~0u); var_changes.assign(vars.size(), 0); }
        else {
            for (std::size_t i = 0; i < now.size(); ++i)
                if (const std::uint32_t d = now[i] ^ last_flags[i]) for (int b = 0; b < 32; ++b) if (d >> b & 1) {
                    const int times = ++flag_changes[{i, b}];
                    if (times > 8) still_flags[i] &= ~(1u << b);
                    if (verbose && times <= 8) { const std::size_t k = i % 33, bank = k < 16 ? 1 : k < 32 ? 3 : 4; std::cout << "  flag " << (all_pages ? std::to_string(i / 33) + "/" : "") << bank << ':' << (k - (bank == 1 ? 0 : bank == 3 ? 16 : 32)) * 32 + std::size_t(b) << " = " << (now[i] >> b & 1) << " on map " << here() << '\n'; }
                }
            for (std::size_t i = 0; i < vars.size(); ++i) if (vars[i] != last_vars[i]) ++var_changes[i];
        }
        last_flags = std::move(now); last_vars = std::move(vars);
    }
    // The world as far as it is known: what was in reach on each part of a map, and where each of it led. A part is
    // the map and the first cell of what can be walked to: two floors of a tower on one map are two parts.
    std::map<int, std::set<int>> known;                            // map -> events
    std::map<int, std::map<int, std::map<int, int>>> leads;        // map -> event -> next map -> times
    std::map<std::tuple<int, std::uint64_t, int>, int> done;       // (map, story, event) -> times
    int left_map = -1, left_by = -1;
    // The event here that begins the shortest known way to a map with something not yet tried in this story, or -1.
    std::map<std::pair<int, std::uint64_t>, int> sought;           // (part, story) -> steps taken towards it: what does not come nearer is given up
    int way_to_new(int map, std::uint64_t st, const std::set<int>& here) {
        const auto fresh = [&](int m) {
            if (const auto s = sought.find({m, st}); s != sought.end() && s->second > 30) return false;
            const auto it = known.find(m);
            if (it == known.end()) return true;
            return std::any_of(it->second.begin(), it->second.end(), [&](int e) { return !done.count({m, st, e}); });
        };
        std::map<int, int> first{{map, -1}};
        std::deque<int> q{map};
        while (!q.empty()) {
            const int m = q.front(); q.pop_front();
            const auto it = leads.find(m);
            if (it == leads.end()) continue;
            for (const auto& [event, to] : it->second) {
                if (m == map ? !here.count(event) : known.count(m) && !known.at(m).count(event)) continue;
                for (const auto& [next, times] : to) {
                    if (first.count(next)) continue;
                    first[next] = m == map ? event : first[m];
                    if (fresh(next)) { ++sought[{next, st}]; return first[next]; }
                    q.push_back(next);
                }
            }
        }
        return -1;
    }
    std::uint64_t local() const {                                  // the story plus the map's own flags (a puzzle's state)
        std::uint64_t h = story();
        for (auto w : f.state.flags[2]) h = (h ^ w) * 1099511628211ull;
        return h;
    }
    // Breadth-first over the cells (layer, x, y) the player can walk now; from[] holds the step
    // that reached a cell and prev[] the cell it came from. Cells of step-on regions are entered
    // only as the last step (they would start their event).
    static constexpr int layers = 4;
    std::vector<std::uint8_t> ways;                                // aboard a vehicle: where its filter event lets it go
    std::tuple<int, std::uint64_t, int> ways_of{-1, 0, -1};
    // What the ground must be like to leave a vehicle on it differs between vehicles: learnt from the
    // tries. (map, ground kind, open sides) -> landings refused, landings made.
    std::map<std::tuple<int, int, int>, std::pair<int, int>> grounds;
    std::tuple<int, int, int> tried_ground{-1, 0, 0};
    void reach(std::vector<int>& from, std::vector<int>& prev, std::vector<int>& dist) {
        const int layer = f.player().w[2];
        const bool aboard = f.state.flag(0, 14);                   // what the filter event itself asks first
        if (aboard && ways_of != std::make_tuple(here(), local(), layer)) { ways = f.filtered_ways(layer); ways_of = {here(), local(), layer}; }
        const auto [w, h] = f.size();
        const int n = w * h * layers;
        from.assign(std::size_t(n), -2); prev.assign(std::size_t(n), -1); dist.assign(std::size_t(n), -1);
        const auto& p = f.player().w;
        if (p[2] < 0 || p[2] >= layers || p[3] < 0 || p[4] < 0 || p[3] >= w || p[4] >= h) return;
        std::vector<char> trap(std::size_t(n), 0);
        for (const auto& s : f.spots())
            if ((s.kind == 6 || s.kind == 7) && s.layer >= 0 && s.layer < layers)
                for (int y = std::max(s.y, 0); y < s.y + s.h && y < h; ++y)
                    for (int x = std::max(s.x, 0); x < s.x + s.w && x < w; ++x) trap[std::size_t((s.layer * h + y) * w + x)] = 1;
        std::deque<int> q{(p[2] * h + p[4]) * w + p[3]};
        from[std::size_t(q.front())] = -1; dist[std::size_t(q.front())] = 0;
        while (!q.empty()) {
            const int c = q.front(); q.pop_front();
            const int x = c % w, y = c / w % h, L = c / (w * h);
            for (int d = 0; d < 4; ++d) {
                if (aboard && L == layer && !(ways[std::size_t(y * w + x)] >> d & 1)) continue;
                if (f.step_blocked(L, x, y, d) != 0) continue;
                const auto to = f.step_cell(L, x, y, d);
                if (to[0] < 0 || to[1] < 0 || to[0] >= w || to[1] >= h || to[2] < 0 || to[2] >= layers) continue;
                const int k = (to[2] * h + to[1]) * w + to[0];
                if (from[std::size_t(k)] != -2) continue;
                from[std::size_t(k)] = d; prev[std::size_t(k)] = c; dist[std::size_t(k)] = dist[std::size_t(c)] + 1;
                if (!trap[std::size_t(k)]) q.push_back(k);
            }
        }
    }
    std::vector<int> path_to(const std::vector<int>& from, const std::vector<int>& prev, int cell) const {
        std::vector<int> out;
        for (int c = cell; c >= 0 && from[std::size_t(c)] >= 0; c = prev[std::size_t(c)]) out.push_back(from[std::size_t(c)]);
        std::reverse(out.begin(), out.end());
        return out;
    }
    bool choose() {
        const auto [w, h] = f.size();
        if (w <= 0 || h <= 0) return false;
        std::vector<int> from, prev, dist;
        reach(from, prev, dist);
        const auto& p = f.player().w;
        const std::uint64_t st = local();
        const int map = here();
        if (std::get<0>(tried_ground) == map) { auto& g = grounds[tried_ground]; if (f.state.flag(0, 14)) ++g.first; else ++g.second; }
        tried_ground = {-1, 0, 0};
        struct Cand { int score, ever, d; Plan plan; bool refused = false; };
        std::vector<Cand> cands;
        for (const auto& s : f.spots()) {
            if (s.kind != 1 && s.kind != 2 && s.kind != 6 && s.kind != 7 && s.kind != 8) continue;
            if (s.layer < 0 || s.layer >= layers) continue;
            if (avoid.count({map, s.id})) continue;
            const auto inside = [&](int x, int y) { return x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + s.h; };
            int best = -1, best_d = 1 << 30, face = -1;
            std::vector<std::pair<int, int>> wide;
            int bounce = -1;
            if (s.kind == 1 || s.kind == 2) {                                 // stand beside it on its layer, facing it
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x) {
                        const int c = (s.layer * h + y) * w + x;
                        if (dist[std::size_t(c)] < 0 || dist[std::size_t(c)] >= best_d) continue;
                        for (int d = 0; d < 4; ++d) {
                            auto to = f.step_cell(s.layer, x, y, d);
                            if (s.kind == 1 && !inside(to[0], to[1]) && to[0] >= 0 && to[1] >= 0 && to[0] < w && to[1] < h && (f.cell_attribute(s.layer, to[0], to[1]) & 32))
                                to = f.step_cell(s.layer, to[0], to[1], d);   // across a counter
                            if (inside(to[0], to[1])) { best = c; best_d = dist[std::size_t(c)]; face = d; }
                        }
                    }
            } else {                                                          // a region: stand in it
                for (int y = std::max(s.y, 0); y < s.y + s.h && y < h; ++y)
                    for (int x = std::max(s.x, 0); x < s.x + s.w && x < w; ++x) {
                        const int c = (s.layer * h + y) * w + x, d = dist[std::size_t(c)];
                        if (d < 0 || d >= best_d) continue;
                        if (d == 0 && s.kind == 6) {                          // a step into it is needed: off it and back
                            for (int k = 0; k < 4 && best < 0; ++k)
                                if (f.step_blocked(s.layer, x, y, k) == 0) {
                                    const auto to = f.step_cell(s.layer, x, y, k);
                                    if (to[2] == s.layer && !inside(to[0], to[1]) && f.step_blocked(to[2], to[0], to[1], k ^ 1) == 0) { best = c; best_d = 2; bounce = k; }
                                }
                            continue;
                        }
                        best = c; best_d = d; bounce = -1;
                        if (s.kind == 6 && s.w * s.h > 3) wide.push_back({d, c});
                    }
                if (!wide.empty()) {                                          // a long doorway: another cell of it every time (what follows may depend on it)
                    const auto it = tried_ever.find({map, s.id});
                    const std::size_t k = it == tried_ever.end() ? 0 : std::size_t(it->second);
                    std::sort(wide.begin(), wide.end());
                    best = wide[k % wide.size()].second; best_d = wide[k % wide.size()].first;
                }
            }
            if (best < 0) continue;
            Plan pl;
            pl.id = s.id; pl.kind = s.kind; pl.path = path_to(from, prev, best); pl.face = face; pl.confirm = s.kind == 1 || s.kind == 8;
            if (bounce >= 0) pl.path = {bounce, bounce ^ 1};
            const auto it = tried.find({map, st, s.id});
            const auto ev = tried_ever.find({map, s.id});
            pl.key = s.id;
            cands.push_back({it == tried.end() ? 0 : it->second, ev == tried_ever.end() ? 0 : ev->second, best_d, pl});
            if (s.kind == 8)                                                  // some of these ask which way the player looks: at a wall the key only turns
                for (int d = 0; d < 4; ++d) {
                    if (f.step_blocked(s.layer, best % w, best / w % h, d) == 0) continue;
                    Plan look = pl;
                    look.face = d; look.key = -2000000 - 4 * s.id - d;
                    const auto i2 = tried.find({map, st, look.key});
                    const auto e2 = tried_ever.find({map, look.key});
                    cands.push_back({i2 == tried.end() ? 0 : i2->second, e2 == tried_ever.end() ? 0 : e2->second, best_d, look});
                }
            if (s.w * s.h == 1 || s.layer != p[2] || !inside(p[3], p[4])) continue;
            // Inside a long region (stairs, a floor that carries the player on): each next cell is a choice of its own.
            for (int y = std::max(s.y, 0); y < s.y + s.h && y < h; ++y)
                for (int x = std::max(s.x, 0); x < s.x + s.w && x < w; ++x) {
                    const int c = (s.layer * h + y) * w + x;
                    if (dist[std::size_t(c)] != 1) continue;
                    Plan one = pl;
                    one.path = path_to(from, prev, c); one.key = 1000000 * (s.id + 1) + int(c) * 4 + one.path.front();
                    const auto i1 = tried.find({map, st, one.key});
                    const auto e1 = tried_ever.find({map, one.key});
                    cands.push_back({i1 == tried.end() ? 0 : i1->second, e1 == tried_ever.end() ? 0 : e1->second, 1, one});
                }
        }
        for (const auto& s : f.spots()) {                                     // in a region whose script reads the keys (a slide, a rope): lean on each way that is shut
            if (s.kind != 7 || s.layer != p[2] || p[3] < s.x || p[3] >= s.x + s.w || p[4] < s.y || p[4] >= s.y + s.h || avoid.count({map, s.id})) continue;
            for (int d = 0; d < 4; ++d) {
                if (f.step_blocked(p[2], p[3], p[4], d) == 0) continue;
                Plan lean;
                lean.id = s.id; lean.kind = 2; lean.face = d; lean.key = -3000000 - 4 * ((p[2] * h + p[4]) * w + p[3]) - d;
                const auto i3 = tried.find({map, st, lean.key});
                const auto e3 = tried_ever.find({map, lean.key});
                cands.push_back({i3 == tried.end() ? 0 : i3->second, e3 == tried_ever.end() ? 0 : e3->second, 0, lean});
            }
        }
        const bool aboard = f.state.flag(0, 14);
        const bool adrift = std::all_of(cands.begin(), cands.end(), [](const Cand& c) { return c.plan.kind == 8; });   // nothing on the player's layer but the ship itself
        std::set<int> landing;
        for (const auto& s : f.spots()) {                                     // then (the player flies or sails): select beside what is on another layer, to land
            if (!adrift && !aboard) break;
            if (avoid.count({map, s.id})) continue;
            if (s.layer == p[2] || s.layer < 0 || (s.kind != 1 && s.kind != 2 && s.kind != 6 && s.kind != 7 && s.kind != 8)) continue;
            if (p[2] < 0 || p[2] >= layers) break;
            // Each cell near it is a choice of its own: the script may refuse to land on one and allow the
            // next. Ground on which landing has worked before comes first, ground never tried next.
            struct Near { int ring, d, c; };
            std::vector<Near> near;
            for (int y = std::max(s.y - 5, 0); y <= s.y + s.h + 4 && y < h; ++y)
                for (int x = std::max(s.x - 5, 0); x <= s.x + s.w + 4 && x < w; ++x) {
                    const int c = (p[2] * h + y) * w + x, d = dist[std::size_t(c)];
                    if (d < 0) continue;
                    const int ring = std::max({s.x - x, x - (s.x + s.w - 1), s.y - y, y - (s.y + s.h - 1), 0});
                    const auto g = grounds.find({map, f.cell_kind(s.layer, x, y), f.cell_ways(s.layer, x, y)});
                    const int hope = g == grounds.end() ? 1 : g->second.second > 0 ? 0 : 1 + std::min(g->second.first, 5);
                    if (hope > 3 && ring > 1) continue;
                    if (!landing.insert(c).second) continue;
                    near.push_back({ring + 8 * hope, d, c});
                }
            std::sort(near.begin(), near.end(), [](const Near& a, const Near& b) { return std::tie(a.ring, a.d, a.c) < std::tie(b.ring, b.d, b.c); });
            if (near.size() > 8) near.resize(8);
            for (const Near& n : near) {
                Plan pl;
                pl.id = -2 - s.id; pl.key = -1000 - n.c; pl.kind = 8; pl.path = path_to(from, prev, n.c); pl.confirm = true;
                const auto it = tried.find({map, st, pl.key});
                const auto ev = tried_ever.find({map, pl.key});
                cands.push_back({it == tried.end() ? 0 : it->second, ev == tried_ever.end() ? 0 : ev->second, n.d + 64 * n.ring, pl});
            }
        }
        {                                                                     // "press select where you stand" (leaving a vehicle, hidden things)
            Plan pl; pl.id = pl.key = -1; pl.kind = 8; pl.confirm = true;
            if (aboard) pl.key = -1000 - ((p[2] * h + p[4]) * w + p[3]);      // each place to land on is a choice of its own
            const auto it = tried.find({map, st, pl.key});
            const auto ev = tried_ever.find({map, pl.key});
            cands.push_back({(it == tried.end() ? 0 : it->second) + (aboard ? 0 : 1), ev == tried_ever.end() ? 0 : ev->second, 0, pl});
        }
        if (order)                                                            // another order among equals (--order)
            for (auto& c : cands) c.d = int((std::uint64_t(order) * 0x9E3779B97F4A7C15ull ^ std::uint64_t(map * 131 + c.plan.key + 7) * 0xC2B2AE3D27D4EB4Full) >> 40);
        ++plans;
        for (auto& c : cands) { const auto it = refused.find({map, c.plan.id}); c.refused = it != refused.end() && it->second > plans; }
        if (cands.size() > 1 && std::all_of(cands.begin(), cands.end(), [](const Cand& c) { return c.refused || c.plan.id == -1; })) {
            refused.clear();                                                  // everything was refused: select on the spot comes first
            for (auto& c : cands) { c.refused = false; if (c.plan.id == -1) c.score = -1; }
        }
        std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return std::tie(a.refused, a.score, a.ever, a.d) < std::tie(b.refused, b.score, b.ever, b.d); });
        plan = cands.front().plan;
        if (next_random() % 4 == 0) {                                         // now and then any of the least tried: a fixed order can circle for ever
            std::size_t n = 0;
            while (n < cands.size() && cands[n].score == cands.front().score && cands[n].refused == cands.front().refused) ++n;
            plan = cands[next_random() % n].plan;
        }
        std::set<int> here;
        for (const auto& c : cands) if (c.plan.id >= 0 && !c.refused) here.insert(c.plan.id);
        const int part = numbers.emplace(std::make_pair(map, int(std::find_if(dist.begin(), dist.end(), [](int d) { return d >= 0; }) - dist.begin())), int(numbers.size())).first->second;   // the part of the map that can be walked from here
        if (left_map >= 0 && left_by >= 0 && part != left_map) ++leads[left_map][left_by][part];
        known[part] = here;
        const std::uint64_t wide = story();
        if (cands.front().score >= 1 && std::all_of(here.begin(), here.end(), [&](int e) { return done.count({part, wide, e}) != 0; }) && next_random() % 8 != 0)
            if (const int e = way_to_new(part, wide, here); e >= 0)
                for (const auto& c : cands) if (c.plan.id == e) { plan = c.plan; break; }
        // A region with several ways to try (ice, a floor that carries the player) is done when each was tried once.
        const auto open_ways = std::count_if(cands.begin(), cands.end(), [&](const Cand& c) { return c.plan.id == plan.id && c.score == 0 && c.plan.key != plan.key; });
        if (plan.id >= 0 && open_ways == 0) ++done[{part, wide, plan.id}];
        left_map = part; left_by = plan.id;
        have_plan = true;
        if (verbose) {
            std::cout << "  plan on map " << map << " from " << p[3] << ',' << p[4] << " L" << p[2] << ": event " << plan.id << " kind " << plan.kind << " steps " << plan.path.size() << " face " << plan.face << " (of";
            for (const auto& c : cands) std::cout << ' ' << c.plan.id << ':' << c.score << '/' << c.d;
            std::cout << ")\n";
        }
        plan_state = st;
        if (cands.front().score >= 3 && next_random() % 8 == 0) want_leader = true;
        alone = cands.size() == 1 ? alone + 1 : 0;                            // only "select on the spot" is left
        ++tried[{map, st, plan.key}];
        ++tried_ever[{map, plan.key}];
        return true;
    }
    // Everything known about ways and grounds stays, what was tried how often goes.
    void start_anew() { ++order; tried.clear(); tried_ever.clear(); done.clear(); refused.clear(); have_plan = false; }
    // The keys of one free-play frame.
    mfield::Input free_frame() {
        mfield::Input in;
        const auto& p = f.player().w;
        if (p[30] != 1) { stand_ticks = 0; return in; }                       // walking
        if (rest > 0) { --rest; return in; }
        if (++stand_ticks > 24) {                                             // the step is not taken: the field refuses it
            if (have_plan) refused[{here(), plan.id}] = plans + 6;
            have_plan = false; stand_ticks = 0;
        }
        if (!have_plan && !choose()) return in;
        if (!plan.path.empty()) {
            const int d = plan.path.front();
            if (p[3] != last_x || p[4] != last_y) { last_x = p[3]; last_y = p[4]; }
            const int b = f.step_blocked(p[2], p[3], p[4], d);
            if (b == 1) {                                                     // the way changed
                if (verbose > 1) { const auto to = f.step_cell(p[2], p[3], p[4], d); std::cout << "    way changed: step " << d << " from " << p[3] << ',' << p[4] << " L" << p[2] << " to " << to[0] << ',' << to[1] << " attr " << f.cell_attribute(p[2], to[0], to[1]) << " here " << f.cell_attribute(p[2], p[3], p[4]) << " charas:"; for (const auto& sp : f.spots()) if (!sp.region) std::cout << ' ' << sp.id << '@' << sp.x << ',' << sp.y; std::cout << '\n'; }
                have_plan = false; return in;
            }
            if (b == 2) { if (++plan.waited > 30) have_plan = false; return in; }
            in.held = in.pressed = dir_key[d];
            if (verbose > 1) std::cout << "    step " << d << " from " << p[3] << ',' << p[4] << " left " << plan.path.size() << " stand " << stand_ticks << '\n';
            pending_step = d; step_from = {p[3], p[4]}; step_to = f.step_cell(p[2], p[3], p[4], d);
            return in;
        }
        if (plan.face >= 0 && (p[23] & 3) != plan.face && plan.waited < 6) { ++plan.waited; in.held = in.pressed = dir_key[plan.face]; return in; }
        if (plan.kind == 2) { if (plan.waited++ < 8) in.held = in.pressed = dir_key[plan.face]; else have_plan = false; return in; }
        if (plan.id < -1 && f.state.flag(0, 14)) tried_ground = {here(), f.cell_kind(0, p[3], p[4]), f.cell_ways(0, p[3], p[4])};
        if (plan.confirm) { in.held = in.pressed = mfield::keys::confirm; rest = 6; }   // the event starts a few frames later
        have_plan = false;
        return in;
    }
    int pending_step = -1;
    std::pair<int, int> step_from{-1, -1};
    std::array<int, 3> step_to{};
    void after_frame() {                                                      // a finished step leaves the path
        const auto& p = f.player().w;
        if (pending_step >= 0 && (p[3] != step_from.first || p[4] != step_from.second)) {
            if (p[3] != step_to[0] || p[4] != step_to[1]) {                   // an event moved the player, not the key: not tried
                if (verbose) std::cout << "    moved: from " << step_from.first << ',' << step_from.second << " step " << pending_step << " expected " << step_to[0] << ',' << step_to[1] << " at " << p[3] << ',' << p[4] << " L" << p[2] << '\n';
                if (have_plan) { --tried[{here(), plan_state, plan.key}]; --tried_ever[{here(), plan.key}]; }
                have_plan = false;
            }
            else if (have_plan && !plan.path.empty()) plan.path.erase(plan.path.begin());
            pending_step = -1; stand_ticks = 0;
        }
    }
};
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "usage: trainman_story_probe Chapter.sp game.jar [--ticks N] [--quiet N] [--level N] [--gear] [--heal] [--sustain] [--order S] [--avoid MAP:EVENT] [--teleport EVENT] [--from SAVE [--with SAVE] [--raise | --resume]] [--save-out FILE] [--seed S] [--map ID] [--skip-battles] [--carry-on] [--battle-limit N] [--flee-after N] [--trace]\n"; return 2; }
    long ticks = 60000000, quiet_limit = 6000000;
    int level = 0, start_map = 0;
    std::uint64_t seed = 1;
    bool heal = false, skip_battles = false, trace = false, carry_on = false, sustain = false;
    long order = 0, teleport = -1;
    std::string from, with;
    std::string save_out;
    doja::Bytes clear_save;
    std::string beside;
    std::vector<std::string> page_saves;
    std::set<std::pair<int, int>> only;                                       // --only: the only ways into other chapters that are open
    std::set<int> chapters_seen;
    std::set<std::pair<int, int>> closed;
    bool resume = false, raise_level = false, gear = false;
    std::set<std::pair<int, int>> avoid;
    long battle_limit = 40000, flee_after = 1500;
    long trace_at = std::getenv("TRAINMAN_STORY_TRACE_AT") ? std::atol(std::getenv("TRAINMAN_STORY_TRACE_AT")) : -1;
    const long trace_n = std::getenv("TRAINMAN_STORY_TRACE_N") ? std::atol(std::getenv("TRAINMAN_STORY_TRACE_N")) : 2;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        const auto value = [&] { return i + 1 < argc ? std::atol(argv[++i]) : 0L; };
        if (a == "--ticks") ticks = value(); else if (a == "--level") level = int(value()); else if (a == "--heal") heal = true;
        else if (a == "--seed") seed = std::uint64_t(value()); else if (a == "--map") start_map = int(value());
        else if (a == "--skip-battles") skip_battles = true; else if (a == "--trace") trace = true;
        else if (a == "--quiet") quiet_limit = value();
        else if (a == "--carry-on") carry_on = true; else if (a == "--battle-limit") battle_limit = value();
        else if (a == "--avoid" && i + 1 < argc) { const std::string v = argv[++i]; const auto c = v.find(':'); avoid.insert({std::atoi(v.c_str()), std::atoi(v.c_str() + (c == std::string::npos ? v.size() : c + 1))}); }
        else if (a == "--from" && i + 1 < argc) from = argv[++i]; else if (a == "--with" && i + 1 < argc) with = argv[++i]; else if (a == "--save-out" && i + 1 < argc) save_out = argv[++i]; else if (a == "--resume") resume = true; else if (a == "--raise") raise_level = true; else if (a == "--gear") gear = true;
        else if (a == "--world" && i + 1 < argc) beside = argv[++i]; else if (a == "--only" && i + 1 < argc) { const std::string v = argv[++i]; const auto c = v.find(':'); only.insert({std::atoi(v.c_str()), std::atoi(v.c_str() + (c == std::string::npos ? v.size() : c + 1))}); }
        else if (a == "--pages" && i + 1 < argc) page_saves.push_back(argv[++i]);
        else if (a == "--order") order = value(); else if (a == "--teleport") teleport = value();
        else if (a == "--sustain") sustain = true; else if (a == "--flee-after") flee_after = value();
        else { std::cerr << "unknown option " << a << '\n'; return 2; }
    }
    try {
        const std::shared_ptr<const mshelf::Cartridge> home = mshelf::open(std::filesystem::u8path(argv[1]));
        std::shared_ptr<const mshelf::Cartridge> now = home;                 // the chapter whose map is on the screen
        mshelf::Shelf shelf({std::filesystem::u8path(beside)});                // --world: the other chapters' files
        const auto& chapter = *home->chapter;
        std::vector<std::string> sys;
        for (const auto& m : doja::read_zip(doja::read_local_file(std::filesystem::u8path(argv[2]), 8 << 20)))
            if (m.name == "sysmes.dat" && m.valid) sys = doja::assets::system_messages(m.data);
        lang::from_environment(sys);
        std::optional<mfield::Field> field;
        const auto text = [&](int bank, int id) {
            mfield::Text t;
            const auto& names = now->names;
            if (bank == 0 && id >= 0 && std::size_t(id) < names.size()) { t.text = names[std::size_t(id)].first; t.speaker = names[std::size_t(id)].second; }
            else if (bank == 1 && id >= 0 && std::size_t(id) < sys.size()) t.text = sys[std::size_t(id)];
            return t;
        };
        const auto at_hand = [&](int id, int map) { return id == home->id() || ((only.empty() || map < 0 || only.count({id, map})) && !beside.empty() && shelf.find(id, map) != nullptr); };
        field.emplace(chapter, text, seed);
        mfield::Field& fld = *field;                                         // another chapter's field takes its place
        fld.at_hand = at_hand;
        std::vector<doja::Bytes> left_saves;                                 // --pages: clear saves whose flags the visited chapters show
        int visits = 0;
        fld.new_game();
        const mui::JarImages images{nullptr, nullptr, &sys};
        fld.set_images(images);
        const mdata::Tables probe_tables = fld.tables();                     // outlives a field that is left for another chapter
        mparty::Progression prog(probe_tables, fld.party);
        if (level > 0)
            for (auto& m : fld.party.members) {
                m.level = std::min(std::max(level - 1, 0), fld.party.max_level - 1);
                m.exp = prog.level_row(m.level, 3);
                prog.job_status(m, false);
                m.hp = m.totals[0]; m.mp = m.totals[1];
            }
        if (from.empty()) fld.request_map(start_map, -1, 0, 0, 0);
        else {                                                                // a save slot of a dump: SP_FILE:SLOT
            const auto read_save = [](const std::string& name) {
                const auto c = name.rfind(':');
                const bool raw = c == std::string::npos || c < 2 || name.size() - c > 2;   // a slot image of --save-out (a drive letter's colon is no slot)
                return raw ? doja::read_local_file(std::filesystem::u8path(name), msave::slot_size)
                           : msave::slot_image(doja::read_local_file(std::filesystem::u8path(name.substr(0, c)), 800064), std::atoi(name.c_str() + c + 1));
            };
            const auto image = read_save(from);
            if (image.empty()) { std::cerr << "no save in that slot\n"; return 1; }
            std::vector<doja::Bytes> images{image};
            if (!with.empty()) images.push_back(read_save(with));             // a chapter that asks for a save of each side (Dusk)
            const auto info = msave::preview(image);
            if (resume ? !fld.continue_slot(image) : !fld.start_from(images, raise_level)) { std::cerr << "slot refused\n"; return 1; }
            std::cout << (resume ? "continues from" : "starts from") << " a save of chapter " << info->chapter << ", cleared " << info->cleared
                      << (msave::can_inherit(fld.tables(), chapter.chapter_id(), *info) || resume ? "" : " (the original would refuse it)") << (raise_level ? ", recommended level" : "") << '\n';
        }
        for (const auto& name : page_saves) left_saves.push_back(doja::read_local_file(std::filesystem::u8path(name), msave::slot_size));
        mshelf::fill_pages(fld.state, left_saves, fld.tables(), home->id());
        Bot bot(fld);
        bot.all_pages = !beside.empty();
        bot.avoid = avoid; bot.order = order; bot.random_ += std::uint64_t(order) * 0x9E3779B97F4A7C15ull;
        bot.verbose = trace ? (std::getenv("TRAINMAN_STORY_STEPS") ? 1 + std::max(1, std::atoi(std::getenv("TRAINMAN_STORY_STEPS"))) : 1) : 0;
        std::unique_ptr<mbattle::Battle> battle;
        int last_map = -1, battles = 0, won = 0, names_given = 0, shops = 0, formation = 0;
        long quiet = 0, battle_ticks = 0;
        std::uint64_t last_story = 0;
        std::set<int> maps;
        std::set<std::uint64_t> stories;
        std::map<int, int> formations, lost, endless, fled, teleports;
        std::map<std::string, std::set<int>> unported;      // what the battle port skipped, by formation
        int last_enemy_hp = -1, unhurt = 0, flee_ticks = 0;
        bool fleeing = false, flee_failed = false;
        std::array<int, 13> aimed{}, hp_seen{};
        int turn = 0;
        std::set<std::string> ghosts;
        const auto cross = [&](std::shared_ptr<const mshelf::Cartridge> next) {   // on into another chapter's file
            const auto luggage = fld.leave();
            ghosts.insert(fld.ghosts.begin(), fld.ghosts.end());
            now = std::move(next);
            field.emplace(*now->chapter, text, seed + std::uint64_t(++visits));
            fld.at_hand = at_hand;
            fld.arrive(luggage);
            bot.world = now == home ? 0 : (now->id() + 1) * 100000;
            bot.have_plan = false;
            chapters_seen.insert(now->id());
        };
        std::string verdict = "ticks used up";
        std::uint32_t script_key = 0;
        int leaders = 0;                                                      // changes of the leader (the party's order in the menu)
        const auto restore = [&] {
            for (int k = 0; k < 5; ++k) if (auto* m = fld.party.at(k)) { m->condition = 0; m->hp = m->totals[0]; m->mp = m->totals[1]; }
        };
        std::map<int, int> geared;                                            // member -> the job its gear was chosen for
        const auto dress = [&] {                                              // --gear: the best of the game's items each job can wear
            for (int k = 0; k < 5; ++k) {
                auto* m = fld.party.at(k);
                if (!m || (geared.count(m->id) && geared[m->id] == m->job)) continue;
                geared[m->id] = m->job;
                for (int slot : {m->hand & 1, 2, 3, 4}) {
                    if (m->equip_lock & 1 << slot) continue;
                    if (slot < 2 && !(m->equip_lock & 3)) m->equip[0] = m->equip[1] = 0;
                    int best = m->equip[std::size_t(slot)], best_score = -1;
                    for (int id = 1; id < int(fld.tables().items.size()) && id < 640; ++id) {
                        const int kind = fld.tables().items[std::size_t(id)].f258;
                        if (kind < 1 || kind > 23 || kind == 15 || (slot < 2 && kind > 14)) continue;
                        m->equip[std::size_t(slot)] = 0;
                        prog.job_status(*m, false);
                        if (!prog.can_equip(id, slot, m->id, true)) continue;
                        m->equip[std::size_t(slot)] = id;
                        prog.job_status(*m, false);
                        const int score = slot < 2 ? m->totals[7] : m->totals[9] + m->totals[11];
                        if (score > best_score) { best_score = score; best = id; }
                    }
                    m->equip[std::size_t(slot)] = best;
                    prog.job_status(*m, false);
                }
                m->hp = std::min(m->hp, m->totals[0]);
            }
        };
        const auto show_party = [&] {                                         // member: level, job (level), HP, STR, ATK, DEF, equipment
            std::cout << "party:";
            for (int k = 0; k < 5; ++k)
                if (const auto* m = fld.party.at(k)) {
                    std::cout << " [" << m->id << " L" << m->level + 1 << " job " << m->job << ':' << (m->job < 20 ? m->job_level[std::size_t(m->job)] : 0) << " hp " << m->hp << '/' << m->totals[0]
                              << " str " << m->totals[2] << " atk " << m->totals[7] << " def " << m->totals[9] << " eq";
                    for (int e : m->equip) std::cout << ' ' << e;
                    std::cout << ']';
                }
            std::cout << " gil " << fld.party.gil[std::size_t(fld.party.side)] << '\n';
        };
        const auto show_battle = [&](long at) {
            std::cout << "  battle " << formation << " frame " << at << " state " << battle->state() << " phase " << battle->phase() << ':';
            for (const auto& a : battle->actors) if (a.f683) std::cout << " [" << a.f684 << " id " << a.f686 << " hp " << a.f694 << '/' << a.f693 << " st " << a.f721 << ']';
            if (!battle->unported().empty()) { std::cout << " unported:"; for (const auto& u : battle->unported()) std::cout << ' ' << u; }
            std::cout << '\n';
        };
        const int battle_log = std::getenv("TRAINMAN_STORY_BATTLE_LOG") ? std::atoi(std::getenv("TRAINMAN_STORY_BATTLE_LOG")) : -1;
        std::array<int, 13> seen_hp{};
        int seen_state = -1, seen_phase = -1;
        long t = 0;
        bool ended = false;
        for (; t < ticks; ++t) {
            if (battle) {
                ++battle_ticks;
                if (battle_ticks == 1 && battles == 1) show_party();            // as it enters its first battle
                if (trace && battle_ticks % 400 == 1) show_battle(battle_ticks);
                // Fight on every turn. An enemy that eight attacks in a row have not hurt (one
                // that weapons cannot hurt) is passed over for another target; with none left, or
                // when nothing has been hurt for a long while, the escape keys are held instead
                // (3 / 9, class_20.method_1057(520)) and an open target choice is cancelled.
                int enemy_hp = 0, fresh = 0;
                for (std::size_t k = 5; k < battle->actors.size(); ++k) {
                    const auto& a = battle->actors[k];
                    if (!a.f683) continue;
                    enemy_hp += a.f694;
                    if (a.f694 < hp_seen[k]) aimed[k] = 0;
                    hp_seen[k] = a.f694;
                    if (a.f694 > 0 && aimed[k] < 8) ++fresh;
                }
                if (enemy_hp != last_enemy_hp) { last_enemy_hp = enemy_hp; unhurt = 0; if (battle_ticks < 8000) fleeing = false; } else ++unhurt;
                if (battle->phase() != 2 || enemy_hp <= 0) fleeing = false;   // won, lost or already leaving
                else if (!fleeing && !flee_failed && (unhurt > flee_after || fresh == 0 || battle_ticks > 8000)) { fleeing = true; flee_ticks = 0; }
                if (fleeing && ++flee_ticks > 900) { fleeing = false; flee_failed = true; aimed.fill(0); }   // escape is not allowed here
                std::uint32_t press = 0;
                if (battle_ticks % 4 == 0) {
                    const auto* target = battle->f573 ? battle->f576 : nullptr;
                    if (fleeing) press = battle->f573 ? mfield::keys::soft2 : 0u;
                    else if (target && target->f687 == 1 && aimed[std::size_t(target->f684)] >= 8 && fresh > 0) press = dir_key[std::size_t(++turn % 4)];
                    else { press = mfield::keys::confirm; if (target && target->f687 == 1) ++aimed[std::size_t(target->f684)]; }
                }
                battle->update(press, fleeing ? 520u : 0u);
                if (sustain)                                                  // the party cannot fall (a tool's cheat)
                    for (std::size_t k = 0; k < 5; ++k) { auto& a = battle->actors[k]; if (a.f683 && a.f694 > 0) a.f694 = a.f693; }
                if (battle_log == formation) {                              // every change of HP, state and phase
                    std::string line;
                    for (std::size_t k = 0; k < battle->actors.size(); ++k) {
                        const auto& a = battle->actors[k];
                        if (a.f683 && a.f694 != seen_hp[k]) { line += " [" + std::to_string(k) + " hp " + std::to_string(seen_hp[k]) + "->" + std::to_string(a.f694) + "]"; seen_hp[k] = a.f694; }
                    }
                    if (battle->state() != seen_state) { line += " state " + std::to_string(battle->state()); seen_state = battle->state(); }
                    if (battle->phase() != seen_phase) { line += " phase " + std::to_string(battle->phase()); seen_phase = battle->phase(); }
                    if (!line.empty()) std::cout << "    frame " << battle_ticks << line << '\n';
                }
                for (const auto& u : battle->unported()) unported[u].insert(formation);
                if (!battle->error().empty()) { verdict = "battle error: " + battle->error() + " (formation " + std::to_string(formation) + ")"; break; }
                if (battle->finished()) {
                    if (battle->next_mode() == 1) {                           // the party fell
                        show_battle(battle_ticks);
                        if (!carry_on) { verdict = "game over in formation " + std::to_string(formation) + " on map " + std::to_string(bot.here()); break; }
                        std::cout << "tick " << t << " battle " << formation << " LOST on map " << bot.here() << " after " << battle_ticks << " frames; taken as won\n";
                        ++lost[formation];
                        battle.reset();
                        restore();
                        fld.skip_battle();
                        continue;
                    }
                    const int flags = battle->result_flags();
                    battle.reset();
                    if (!(flags & 1536)) ++won;
                    if (flags & 1024) ++fled[formation];
                    std::cout << "tick " << t << " battle " << formation << " ended flags " << flags << " after " << battle_ticks << " frames\n";
                    fld.finish_battle(flags);
                    if (heal) restore();
                } else if (battle->waiting_for_command()) {
                    verdict = "battle stopped on something unported (formation " + std::to_string(formation) + ")"; break;
                } else if (battle_ticks > battle_limit) {                    // Fight alone does not end it (an enemy only magic hurts, say)
                    show_battle(battle_ticks);
                    if (!carry_on) { verdict = "battle did not end (formation " + std::to_string(formation) + ")"; break; }
                    std::cout << "tick " << t << " battle " << formation << " NOT ENDED on map " << bot.here() << " after " << battle_ticks << " frames; taken as won\n";
                    ++endless[formation];
                    battle.reset();
                    restore();
                    fld.skip_battle();
                }
                continue;
            }
            if (const auto& ui = fld.ui_request()) {
                switch (ui->kind) {
                case mfield::Field::battle:
                    formation = ui->args[0]; ++battles; ++formations[formation];
                    if (skip_battles) { fld.skip_battle(); break; }
                    if (gear) dress();
                    battle = std::make_unique<mbattle::Battle>(*now->chapter, fld.tables(), fld.party, fld.rng(), images);
                    battle->begin(mbattle::Start{ui->args, fld.battle_fixed_party()});
                    battle_ticks = 0; last_enemy_hp = -1; unhurt = 0; fleeing = flee_failed = false; aimed.fill(0); hp_seen.fill(0);
                    break;
                case mfield::Field::name_input: ++names_given; fld.finish_name(ui->initial); break;
                case mfield::Field::shop: ++shops; fld.finish_ui(); break;
                case mfield::Field::chapter_save: {                         // the clear save the next chapter can start from
                    auto moment = fld.slot_state(int(t / 15));
                    moment.map = ui->resume.map; moment.layer = ui->resume.layer; moment.x = ui->resume.x; moment.y = ui->resume.y; moment.dir = ui->resume.dir;
                    clear_save = msave::save(fld.tables(), now->id(), fld.party, fld.state, moment);
                    fld.finish_ui(true);
                    break;
                }
                case mfield::Field::save: fld.finish_ui(true); break;
                case mfield::Field::chapter_end:
                    if (ui->args[0] >= 2 && now != home && ui->args[1] == home->id()) { cross(home); break; }   // the gate back into the chapter that is played
                    verdict = ui->args[0] >= 2 ? "the way to chapter " + std::to_string(ui->args[1]) : "the chapter's end"; ended = true;
                    if (ui->args[0] >= 2) clear_save = msave::save(fld.tables(), now->id(), fld.party, fld.state, fld.slot_state(int(t / 15)));
                    break;
                case mfield::Field::other_chapter: {
                    const int id = ui->args[0], map = ui->resume.map;
                    if (trace) std::cout << "  crossing " << now->id() << " -> " << id << ":" << map << " page " << fld.state.page << " home " << fld.state.home_page << " f1:200.. " << (fld.state.flags[1][6] >> 8 & 511) << std::endl;
                    if (const auto next = ui->args[1] ? nullptr : id == home->id() ? home : shelf.find(id, map)) {
                        cross(next);
                    } else {
                        closed.insert({id, map});
                        fld.stay();
                    }
                    break;
                }
                default: fld.finish_ui(); break;
                }
                if (ended) break;
                if (battle || !fld.loaded()) continue;
            }
            mfield::Input in;
            const int mode = fld.mode();
            if (mode == 131072 && fld.next_mode() == 131072 && fld.loaded()) {
                if (bot.want_leader && fld.menu_enabled() && fld.can_menu()) {    // some ways open only for one leader: another member goes first, as in the menu
                    const int now = fld.party.leader_slot();
                    for (int k = 1; k < 5; ++k) { const int other = (now + k) % 5; if (const auto* m = fld.party.at(other); m && !(m->condition & 192)) { fld.swap_members(now, other); ++leaders; break; } }
                    bot.have_plan = false;
                }
                bot.want_leader = false;
                in = bot.free_frame();
            }
            else if (mode != 131329 && fld.next_mode() == 131329) in = {};      // a choice opens in this frame: a key would take its first answer
            else if (mode == 131329) {                                         // a choice: the answers in turn
                const int n = std::max(fld.choice_count(), 1);
                if (bot.choice_goal < 0) { int& next = bot.answered[{bot.here(), n > 2 ? std::uint64_t(fld.choice_target()) : bot.local(), n}]; bot.choice_goal = next % n; ++next; if (trace) std::cout << "  choice " << bot.choice_goal << " of " << n << " on map " << bot.here() << std::endl; }   // a list of places goes on where it stopped, whatever happened since
                if (t % 2 == 0) in.held = in.pressed = in.repeat = fld.choice_cursor() == bot.choice_goal ? mfield::keys::confirm : mfield::keys::down;
            } else if (const std::uint32_t asked = fld.awaited_keys(); asked && mode == 131328) {   // a script reads the keys itself (a game, a lever): any of them, a few frames each
                static constexpr std::uint32_t some[5] = {dir_key[0], dir_key[1], dir_key[2], dir_key[3], mfield::keys::confirm};
                if (t % 6 == 0) for (int tries = 0; tries < 20; ++tries) { script_key = some[bot.next_random() % 5]; if (script_key & asked) break; }
                in.held = in.pressed = t % 6 < 3 ? script_key & asked : 0;
            } else if (mode == 131330) { if (t % 2 == 0) in.held = in.pressed = mfield::keys::soft2; }   // an item is asked for: none
            else if (t % 2 == 0 && (mode & ~0xFFFF) != 0x30000 && fld.next_mode() != 131072)
                in.held = in.pressed = mfield::keys::confirm;                  // messages (never into the first free frame: that would talk again)
            if (mode != 131329) bot.choice_goal = -1;
            if (trace_at >= 0 && t >= trace_at && t < trace_at + trace_n) {
                fld.tracing = true; fld.trace.clear();
                const bool ok = fld.update(in);
                std::cout << "trace tick " << t << " keys " << in.held << " at " << fld.player().w[3] << ',' << fld.player().w[4] << " L" << fld.player().w[2] << ':';
                for (const auto& line : fld.trace) std::cout << ' ' << line;
                std::cout << " | flags0 " << fld.state.flags[0][0] << " tmp " << fld.state.variable(2, 0) << ' ' << fld.state.variable(2, 1) << ' ' << fld.state.variable(2, 2) << ' ' << fld.state.variable(2, 3) << '\n';
                fld.tracing = false;
                if (!ok) { verdict = "field error: " + fld.error(); break; }
            } else
            if (!fld.update(in)) { verdict = "field error: " + fld.error() + " (map " + std::to_string(bot.here()) + ")"; break; }
            if (bot.verbose > 2) std::cout << "      t " << t << " keys " << in.held << " mode " << mode << " -> at " << fld.player().w[3] << ',' << fld.player().w[4] << " w30 " << fld.player().w[30] << " dir " << fld.player().w[23] << " pend " << bot.pending_step << '\n';
            bot.after_frame();
            bot.observe();
            if (bot.here() != last_map) {
                last_map = bot.here();
                if (maps.insert(last_map).second) quiet = 0;                // a map never seen before
                bot.have_plan = false;
                if (trace || quiet == 0) std::cout << "tick " << t << " map " << last_map << " at " << fld.player().w[3] << ',' << fld.player().w[4] << " (" << maps.size() << " maps seen)\n";
            }
            if (const std::uint64_t s = bot.story(); s != last_story) {
                last_story = s; bot.refused.clear();
                if (stories.insert(s).second) { quiet = 0; if (trace) std::cout << "tick " << t << " story state " << stories.size() << " on map " << bot.here() << '\n'; }
            }
            if (bot.alone > 40 && teleport >= 0 && fld.dungeon()[0] > 0 && fld.exit_allowed() && mode == 131072 && fld.next_mode() == 131072 && teleports[bot.here()] < 20) {
                ++teleports[bot.here()];                                    // as a player casting Teleport would: the spell's field event
                if (trace) std::cout << "tick " << t << " dead end on map " << bot.here() << " at " << fld.player().w[3] << ',' << fld.player().w[4] << ": Teleport\n";
                fld.use_event(int(teleport));
                bot.alone = 0; bot.have_plan = false;
            }
            if (bot.alone > 3000) { verdict = "dead end: nothing can be reached on map " + std::to_string(bot.here()) + " from " + std::to_string(fld.player().w[3]) + "," + std::to_string(fld.player().w[4]); break; }
            if (quiet && quiet % 1500000 == 0) {                              // it circles: forget the counts and go on in another order
                bot.start_anew();
                if (trace) std::cout << "tick " << t << " another order (" << bot.order << ")\n";
            }
            if (++quiet > quiet_limit) { verdict = "nothing new for " + std::to_string(quiet_limit) + " frames on map " + std::to_string(bot.here()); break; }
        }
        if (const auto p = msave::preview(clear_save)) {
            std::cout << "clear save: chapters played " << p->played << " cleared " << p->cleared << (p->is_clear() ? " (this one too)" : " (NOT this one)") << '\n';
            if (!save_out.empty()) std::ofstream(std::filesystem::u8path(save_out), std::ios::binary).write(reinterpret_cast<const char*>(clear_save.data()), std::streamsize(clear_save.size()));
        }
        std::cout << "story states " << stories.size() << "\n";
        std::cout << "stopped at tick " << t << ": " << verdict << "\nmap " << bot.here() << " player " << fld.player().w[3] << ',' << fld.player().w[4]
                  << " mode " << fld.mode() << "; maps seen " << maps.size() << "; battles " << battles << " (won " << won << "); names " << names_given
                  << "; shops " << shops << "; leaders changed " << leaders;
        std::cout << '\n';
        show_party();
        std::cout << "return point (op 0x5e, class_20.field_1011): " << fld.dungeon()[0] << ' ' << fld.dungeon()[1] << ' ' << fld.dungeon()[2] << ' ' << fld.dungeon()[3];
        std::cout << "\ntried on this map (event: times):";
        for (const auto& [key, n] : bot.tried_ever) if (key.first == bot.here()) std::cout << ' ' << key.second << ':' << n;
        {
            std::vector<int> from, prev, dist;
            bot.reach(from, prev, dist);
            std::cout << "\nlayer " << fld.player().w[2] << " facing " << (fld.player().w[23] & 3) << " state " << fld.player().w[30] << "; cells in reach " << std::count_if(dist.begin(), dist.end(), [](int d) { return d >= 0; })
                      << "; steps open here:";
            for (int d = 0; d < 4; ++d) std::cout << ' ' << fld.step_blocked(fld.player().w[2], fld.player().w[3], fld.player().w[4], d);
            if (std::getenv("TRAINMAN_STORY_AROUND")) {                       // the cells around the player: + reached, else the attribute's low bits
                const auto [w, h] = fld.size();
                const int px = fld.player().w[3], py = fld.player().w[4];
                for (int L = 0; L < 2; ++L) {
                    std::cout << "\nlayer " << L << " around " << px << ',' << py << ':';
                    for (int y = std::max(py - 9, 0); y <= py + 9 && y < h; ++y) {
                        std::cout << "\n  ";
                        for (int x = std::max(px - 14, 0); x <= px + 14 && x < w; ++x) {
                            const int a = fld.cell_attribute(L, x, y);
                            const bool reached = dist[std::size_t((L * h + y) * w + x)] >= 0;
                            std::cout << (x == px && y == py && L == fld.player().w[2] ? '@' : reached ? '+' : "0123456789abcdef"[a & 15]);
                        }
                        std::cout << "   ";                                   // and each chip's open sides
                        for (int x = std::max(px - 14, 0); x <= px + 14 && x < w; ++x) std::cout << "0123456789abcdef"[fld.cell_ways(L, x, y) & 15];
                    }
                }
            }
        }
        std::cout << "\nstory of this chapter, variables of bank 1:";
        for (int k = 0; k < 80; ++k) if (const auto v = fld.state.variable(1, k)) std::cout << ' ' << k << '=' << v;
        std::cout << "; flags of bank 1:";
        for (int k = 0; k < 512; ++k) if (fld.state.flag(1, k)) std::cout << ' ' << k;
        std::cout << "\nspots now (id/kind@x,y size layer):";
        for (const auto& s : fld.spots()) std::cout << ' ' << s.id << "/k" << s.kind << '@' << s.x << ',' << s.y << ' ' << s.w << 'x' << s.h << " L" << s.layer;
        std::cout << "\nformations:";
        for (const auto& [id, n] : formations) std::cout << ' ' << id << 'x' << n;
        std::cout << "\nbattle port skipped:";
        for (const auto& [what, where] : unported) { std::cout << " [" << what << ':'; for (int id : where) std::cout << ' ' << id; std::cout << ']'; }
        ghosts.insert(fld.ghosts.begin(), fld.ghosts.end());
        if (!ghosts.empty()) { std::cout << "\nfigures that scripts named and the map lacks:"; for (const auto& g : ghosts) std::cout << ' ' << g << ';'; }
        if (visits) {
            std::cout << "\nother chapters opened: " << visits << " times (";
            for (const int id : chapters_seen) std::cout << ' ' << id;
            std::cout << " )";
        }
        if (!closed.empty()) { std::cout << "\nways that stayed closed (chapter:map):"; for (const auto& [id, map] : closed) std::cout << ' ' << id << ':' << map; }
        std::cout << "\nleft by Teleport (map x times):";
        for (const auto& [id, n] : teleports) std::cout << ' ' << id << 'x' << n;
        std::cout << "\nfled from:";
        for (const auto& [id, n] : fled) std::cout << ' ' << id << 'x' << n;
        std::cout << "\nlost (taken as won):";
        for (const auto& [id, n] : lost) std::cout << ' ' << id << 'x' << n;
        std::cout << "\nnot ended (taken as won):";
        for (const auto& [id, n] : endless) std::cout << ' ' << id << 'x' << n;
        std::cout << '\n';
        return ended ? 0 : 1;
    } catch (const std::exception& e) { std::cout << "error " << e.what() << '\n'; return 1; }
}
