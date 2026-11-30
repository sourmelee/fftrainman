#include "trainman/mobile_audio.hpp"
#include <array>
#include <iostream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {
int run(const std::vector<std::filesystem::path>& args) {
    using namespace trainman::doja;
    try {
        Bytes bytes;
        if (args.size() == 2 && args[1] == "--stdin") {
#ifdef _WIN32
            _setmode(_fileno(stdin), _O_BINARY);
#endif
            std::array<char, 4096> block;
            while (std::cin) {
                std::cin.read(block.data(), block.size());
                const auto count = static_cast<std::size_t>(std::cin.gcount());
                if (count > 4 * 1024 * 1024 - bytes.size()) throw std::runtime_error("sound_size_limit");
                bytes.insert(bytes.end(), block.begin(), block.begin() + count);
            }
            if (std::cin.bad()) throw std::runtime_error("input_read_failed");
        } else if (args.size() == 3 && args[1] == "--sound") {
            bytes = read_local_file(args[2], 4 * 1024 * 1024);
        } else { std::cerr << "Use --stdin or --sound LOCAL_SOUND_BANK\n"; return 2; }
        const auto banks = read_sound_banks(bytes);
        std::cout << "{\"banks\":[";
        for (std::size_t bank = 0; bank < banks.size(); ++bank) {
            if (bank) std::cout << ',';
            std::cout << '[';
            for (std::size_t slot = 0; slot < banks[bank].size(); ++slot) {
                if (slot) std::cout << ',';
                const auto& item = banks[bank][slot];
                std::cout << "{\"size\":" << item.size << ",\"crc32\":" << item.crc
                          << ",\"version\":" << item.layout.version
                          << ",\"header_chunks\":" << item.layout.header_chunks << ",\"track_sizes\":[";
                for (std::size_t track = 0; track < item.layout.tracks.size(); ++track) {
                    if (track) std::cout << ',';
                    std::cout << item.layout.tracks[track].second;
                }
                std::cout << "]}";
            }
            std::cout << ']';
        }
        std::cout << "],\"playback_implemented\":false}\n";
    } catch (const std::exception& error) { std::cerr << "Audio inspection rejected: " << error.what() << '\n'; return 1; }
    return 0;
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    std::vector<std::filesystem::path> args;
    for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
    return run(args);
}
#else
int main(int argc, char** argv) {
    std::vector<std::filesystem::path> args;
    for (int i = 0; i < argc; ++i) args.push_back(std::filesystem::u8path(argv[i]));
    return run(args);
}
#endif
