#include "trainman/mfi_events.hpp"
#include <array>
#include <iostream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
int main() {
    using namespace trainman::doja;
    try {
#ifdef _WIN32
        _setmode(_fileno(stdin), _O_BINARY);
#endif
        Bytes bytes;
        std::array<char, 4096> block;
        while (std::cin) {
            std::cin.read(block.data(), block.size());
            const auto count = static_cast<std::size_t>(std::cin.gcount());
            if (count > 4 * 1024 * 1024 - bytes.size()) throw std::runtime_error("mfi_size_limit");
            bytes.insert(bytes.end(), block.begin(), block.begin() + count);
        }
        if (std::cin.bad()) throw std::runtime_error("input_read_failed");
        const auto tracks = decode_mfi_events(bytes);
        std::cout << "{\"tracks\":[";
        for (std::size_t i = 0; i < tracks.size(); ++i) {
            if (i) std::cout << ',';
            const auto& track = tracks[i];
            std::cout << "{\"used_bytes\":" << track.used_bytes << ",\"trailing_bytes\":" << track.trailing_bytes << ",\"events\":[";
            for (std::size_t j = 0; j < track.events.size(); ++j) {
                if (j) std::cout << ',';
                const auto& event = track.events[j];
                std::cout << '[' << event.delta << ',' << event.raw_tick << ',' << static_cast<int>(event.kind)
                    << ',' << event.status << ',' << event.command << ',' << event.value << ',' << event.voice
                    << ',' << event.pitch << ',' << event.gate << ',' << event.velocity << ',' << event.octave
                    << ',' << event.payload_size << ',' << event.payload_crc << ']';
            }
            std::cout << "]}";
        }
        std::cout << "],\"loop_execution\":false}\n";
    } catch (const std::exception& error) { std::cerr << "MFi decode rejected: " << error.what() << '\n'; return 1; }
}
