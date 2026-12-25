#include "trainman/language.hpp"
#include <cstdlib>
#include <filesystem>
#include <stdexcept>

namespace trainman::lang {
namespace {
std::shared_ptr<const Pack> pack_;
bool use_ = false;
std::uint64_t place_of(int domain, int chapter, std::uint64_t key) {
    std::uint64_t h = key ^ (std::uint64_t(domain) << 8 | std::uint64_t(chapter & 255)) * 0x9E3779B97F4A7C15ull;
    h ^= h >> 32;
    return h * 0xD6E8FEB86659FD93ull;
}
}  // namespace

std::uint64_t key(const std::string& s, int number) {                        // FNV-1a without white space
    std::uint64_t h = 0xCBF29CE484222325ull;
    const auto take = [&h](unsigned char c) { h = (h ^ c) * 0x100000001B3ull; };
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t') continue;
        if (s.compare(i, 3, "\xE3\x80\x80") == 0) { i += 2; continue; }      // the full-width space
        take(static_cast<unsigned char>(s[i]));
    }
    if (number >= 0) { take(0); for (const char c : std::to_string(number)) take(static_cast<unsigned char>(c)); }
    return h;
}
Pack::Pack(const doja::Bytes& b) {
    std::size_t p = 0;
    const auto u = [&](int n) {
        if (p + std::size_t(n) > b.size()) throw std::runtime_error("language_pack_truncated");
        std::uint64_t v = 0;
        for (int i = 0; i < n; ++i) v |= std::uint64_t(b[p++]) << (8 * i);
        return v;
    };
    const auto text = [&](std::size_t n) {
        if (p + n > b.size()) throw std::runtime_error("language_pack_truncated");
        std::string s(reinterpret_cast<const char*>(b.data()) + p, n);
        p += n;
        return s;
    };
    if (b.size() < 8 || text(8) != std::string("FTLANG1\0", 8)) throw std::runtime_error("no_language_pack");
    code_ = text(std::size_t(u(2)));
    const auto n = u(4);
    for (std::uint64_t i = 0; i < n; ++i) {
        const int domain = int(u(1)), chapter = int(u(1));
        const std::uint64_t k = u(8);
        texts_.emplace(place_of(domain, chapter, k), text(std::size_t(u(2))));
    }
    if (p != b.size()) throw std::runtime_error("language_pack_tail");
}
const std::string* Pack::find(int domain, const std::string& s, int chapter, int number) const {
    const auto at = [&](int c, std::uint64_t k) { const auto it = texts_.find(place_of(domain, c, k)); return it == texts_.end() ? nullptr : &it->second; };
    if (number >= 0) if (const auto* t = at(chapter, key(s, number))) return t;
    const std::uint64_t k = key(s);
    if (const auto* t = at(chapter, k)) return t;
    return chapter == any_chapter ? nullptr : at(any_chapter, k);
}
void load(std::shared_ptr<const Pack> p) { pack_ = std::move(p); if (!pack_) use_ = false; }
void use(bool on) { use_ = on && pack_; }
const Pack* loaded() { return pack_.get(); }
bool active() { return use_; }
std::string tr(int domain, const std::string& s, int chapter, int number) {
    if (!use_ || s.empty()) return s;
    const auto* t = pack_->find(domain, s, chapter, number);
    return t ? *t : s;
}
std::string stored_name(const std::string& s) {
    const auto* t = pack_ && !s.empty() ? pack_->find(japanese_name, s) : nullptr;
    return t ? *t : s;
}
std::string shown_name(const std::string& s) { return use_ ? tr(character, s) : stored_name(s); }
std::string wrap(const std::string& s, int columns) {
    const auto width = [](const std::string& w) {
        int n = 0;
        for (const char c : w) { const auto u = static_cast<unsigned char>(c); if (u < 0x80) ++n; else if (u >= 0xC0) n += 2; }
        return n;
    };
    std::string out;
    std::size_t p = 0;
    int at = 0;                                                              // columns of the line that is being filled
    while (p < s.size()) {
        if (s[p] == '\n') { out += '\n'; at = 0; ++p; continue; }
        std::size_t e = p;
        while (e < s.size() && s[e] == ' ') ++e;
        const std::size_t gap = e - p;
        while (e < s.size() && s[e] != ' ' && s[e] != '\n') ++e;
        const std::string word = s.substr(p + gap, e - p - gap);
        const int w = width(word);
        if (at > 0 && at + int(gap) + w > columns) { out += '\n'; at = 0; }
        else { out.append(gap, ' '); at += int(gap); }                       // an indentation stays
        out += word;
        at += w;
        p = e;
    }
    return out;
}
void from_environment(std::vector<std::string>& sysmes) {
    const char* file = std::getenv("TRAINMAN_LANGUAGE");
    if (!file) return;
    load(std::make_shared<const Pack>(doja::read_local_file(std::filesystem::u8path(file), 16 << 20)));
    use(true);
    for (auto& t : sysmes) t = tr(system, t);
}
}  // namespace trainman::lang
