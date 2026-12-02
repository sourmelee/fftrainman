#pragma once

#include "trainman/checkpoint.hpp"
#include <array>

namespace trainman::survey {
inline constexpr unsigned side = 5;
inline constexpr unsigned base = 0;
inline constexpr std::array<unsigned, 3> sensors{4, 12, 20};

enum class Stage { collect, return_to_base, ready, complete };

struct Survey {
    unsigned position = base;
    unsigned readings = 0;
    bool transmitted = false;
    Stage stage() const;
    bool move(int dx, int dy);
    bool transmit(const std::filesystem::path&);
    void save(const std::filesystem::path&) const;
    static Survey restore(const std::filesystem::path&);
};

enum class Direction { north, south, west, east };

// Original survey demo movement. The position and readings commit on arrival.
class Walk {
public:
    static constexpr unsigned step_ms = 280;
    explicit Walk(Survey initial = {}) : current_(initial), target_(initial) {}
    bool start(Direction);
    bool transmit(const std::filesystem::path&);
    void advance(unsigned milliseconds);
    void restore(Survey);
    const Survey& survey() const { return current_; }
    bool moving() const { return elapsed_ < step_ms; }
    double phase() const;
    double x() const;
    double y() const;
    Direction direction() const { return direction_; }
private:
    Survey current_, target_;
    unsigned elapsed_ = step_ms;
    Direction direction_ = Direction::east;
};
} // namespace trainman::survey
