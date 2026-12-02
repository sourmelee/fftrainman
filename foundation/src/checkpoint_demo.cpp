#include "trainman/survey.hpp"
#include <array>
#include <iostream>

namespace {
using namespace trainman::survey;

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
            survey = Survey::restore(path);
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
                    survey.save(path);
                    std::cout << "Checkpoint saved.\n";
                } else {
                    survey = Survey::restore(path);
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
