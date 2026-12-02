#include "trainman/checkpoint.hpp"
#include <array>
#include <iostream>

namespace {
constexpr std::string_view identity = "weather-station.v1";
constexpr unsigned side = 5;
constexpr std::array<unsigned, 3> sensors{4, 12, 20};

struct Survey {
    unsigned position = 0;
    unsigned readings = 0;

    void move(int dx, int dy) {
        const int x = int(position % side) + dx;
        const int y = int(position / side) + dy;
        if (x < 0 || y < 0 || x >= int(side) || y >= int(side))
            return;
        position = unsigned(y) * side + unsigned(x);
        for (std::size_t station = 0; station < sensors.size(); ++station)
            if (sensors[station] == position)
                readings |= 1u << station;
    }

    trainman::doja::Bytes bytes() const {
        return {static_cast<std::uint8_t>(position), static_cast<std::uint8_t>(readings)};
    }
};

Survey restore(const std::filesystem::path& path) {
    const auto payload = trainman::checkpoint::load(path, identity);
    if (payload.size() != 2 || payload[0] >= side * side || payload[1] >= (1u << sensors.size()))
        throw std::runtime_error("Invalid survey state.");
    for (std::size_t station = 0; station < sensors.size(); ++station)
        if (sensors[station] == payload[0] && !(payload[1] & (1u << station)))
            throw std::runtime_error("Invalid survey state.");
    return {payload[0], payload[1]};
}

void draw(const Survey& survey) {
    std::array<char, side * side> board;
    board.fill('.');
    unsigned collected = 0;
    for (std::size_t station = 0; station < sensors.size(); ++station) {
        const bool visited = (survey.readings & (1u << station)) != 0;
        board[sensors[station]] = visited ? '+' : 'o';
        collected += visited;
    }
    board[survey.position] = '@';
    for (unsigned row = 0; row < side; ++row) {
        std::cout.write(board.data() + row * side, side);
        std::cout << '\n';
    }
    std::cout << "Readings " << collected << '/' << sensors.size()
              << "   Position (" << survey.position % side << ", " << survey.position / side << ")\n";
}
} // namespace

int run_checkpoint_demo(const std::filesystem::path& path) {
    if (path.extension() != ".ftc") {
        std::cerr << "Choose a .ftc checkpoint file in an existing folder.\n";
        return 2;
    }
    Survey survey;
    try {
        if (std::filesystem::symlink_status(path).type() != std::filesystem::file_type::not_found) {
            survey = restore(path);
            std::cout << "Checkpoint restored.\n";
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "Weather Station Survey\n"
              << "Visit the three sensors marked o. W/A/S/D move, K saves, L restores, Q quits.\n";
    draw(survey);
    std::string command;
    while (std::cout << "> " && std::getline(std::cin, command)) {
        if (command == "q" || command == "Q")
            return 0;
        if (command == "w" || command == "W") survey.move(0, -1);
        else if (command == "a" || command == "A") survey.move(-1, 0);
        else if (command == "s" || command == "S") survey.move(0, 1);
        else if (command == "d" || command == "D") survey.move(1, 0);
        else if (command == "k" || command == "K" || command == "l" || command == "L") {
            try {
                if (command == "k" || command == "K") {
                    trainman::checkpoint::save(path, identity, survey.bytes());
                    std::cout << "Checkpoint saved.\n";
                } else {
                    survey = restore(path);
                    std::cout << "Checkpoint restored.\n";
                }
            } catch (const std::exception& error) {
                std::cout << error.what() << '\n';
            }
        } else {
            std::cout << "Use W/A/S/D, K, L or Q.\n";
            continue;
        }
        draw(survey);
    }
    return 0;
}
