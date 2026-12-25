// Language packs on texts made up here.
#include "trainman/language.hpp"
#include <iostream>
#include <stdexcept>

static int failed = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failed; } } while (0)
using namespace trainman;

static doja::Bytes pack() {
    struct Row { int domain, chapter; std::uint64_t key; const char* text; };
    const Row rows[] = {{lang::story, 3, lang::key("\u3042\u3044"), "third"}, {lang::story, 255, lang::key("\u3042\u3044"), "anywhere"},
                        {lang::story, 3, lang::key("\u3042\u3044", 7), "seventh"}, {lang::character, 255, lang::key("\u30bd\u30eb"), "Ann"},
                        {lang::japanese_name, 255, lang::key("Ann"), "\u30bd\u30eb"}};
    doja::Bytes b;
    const auto u = [&](std::uint64_t v, int n) { for (int i = 0; i < n; ++i) b.push_back(std::uint8_t(v >> (8 * i))); };
    const auto s = [&](const std::string& t) { b.insert(b.end(), t.begin(), t.end()); };
    s(std::string("FTLANG1\0", 8)); u(2, 2); s("en"); u(std::size(rows), 4);
    for (const auto& r : rows) { u(std::uint64_t(r.domain), 1); u(std::uint64_t(r.chapter), 1); u(r.key, 8); const std::string t = r.text; u(t.size(), 2); s(t); }
    return b;
}

int main() {
    CHECK(lang::key("") == 0xCBF29CE484222325ull);
    CHECK(lang::key("a \n\u3000b") == lang::key("ab"));
    CHECK(lang::key("a", 0) != lang::key("a"));
    auto b = pack();
    lang::load(std::make_shared<const lang::Pack>(b));
    const std::string jp = "\u3042\u3044";
    CHECK(lang::tr(lang::story, jp, 3) == jp);                               // loaded, not in use
    lang::use(true);
    CHECK(lang::tr(lang::story, jp, 3) == "third" && lang::tr(lang::story, jp, 3, 7) == "seventh" && lang::tr(lang::story, jp, 4, 7) == "anywhere");
    CHECK(lang::tr(lang::battle, jp) == jp);
    CHECK(lang::shown_name("\u30bd\u30eb") == "Ann" && lang::shown_name("Bob") == "Bob" && lang::stored_name("Ann") == "\u30bd\u30eb");
    lang::use(false);
    CHECK(lang::shown_name("Ann") == "\u30bd\u30eb");
    CHECK(lang::wrap("one two three", 7) == "one two\nthree");
    CHECK(lang::wrap("  one\ntwo three", 9) == "  one\ntwo three");
    CHECK(lang::wrap("\u3042\u3044 \u3042\u3044", 5) == "\u3042\u3044\n\u3042\u3044");
    CHECK(lang::wrap("unbreakable", 4) == "unbreakable" && lang::wrap("", 4).empty());
    for (const std::size_t n : {std::size_t(4), std::size_t(20), b.size() - 1}) {
        bool threw = false;
        try { lang::Pack p(doja::Bytes(b.begin(), b.begin() + std::ptrdiff_t(n))); } catch (const std::runtime_error&) { threw = true; }
        CHECK(threw);
    }
    lang::load(nullptr);
    CHECK(!lang::active() && !lang::loaded());
    std::cout << (failed ? "failed\n" : "language: ok\n");
    return failed != 0;
}
