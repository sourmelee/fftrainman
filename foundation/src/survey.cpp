#include "trainman/survey.hpp"
#include <algorithm>

namespace trainman::survey {
namespace {
constexpr std::string_view identity = "weather-station.v1";
}

bool Survey::move(int dx, int dy) {
    if (!((dx == 0 && (dy == -1 || dy == 1)) || (dy == 0 && (dx == -1 || dx == 1))))
        return false;
    const int x = int(position % side) + dx;
    const int y = int(position / side) + dy;
    if (x < 0 || y < 0 || x >= int(side) || y >= int(side))
        return false;
    position = unsigned(y) * side + unsigned(x);
    for (std::size_t station = 0; station < sensors.size(); ++station)
        if (sensors[station] == position)
            readings |= 1u << station;
    return true;
}

void Survey::save(const std::filesystem::path& path) const {
    checkpoint::save(path, identity, {static_cast<std::uint8_t>(position),
                                      static_cast<std::uint8_t>(readings)});
}

Survey Survey::restore(const std::filesystem::path& path) {
    const auto payload = checkpoint::load(path, identity);
    if (payload.size() != 2 || payload[0] >= side * side || payload[1] >= (1u << sensors.size()))
        throw std::runtime_error("Invalid survey state.");
    for (std::size_t station = 0; station < sensors.size(); ++station)
        if (sensors[station] == payload[0] && !(payload[1] & (1u << station)))
            throw std::runtime_error("Invalid survey state.");
    return {payload[0], payload[1]};
}

bool Walk::start(Direction direction) {
    if (moving())
        return false;
    direction_ = direction;
    target_ = current_;
    bool accepted = false;
    switch (direction) {
    case Direction::north: accepted = target_.move(0, -1); break;
    case Direction::south: accepted = target_.move(0, 1); break;
    case Direction::west:  accepted = target_.move(-1, 0); break;
    case Direction::east:  accepted = target_.move(1, 0); break;
    }
    if (accepted)
        elapsed_ = 0;
    return accepted;
}

void Walk::advance(unsigned milliseconds) {
    if (!moving())
        return;
    elapsed_ += std::min(milliseconds, step_ms - elapsed_);
    if (!moving())
        current_ = target_;
}

void Walk::restore(Survey survey) {
    current_ = target_ = survey;
    elapsed_ = step_ms;
}

double Walk::phase() const { return static_cast<double>(elapsed_) / step_ms; }

double Walk::x() const {
    const int from = int(current_.position % side);
    return from + (int(target_.position % side) - from) * phase();
}

double Walk::y() const {
    const int from = int(current_.position / side);
    return from + (int(target_.position / side) - from) * phase();
}
} // namespace trainman::survey
