#pragma once
#include "trainman/mobile_import.hpp"
#include <array>
#include <map>

namespace trainman::field {
using Program = std::vector<doja::Bytes>;
// Android's page of a chapter (its scenario table; the phone's table has another number at that place): 0 Dawn, 1 the chapters of
// light, 2 of darkness, 3 Dusk, 4 the Finale and what follows.
inline int page_of(int chapter) { return chapter < 2 ? 0 : chapter < 10 ? 1 + chapter % 2 : chapter == 10 ? 3 : 4; }
struct EventState {
    std::array<std::vector<std::int32_t>, 5> variables{{
        std::vector<std::int32_t>(128), std::vector<std::int32_t>(80),
        std::vector<std::int32_t>(32), std::vector<std::int32_t>(24), std::vector<std::int32_t>(8)}};
    std::array<std::vector<std::uint32_t>, 5> flags{{
        std::vector<std::uint32_t>(4), std::vector<std::uint32_t>(16),
        std::vector<std::uint32_t>(3), std::vector<std::uint32_t>(16), std::vector<std::uint32_t>(1)}};
    std::array<std::int32_t, 2> bank5_variables{};
    std::uint32_t bank5_flags = 0;
    // The open world of the Finale (rebuilt chapters only: no phone script writes these). Variable 5:3 = the chapter whose
    // map the next change leads to. Variable 5:2 = the page of banks 1, 3 and 4 (the chapters share five of them:
    // page_of); 255 = the running chapter's own. The phone's program ignores both, and so does this while
    // home_page is -1.
    struct Page { std::vector<std::int32_t> v1 = std::vector<std::int32_t>(80), v4 = std::vector<std::int32_t>(8);
                  std::vector<std::uint32_t> f1 = std::vector<std::uint32_t>(16), f3 = std::vector<std::uint32_t>(16), f4 = std::vector<std::uint32_t>(1); };
    std::map<int, Page> pages;                                        // the pages that are not turned up
    int page = -1, home_page = -1, other_chapter = -1;
    void turn_page(int to);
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
