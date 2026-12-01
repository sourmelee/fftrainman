#pragma once
#include "trainman/mobile_import.hpp"
#include <array>

namespace trainman::field {
using Program = std::vector<doja::Bytes>;
struct EventState {
    std::array<std::vector<std::int32_t>, 5> variables{{
        std::vector<std::int32_t>(128), std::vector<std::int32_t>(80),
        std::vector<std::int32_t>(32), std::vector<std::int32_t>(24), std::vector<std::int32_t>(8)}};
    std::array<std::vector<std::uint32_t>, 5> flags{{
        std::vector<std::uint32_t>(4), std::vector<std::uint32_t>(16),
        std::vector<std::uint32_t>(3), std::vector<std::uint32_t>(16), std::vector<std::uint32_t>(1)}};
    std::array<std::int32_t, 2> bank5_variables{};
    std::uint32_t bank5_flags = 0;
    std::int32_t variable(int bank, int index) const;
    void set_variable(int bank, int index, std::int32_t);
    bool flag(int bank, int index) const;
    void control_flag(int bank, int index, int control);
};
using EventFrame = std::array<std::int32_t, 17>;
struct EventEffect {
    enum class Kind { none, message, sound } kind = Kind::none;
    int bank = 0, id = 0, line = 0, argument = 0, flags = 0, position = 0;
};
// A deliberately small Mobile dispatcher subset. Unknown opcodes are errors.
void validate_event_command(const doja::Bytes&);
EventEffect execute_event_command(EventState&, const doja::Bytes&, EventFrame&);
enum class EventStatus { idle, message, frames, complete, blocked };
class EventRunner {
public:
    EventState state;
    bool start(const Program&);
    void acknowledge();
    void tick();
    void reset();
    EventStatus status() const { return status_; }
    const EventEffect& message() const { return message_; }
    const std::string& error() const { return error_; }
    std::size_t pc() const { return pc_; }
    unsigned commands() const { return commands_; }
    unsigned sound_requests() const { return sound_requests_; }
private:
    void run();
    const Program* program_ = nullptr;
    EventStatus status_ = EventStatus::idle;
    EventEffect message_;
    std::string error_;
    std::size_t pc_ = 0;
    unsigned commands_ = 0, sound_requests_ = 0, remaining_ = 0;
};
} // namespace trainman::field
