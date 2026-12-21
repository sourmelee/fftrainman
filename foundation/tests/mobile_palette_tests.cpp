// Replays FFOracle's jar-recorded palette vectors (tests/fixtures/mobile_palette_vectors.txt,
// converted by tools/trainman/convert_palette_vectors.py) through mobile_palette.
#include "trainman/mobile_palette.hpp"

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace trainman;

namespace {
struct Value {                       // "-" null, "[a,b]" list, or an integer
    bool null = false, list = false;
    long long n = 0;
    std::vector<long long> items;
};
Value parse(const std::string& t) {
    Value v;
    if (t == "-") { v.null = true; return v; }
    if (!t.empty() && t[0] == '[') {
        v.list = true;
        std::string body = t.substr(1, t.size() - 2);
        std::stringstream ss(body);
        std::string item;
        while (std::getline(ss, item, ',')) if (!item.empty()) v.items.push_back(std::stoll(item));
        return v;
    }
    v.n = std::stoll(t);
    return v;
}
mpal::Bytes3 bytes(const Value& v) {
    if (v.null) return std::nullopt;
    std::vector<int> out;
    for (long long x : v.items) out.push_back(int(x));
    return out;
}
std::vector<std::string> tokens(const std::string& line) {
    std::stringstream ss(line);
    std::vector<std::string> out;
    std::string t;
    while (ss >> t) out.push_back(t);
    return out;
}
void read_bank(mpal::Bank& b, const std::vector<std::string>& t) {
    if (t[0] == "st" || t[0] == "fx") {
        for (std::size_t i = 1; i < t.size(); ++i) {
            const auto eq = t[i].find('=');
            const int k = std::stoi(t[i].substr(0, eq));
            const int v = int(std::stoll(t[i].substr(eq + 1)));
            (t[0] == "st" ? b.st[std::size_t(k)] : b.fx[std::size_t(k)]) = v;
        }
    } else if (t[0] == "slot") {
        const auto k = std::size_t(std::stoi(t[1]));
        b.base[k] = bytes(parse(t[2]));
        b.cur[k] = bytes(parse(t[3]));
        b.target[k] = bytes(parse(t[4]));
        const Value p = parse(t[5]);
        if (p.null) b.pal[k].reset();
        else { std::vector<std::int32_t> e; for (long long x : p.items) e.push_back(std::int32_t(x)); b.pal[k] = e; }
    }
}
bool same(const mpal::Bank& a, const mpal::Bank& b) {
    if (a.st != b.st || a.fx != b.fx) return false;
    for (std::size_t k = 0; k < mpal::slots; ++k)
        if (a.base[k] != b.base[k] || a.cur[k] != b.cur[k] || a.target[k] != b.target[k] || a.pal[k] != b.pal[k]) return false;
    return true;
}
}  // namespace

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : TRAINMAN_PALETTE_VECTORS);
    if (!in) { std::fprintf(stderr, "no vectors\n"); return 1; }
    int total = 0, failed = 0;
    std::map<std::string, int> counts;
    std::string line, family;
    mpal::Bank bank, expect;
    std::vector<std::vector<std::string>> program;
    std::vector<std::string> ret;
    bool have_expect = false;
    std::vector<std::uint8_t> op;
    std::array<int, 17> frame{}, xframe{};
    mpal::Selection sel;
    std::array<int, 13> xbits{};
    int xrefresh = 0, err = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto t = tokens(line);
        const std::string& h = t[0];
        if (h == "V") {
            family = t[1];
            bank = mpal::Bank{}; expect = mpal::Bank{};
            program.clear(); ret.clear(); have_expect = false; op.clear(); frame = {}; sel = mpal::Selection{};
            continue;
        }
        if (h == "st" || h == "fx" || h == "slot") { read_bank(bank, t); continue; }
        if (h == "xst" || h == "xfx" || h == "xslot") {
            auto u = t; u[0] = h.substr(1);
            read_bank(expect, u); have_expect = true; continue;
        }
        if (h == "do") { program.push_back(std::vector<std::string>(t.begin() + 1, t.end())); continue; }
        if (h == "ret") { ret.assign(t.begin() + 1, t.end()); continue; }
        if (h == "op") { for (std::size_t i = 1; i < t.size(); ++i) op.push_back(std::uint8_t(std::stoi(t[i]))); continue; }
        if (h == "frame") { for (std::size_t i = 1; i < t.size(); ++i) frame[i - 1] = std::stoi(t[i]); continue; }
        if (h == "chara") { sel.charas.push_back({std::stoi(t[1]), std::stoi(t[2]), std::stoi(t[3])}); continue; }
        if (h == "sheets") { sel.sheets = {std::stoi(t[1]), std::stoi(t[2])}; continue; }
        if (h == "refs") { for (long long x : parse(t[1]).items) sel.refs.push_back(int(x)); continue; }
        if (h == "base") { sel.ref_base = std::stoi(t[1]); sel.refresh = std::stoi(t[2]); continue; }
        if (h == "err") { err = std::stoi(t[1]); continue; }
        if (h == "xbits") { for (std::size_t i = 1; i < t.size(); ++i) xbits[i - 1] = int(std::stoll(t[i])); continue; }
        if (h == "xrefresh") { xrefresh = std::stoi(t[1]); continue; }
        if (h == "xframe") { for (std::size_t i = 1; i < t.size(); ++i) xframe[i - 1] = std::stoi(t[i]); continue; }
        if (h != "end") { std::fprintf(stderr, "bad line: %s\n", line.c_str()); return 1; }

        ++total;
        bool ok = true;
        std::string why;
        if (family == "palette") {
            std::vector<std::string> got;
            for (const auto& step : program) {
                const std::string& c = step[0];
                auto a = [&](std::size_t i) { return int(parse(step[i]).n); };
                try {
                    if (c == "colours") {
                        const auto out = mpal::colours(bytes(parse(step[1])), a(2), a(3), a(4));
                        std::string s = "[";
                        for (std::size_t i = 0; i < out.size(); ++i) s += (i ? "," : "") + std::to_string(out[i]);
                        got.push_back(out.empty() ? "[]" : s + "]");
                        continue;
                    }
                    if (c == "remaining") { got.push_back(std::to_string(mpal::remaining(bank, a(1)))); continue; }
                    if (c == "running") { got.push_back(mpal::running(bank, a(1)) ? "1" : "0"); continue; }
                    if (c == "show") mpal::show(bank, a(1));
                    else if (c == "step_fx") mpal::step_fx(bank);
                    else if (c == "step_fades") mpal::step_fades(bank);
                    else if (c == "fade_from_current") mpal::fade_from_current(bank, a(1), a(2), a(3), a(4), a(5));
                    else if (c == "fx_clear") mpal::fx_clear(bank, a(1));
                    else if (c == "resume") mpal::resume(bank, a(1));
                    else if (c == "pause") mpal::pause(bank, a(1));
                    else if (c == "finish") mpal::finish(bank, a(1));
                    else if (c == "keep_shown") mpal::keep_shown(bank, a(1));
                    else if (c == "base_to_current") mpal::base_to_current(bank, a(1));
                    else if (c == "fade_to") {
                        std::vector<int> d;
                        for (long long x : parse(step[2]).items) d.push_back(int(x));
                        mpal::fade_to(bank, a(1), d, a(3), a(4));
                    } else if (c == "blend") mpal::blend(bank, a(1), a(2), a(3), a(4), a(5));
                    else if (c == "tint") mpal::tint(bank, a(1), a(2), a(3), a(4), a(5));
                    else if (c == "fx_set") mpal::fx_set(bank, a(1), a(2), a(3), a(4), a(5), a(6), a(7), a(8) != 0, a(9));
                    else { std::fprintf(stderr, "unknown step %s\n", c.c_str()); return 1; }
                    got.push_back("n");
                } catch (const mpal::JavaError&) {
                    got.push_back("err");
                    break;
                }
            }
            if (got != ret) { ok = false; why = "returns"; }
            else if (have_expect && !same(bank, expect)) { ok = false; why = "bank"; }
        } else {
            bool thrown = false;
            try { mpal::run_op(bank, sel, op, frame); } catch (const mpal::JavaError&) { thrown = true; }
            if (thrown != (err != 0)) { ok = false; why = "error"; }
            else if (!thrown) {
                if (sel.bits != xbits) { ok = false; why = "bits"; }
                else if (sel.refresh != xrefresh) { ok = false; why = "refresh"; }
                else if (frame != xframe) { ok = false; why = "frame"; }
                else if (!same(bank, expect)) { ok = false; why = "bank"; }
            }
        }
        ++counts[family];
        if (!ok) { ++failed; if (failed <= 10) std::fprintf(stderr, "FAIL vector %d (%s): %s\n", total, family.c_str(), why.c_str()); }
    }
    std::printf("palette vectors: %d, failed %d (palette %d, palette_op %d)\n", total, failed, counts["palette"], counts["palette_op"]);
    return failed == 0 && total == 400 ? 0 : 1;
}
