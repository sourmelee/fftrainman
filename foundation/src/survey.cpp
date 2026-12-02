#include "trainman/survey.hpp"
#include <algorithm>

namespace trainman::survey {
namespace {
constexpr std::string_view identity = "weather-station.v1";
constexpr unsigned all_readings = (1u << sensors.size()) - 1;
}

Stage Survey::stage() const {
    if (transmitted)
        return Stage::complete;
    if (readings != all_readings)
        return Stage::collect;
    return position == base ? Stage::ready : Stage::return_to_base;
}

bool Survey::move(int dx, int dy) {
    if (transmitted)
        return false;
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
    doja::Bytes payload{static_cast<std::uint8_t>(position), static_cast<std::uint8_t>(readings)};
    if (transmitted)
        payload.push_back(1);
    checkpoint::save(path, identity, payload);
}

bool Survey::transmit(const std::filesystem::path& path) {
    if (stage() != Stage::ready)
        return false;
    Survey completed = *this;
    completed.transmitted = true;
    completed.save(path);
    *this = completed;
    return true;
}

Survey Survey::restore(const std::filesystem::path& path) {
    const auto payload = checkpoint::load(path, identity);
    if ((payload.size() != 2 && payload.size() != 3) || payload[0] >= side * side || payload[1] > all_readings)
        throw std::runtime_error("Invalid survey state.");
    const bool transmitted = payload.size() == 3;
    if (transmitted && (payload[2] != 1 || payload[0] != base || payload[1] != all_readings))
        throw std::runtime_error("Invalid survey state.");
    for (std::size_t station = 0; station < sensors.size(); ++station)
        if (sensors[station] == payload[0] && !(payload[1] & (1u << station)))
            throw std::runtime_error("Invalid survey state.");
    return {payload[0], payload[1], transmitted};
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

bool Walk::transmit(const std::filesystem::path& path) {
    return !moving() && current_.transmit(path);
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
