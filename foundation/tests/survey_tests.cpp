#include "trainman/survey.hpp"
#include <cmath>
#include <iostream>

using namespace trainman::survey;
void require(bool condition) {
    if (!condition) throw std::runtime_error("Survey movement contract failed.");
}

int main() {
    try {
        Walk walk({3, 0});
        require(walk.start(Direction::east));
        require(!walk.start(Direction::south));
        walk.advance(Walk::step_ms / 2);
        require(walk.moving() && walk.x() == 3.5 && walk.y() == 0);
        require(walk.survey().position == 3 && walk.survey().readings == 0);
        walk.advance(Walk::step_ms);
        require(!walk.moving() && walk.x() == 4 && walk.survey().readings == 1);
        require(!walk.start(Direction::east) && !walk.moving());

        require(walk.start(Direction::south));
        walk.advance(Walk::step_ms / 4);
        require(walk.y() == 0.25 && walk.direction() == Direction::south);
        walk.restore({12, 3});
        require(!walk.moving() && walk.x() == 2 && walk.y() == 2);
        require(walk.start(Direction::west));
        walk.advance(Walk::step_ms / 2);
        require(walk.x() == 1.5 && walk.y() == 2);
        walk.advance(Walk::step_ms);
        require(walk.start(Direction::north));
        walk.advance(Walk::step_ms / 2);
        require(walk.x() == 1 && walk.y() == 1.5);
        walk.advance(Walk::step_ms);
        require(walk.survey().position == 6 && walk.survey().readings == 3);

        walk.restore({base, 7});
        require(walk.survey().stage() == Stage::ready);
        require(walk.start(Direction::east));
        require(!walk.transmit({}));
        walk.advance(Walk::step_ms);
        require(walk.survey().stage() == Stage::return_to_base);
        require(!walk.transmit({}));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
