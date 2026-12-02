#include "trainman/mfi_dispatch.hpp"
#include <array>
#include <iostream>
#include <optional>
#include <string_view>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
int main(int argc, char** argv) {
    using namespace trainman::doja;
    try {
        DispatchLimits limits;
        bool timed = false;
        for (int i = 1; i < argc;) {
            if (std::string_view(argv[i]) == "--timed") {
                timed = true;
                ++i;
                continue;
            }
            if (i + 1 == argc) throw std::runtime_error("missing_limit");
            const std::string option = argv[i], number = argv[i+1];
            i += 2;
            if (number.empty() || number.find_first_not_of("0123456789") != std::string::npos) throw std::runtime_error("invalid_limit");
            const auto value = std::stoull(number);
            if (option == "--events" && value <= 131072) limits.events = static_cast<std::size_t>(value);
            else if (option == "--rewinds" && value <= 4096) limits.rewinds = static_cast<std::size_t>(value);
            else if (option == "--infinite-rewinds" && value <= 8) limits.infinite_rewinds = static_cast<std::size_t>(value);
            else if (option == "--max-tick") limits.max_tick = value;
            else throw std::runtime_error("unsupported_limit");
        }
#ifdef _WIN32
        _setmode(_fileno(stdin), _O_BINARY);
#endif
        Bytes bytes;
        std::array<char,4096> block;
        while (std::cin) {
            std::cin.read(block.data(), block.size()); const auto count = static_cast<std::size_t>(std::cin.gcount());
            if (count > 4 * 1024 * 1024 - bytes.size()) throw std::runtime_error("mfi_size_limit");
            bytes.insert(bytes.end(), block.begin(), block.begin() + count);
        }
        if (std::cin.bad()) throw std::runtime_error("input_read_failed");
        std::optional<MfiTimeline> timeline;
        MfiDispatch raw;
        if (timed)
            timeline.emplace(time_mfi(bytes, limits));
        else
            raw = dispatch_mfi(bytes, limits);
        const auto& result = timeline ? timeline->dispatch() : raw;
        std::cout << "{\"reason\":\"" << result.stop_reason << "\",\"end_tick\":" << result.end_tick
            << ",\"finite_rewinds\":" << result.finite_rewinds << ",\"infinite_rewinds\":" << result.infinite_rewinds << ",\"events\":[";
        for (std::size_t i = 0; i < result.events.size(); ++i) {
            if (i) std::cout << ',';
            const auto& event = result.events[i]; std::cout << '[' << event.track << ',' << event.source_event << ',' << event.tick << ']';
        }
        std::cout << ']';
        if (timeline) {
            std::cout << ",\"tempo_points\":[";
            bool first = true;
            for (const auto& point : timeline->tempo_points()) {
                if (!first) std::cout << ',';
                first = false;
                std::cout << '[' << point.tick << ',' << point.microseconds
                    << ',' << point.ticks_per_beat << ',' << point.beats_per_minute << ']';
            }
            std::cout << "],\"timestamps_us\":[";
            for (std::size_t i = 0; i < result.events.size(); ++i) {
                if (i) std::cout << ',';
                std::cout << timeline->microseconds_at(result.events[i].tick);
            }
            std::cout << "],\"end_us\":" << timeline->microseconds_at(result.end_tick);
        }
        std::cout << "}\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
