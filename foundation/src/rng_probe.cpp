#include "trainman/mobile_rng.hpp"
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

// One synthetic case per line: signed-64 seed, count, then signed-32 bounds.
// Bounded input; no game paths, assets or network access.
int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        std::int64_t seed, count;
        if (!(input >> seed >> count) || count < 1 || count > 4096) return 2;
        std::vector<std::int32_t> bounds;
        for (std::int64_t i = 0; i < count; ++i) {
            std::int64_t bound;
            if (!(input >> bound) || bound < std::numeric_limits<std::int32_t>::min()
                || bound > std::numeric_limits<std::int32_t>::max()) return 2;
            bounds.push_back(static_cast<std::int32_t>(bound));
        }
        input >> std::ws;
        if (!input.eof()) return 2;
        trainman::doja::MobileRandom rng(seed);
        std::cout << "{\"values\":[";
        std::vector<std::uint64_t> draws;
        for (std::size_t i = 0; i < bounds.size(); ++i) {
            if (i) std::cout << ',';
            std::cout << rng.rand(bounds[i]);
            draws.push_back(rng.draws());
        }
        std::cout << "],\"draws\":[";
        for (std::size_t i = 0; i < draws.size(); ++i) {
            if (i) std::cout << ',';
            std::cout << draws[i];
        }
        std::cout << "]}\n";
    }
    return std::cin.bad() ? 2 : 0;
}
