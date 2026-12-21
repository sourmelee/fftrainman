// Replays FFOracle's Mobile battle vectors (synthetic actors, outputs from the original jar) on
// the native resolution routines: return value, exception parity, RNG draws, target count and
// every actor field. Fixture: tests/fixtures/mobile_battle_vectors.txt (see its header).
#include "trainman/mobile_battle_math.hpp"
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>

using namespace trainman;
using mbattle::Actor;

namespace {
int failures = 0;
void need(bool ok, const std::string& what) {
    if (!ok) { ++failures; if (failures <= 20) std::cerr << "FAIL: " << what << '\n'; }
}

struct Vector {
    std::string kind;
    std::int64_t seed = 0;
    int flags = 0, selected = 0, a0 = 0, a1 = 0, a2 = 0;
    std::array<int, 17> side{}, side2{};
    std::vector<std::string> order;
    std::map<std::string, std::vector<std::string>> actor_lines;
    std::string ret, error, draws, n_targets;
    std::vector<std::vector<std::string>> changed;
};

std::vector<std::string> split(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> out;
    for (std::string w; in >> w;) out.push_back(w);
    return out;
}

// Sets (or compares) one field given by decompile number from tokens starting at `at`.
template <class Fn> bool with_array(Actor& a, int n, Fn fn) {
    switch (n) {
    case 709: fn(a.f709.data(), a.f709.size()); return true;
    case 710: fn(a.f710.data(), a.f710.size()); return true;
    case 735: fn(a.f735.data(), a.f735.size()); return true;
    case 746: fn(a.f746.data(), a.f746.size()); return true;
    case 747: fn(a.f747.data(), a.f747.size()); return true;
    case 761: fn(a.f761.data(), a.f761.size()); return true;
    case 763: fn(a.f763.data(), a.f763.size()); return true;
    case 764: fn(a.f764.data(), a.f764.size()); return true;
    case 767: fn(a.f767.data(), a.f767.size()); return true;
    case 775: fn(a.f775.data(), a.f775.size()); return true;
    case 776: fn(a.f776.data(), a.f776.size()); return true;
    case 783: fn(a.f783.data(), a.f783.size()); return true;
    case 784: fn(a.f784.data(), a.f784.size()); return true;
    default: return false;
    }
}

void run(const Vector& v, int index) {
    const std::string tag = "vector " + std::to_string(index) + " (" + v.kind + ")";
    std::map<std::string, std::unique_ptr<Actor>> actors;
    std::map<std::string, std::unique_ptr<mparty::MemberStatus>> members;
    std::map<std::string, std::string> refs;
    for (const auto& h : v.order) actors[h] = std::make_unique<Actor>();
    for (const auto& h : v.order) {
        Actor& a = *actors[h];
        for (const auto& line : v.actor_lines.at(h)) {
            const auto w = split(line);
            if (w[0] == "k") {
                const int n = std::stoi(w[1]), val = std::stoi(w[2]);
                if (int* p = mbattle::actor_int(a, n)) *p = val;
                else if (bool* b = mbattle::actor_bool(a, n)) *b = val != 0;
                else need(false, tag + ": unknown scalar field " + w[1]);
            } else if (w[0] == "a") {
                const int n = std::stoi(w[1]);
                const std::size_t len = std::stoul(w[2]);
                const bool ok = with_array(a, n, [&](int* p, std::size_t size) {
                    need(size == len, tag + ": array length " + w[1]);
                    for (std::size_t i = 0; i < len && i < size; ++i) p[i] = std::stoi(w[3 + i]);
                });
                if (!ok) {
                    if (n == 762 || n == 765) continue;      // boolean arrays: not read by these routines
                    need(false, tag + ": unknown array field " + w[1]);
                }
            } else if (w[0] == "m") {
                auto m = std::make_unique<mparty::MemberStatus>();
                const std::size_t len = std::stoul(w[1]);
                for (std::size_t i = 0; i < len && i < m->mods.size(); ++i) m->mods[i] = std::stoi(w[2 + i]);
                a.f685 = m.get();
                members[h] = std::move(m);
            } else if (w[0] == "r") {
                if (w[2] != "-") a.f789 = actors.at(w[2]).get();
            }
        }
    }
    doja::MobileRandom rng(v.seed);
    mbattle::Math bt(nullptr, &rng);
    bt.side = v.side;
    bt.side2 = v.side2;
    bt.flags = v.flags;
    for (int i = 0; i < v.selected; ++i) {
        bt.selected.push_back(actors.at("T" + std::to_string(i)).get());
        const auto c = actors.find("C" + std::to_string(i));
        bt.cover[std::size_t(i)] = c == actors.end() ? nullptr : c->second.get();
    }
    std::string ret = "-";
    bool error = false;
    try {
        if (v.kind == "phys") ret = std::to_string(bt.phys_damage(*actors.at("A"), *actors.at("T0"), v.a0));
        else if (v.kind == "normal") bt.normal_attack(*actors.at("A"), v.a0 != 0);
        else bt.spell_attack(*actors.at("A"), v.a0 != 0, v.a1 != 0, v.a2);
    } catch (const mbattle::JavaException&) {
        error = true;
    }
    need(error == (v.error == "1"), tag + ": exception parity");
    need(std::to_string(rng.draws()) == v.draws, tag + ": RNG draws " + std::to_string(rng.draws()) + " vs " + v.draws);
    if (v.error == "1") return;
    need(ret == v.ret, tag + ": return " + ret + " vs " + v.ret);
    const std::string nt = v.kind == "phys" ? "-" : std::to_string(bt.targets.size());
    need(nt == v.n_targets, tag + ": target count");
    // Expected state: the inputs with the jar's changes applied.
    std::map<std::string, std::unique_ptr<Actor>> expect;
    for (const auto& h : v.order) expect[h] = std::make_unique<Actor>(*actors[h]);   // copied, then reset below
    for (const auto& h : v.order) {
        Actor& e = *expect[h];
        e = Actor();
        for (const auto& line : v.actor_lines.at(h)) {
            const auto w = split(line);
            if (w[0] == "k") {
                const int n = std::stoi(w[1]), val = std::stoi(w[2]);
                if (int* p = mbattle::actor_int(e, n)) *p = val;
                else if (bool* b = mbattle::actor_bool(e, n)) *b = val != 0;
            } else if (w[0] == "a") {
                with_array(e, std::stoi(w[1]), [&](int* p, std::size_t size) {
                    for (std::size_t i = 0; i < size; ++i) p[i] = std::stoi(w[3 + i]);
                });
            }
        }
        refs[h] = "-";
        for (const auto& line : v.actor_lines.at(h)) { const auto w = split(line); if (w[0] == "r") refs[h] = w[2]; }
    }
    for (const auto& c : v.changed) {
        Actor& e = *expect.at(c[1]);
        const int n = std::stoi(c[3]);
        if (c[2] == "k") {
            if (int* p = mbattle::actor_int(e, n)) *p = std::stoi(c[4]);
            else if (bool* b = mbattle::actor_bool(e, n)) *b = c[4] != "0";
        } else if (c[2] == "a") {
            with_array(e, n, [&](int* p, std::size_t size) { for (std::size_t i = 0; i < size; ++i) p[i] = std::stoi(c[5 + i]); });
        } else if (c[2] == "r") {
            refs[c[1]] = c[4];
        }
    }
    for (const auto& h : v.order) {
        Actor& got = *actors[h];
        Actor& e = *expect[h];
        for (int n = 683; n <= 815; ++n) {
            if (const int* p = mbattle::actor_int(got, n)) need(*p == *mbattle::actor_int(e, n), tag + ": " + h + " field_" + std::to_string(n));
            if (const bool* b = mbattle::actor_bool(got, n)) need(*b == *mbattle::actor_bool(e, n), tag + ": " + h + " field_" + std::to_string(n));
            with_array(got, n, [&](int* p, std::size_t size) {
                with_array(e, n, [&](int* q, std::size_t) {
                    for (std::size_t i = 0; i < size; ++i) need(p[i] == q[i], tag + ": " + h + " field_" + std::to_string(n) + "[" + std::to_string(i) + "]");
                });
            });
        }
        std::string ref = "-";
        for (const auto& [name, ptr] : actors) if (ptr.get() == got.f789) ref = name;
        need(ref == refs[h], tag + ": " + h + " field_789 -> " + ref + " vs " + refs[h]);
    }
}
}  // namespace

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : TRAINMAN_BATTLE_VECTORS;
    std::ifstream in(path);
    if (!in) { std::cerr << "cannot open " << path << '\n'; return 2; }
    std::vector<Vector> vectors;
    Vector* cur = nullptr;
    std::string current_actor;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        const auto w = split(line);
        if (w[0] == "V") {
            vectors.emplace_back();
            cur = &vectors.back();
            cur->kind = w[1]; cur->seed = std::stoll(w[2]); cur->flags = std::stoi(w[3]); cur->selected = std::stoi(w[4]);
            cur->a0 = std::stoi(w[5]); cur->a1 = std::stoi(w[6]); cur->a2 = std::stoi(w[7]);
        } else if (w[0] == "S" || w[0] == "S2") {
            auto& dst = w[0] == "S" ? cur->side : cur->side2;
            for (std::size_t i = 0; i < 17; ++i) dst[i] = std::stoi(w[1 + i]);
        } else if (w[0] == "A") {
            current_actor = w[1];
            cur->order.push_back(current_actor);
            cur->actor_lines[current_actor];
        } else if (w[0] == "k" || w[0] == "a" || w[0] == "m" || w[0] == "r") {
            cur->actor_lines[current_actor].push_back(line);
        } else if (w[0] == "O") {
            cur->ret = w[1]; cur->error = w[2]; cur->draws = w[3]; cur->n_targets = w[4];
        } else if (w[0] == "C") {
            cur->changed.push_back(w);
        }
    }
    if (vectors.size() != 90) { std::cerr << "expected 90 vectors, got " << vectors.size() << '\n'; return 1; }
    for (std::size_t i = 0; i < vectors.size(); ++i) run(vectors[i], int(i));
    if (failures) { std::cerr << failures << " battle math mismatch(es)\n"; return 1; }
    std::cout << "battle math: 90 jar vectors replayed, 0 mismatches\n";
    return 0;
}
