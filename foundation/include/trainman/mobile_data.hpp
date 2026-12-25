#pragma once
// FFL Mobile master data (boot_data record tables) read the way the jar's loaders read them.
// Field names follow the research decompile (class_9 items, class_6 magic, class_3
// abilities, class_14 commands, class_8 jobs, class_11 §6, class_13 monsters) so the
// battle and progression ports can be read side by side with it. Layouts, widths and
// signedness: FFOracle ffd/mobile/tables.py (jar-verified, HIGH).
#include "trainman/mobile_assets.hpp"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace trainman::mdata {
using doja::Bytes;

struct Item {            // class_9 (method_853)
    std::string name, description;
    int f258 = 0, f259 = 0, f260 = 0, f261 = 0, f262 = 0, f263 = 0, f264 = 0, f265 = 0;
    int f266 = 0, f267 = 0, f268 = 0, f269 = 0;
    std::array<int, 5> f270{};   // [0] = [1] (the jar copies slot 1 into slot 0)
    int f271 = 0, f272 = 0, f273 = 0, f274 = 0;
    std::array<int, 18> f275{};
    int f276 = 0;
};
struct Magic {           // class_6 (method_938); version 6 reads f166[0..2] as u8
    std::string name, description;
    int f150 = 0, f151 = 0, f152 = 0, f153 = 0, f154 = 0, f155 = 0, f156 = 0, f157 = 0, f158 = 0;
    std::array<int, 11> f159{};
    int f160 = 0, f161 = 0, f162 = 0, f163 = 0, f164 = 0, f165 = 0;
    std::array<int, 4> f166{}, f167{};
    int f168 = 0;
    std::array<int, 3> f169{};
    int f170 = 0;
};
struct Ability {         // class_3 (method_945)
    std::string name, description;
    int f36 = 0, f37 = 0, f38 = 0, f39 = 0, f40 = 0, f41 = 0, f42 = 0, f43 = 0, f44 = 0, f45 = 0, f46 = 0, f47 = 0;
    std::array<int, 2> f48{}, f49{};
    int f50 = 0, f51 = 0;
};
struct Command {         // class_14 (method_943)
    std::string name, description;
    int f502 = 0, f503 = 0, f504 = 0, f505 = 0, f506 = 0, f507 = 0, f508 = 0, f509 = 0;
    int f510 = 0, f511 = 0, f512 = 0, f513 = 0, f514 = 0, f515 = 0, f516 = 0;
};
struct Job {             // class_8 (method_941)
    std::string name, description;
    int f243 = 0;
    std::array<int, 3> f244{}, f245{};
    int f246 = 0, f247 = 0;
    std::array<int, 7> f248{};
    int f249 = 0;
    std::array<int, 6> f250{};
    std::array<int, 20> f251{}, f252{}, f253{};
    int f254 = 0, f255 = 0;
};
struct Sec6 {            // class_11 (method_947)
    int f439 = 0, f440 = 0;
    std::array<int, 4> f441{};
};
struct Monster {         // class_13 (method_936); absent slots are empty optionals
    std::string name;
    int f480 = 0, f481 = 0, f482 = 0, f483 = 0, f484 = 0, f485 = 0;
    std::array<int, 18> f486{};
    int f487 = 0, f488 = 0, f489 = 0, f490 = 0, f491 = 0, f492 = 0;
    std::array<int, 3> f493{}, f494{};
    int f495 = 0, f496 = 0, f497 = 0, f498 = 0, f499 = 0;
};
struct LevelRow { int hp = 0, mp = 0, stat = 0, exp = 0; };   // §7 (method_931 k0..k3)
struct ChapterRecord {   // §0 (method_951): common part + 46-byte detail block
    std::array<std::string, 4> names;
    int v958 = 0, v959 = 0, v960 = 0, flags = 0, v936 = 0, v937 = 0, v963 = 0, v964 = 0, v965 = 0;
    int v944 = 0, v961 = 0, v962 = 0, v951 = 0, v952 = 0, v953 = 0, v954 = 0, v946 = 0, v949 = 0, v950 = 0;
    int v948 = 0, v947 = 0, v943 = 0;
    std::array<int, 8> v942{};
    std::array<int, 2> v945{};
    int v938 = 0, v939 = 0;
    std::array<int, 3> v940{};
    std::array<std::array<int, 2>, 3> v941{};
};

struct Tables {
    int data_version = 8;                 // 6: Prologue / Online dumps (51-byte magic body)
    std::vector<Item> items;
    std::vector<Magic> magic;
    std::vector<Ability> abilities;
    std::vector<Command> commands;
    std::vector<Job> jobs;
    std::vector<Sec6> sec6;
    std::vector<std::optional<Monster>> monsters;
    std::vector<LevelRow> levels;
    std::vector<ChapterRecord> chapters;
    Bytes magic_tree;                     // §10 raw (j.field_1042): magic implication pairs
};

int data_version(const Bytes& boot);
Tables read_tables(const doja::assets::Chapter&);
Tables read_tables(const Bytes& boot);
void translate(Tables&);                // names and descriptions in the language in use (trainman/language.hpp)

// One CRC per record over every field in read order (verification against FFOracle).
std::vector<std::uint32_t> record_signatures(const Tables&, const std::string& table);
}  // namespace trainman::mdata
