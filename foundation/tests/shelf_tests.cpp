// The folder of chapter files and the start of another program, on files made here.
#include "trainman/launch.hpp"
#include "trainman/mobile_shelf.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;
static int failed = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failed; } } while (0)

int main() {
    using namespace trainman;
    CHECK(quote_argument("plain") == "plain");
    CHECK(quote_argument("") == "\"\"");
    CHECK(quote_argument("C:\\My Games\\") == "\"C:\\My Games\\\\\"");
    CHECK(quote_argument("a \"b\\\" c") == "\"a \\\"b\\\\\\\" c\"");

    CHECK(mshelf::story_name(2, true) == "Dragoon");
    CHECK(mshelf::story_name(12, true) == "Finale, part 2");
    CHECK(mshelf::story_name(13, true) == "Chapter 13");
    CHECK(mshelf::story_name(-1, true) == "Chapter -1");

    const fs::path folder = fs::temp_directory_path() / ("fftrainman shelf " + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(folder);
    { std::ofstream(folder / "broken.sp") << "no chapter"; }
    mshelf::Shelf shelf({folder, folder / "not there"});
    CHECK(shelf.all().empty() && shelf.stories().empty() && !shelf.find(0, -1));
    { std::ofstream(folder / "other.SP") << "no chapter either"; }
    shelf.refresh();
    CHECK(shelf.all().empty());

    CHECK(!start_program(folder / "nothing here", {}));
    const fs::path made = folder / "made by it.txt";
    CHECK(start_program(fs::u8path(TRAINMAN_CMAKE), {"-E", "touch", made.u8string()}));
    for (int i = 0; i < 100 && !fs::exists(made); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    CHECK(fs::exists(made));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    std::error_code ec;
    fs::remove_all(folder, ec);
    std::cout << (failed ? "failed\n" : "shelf: ok\n");
    return failed != 0;
}
