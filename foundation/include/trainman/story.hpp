#pragma once
#include "trainman/field_events.hpp"
#include "trainman/mobile_assets.hpp"
#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Chapter start ("New Game") script runner.
//
// Reproduces the path the Mobile title takes: class_20.method_854 case 0 ->
// class_10.method_176(story start map) -> map event scripts and the shared events of the
// common-event pack (boot section 18 byte 140). Opcode layouts follow FFOracle's
// ffd/mobile/events.py, field_vm.py (JVM-verified data layer) and sentence.py (JVM-verified
// text boxes); presentation-only opcodes it does not draw are counted, never faked.
// Evidence: data/flow opcodes M-ASSET against FFOracle (tools/trainman/verify_story.py);
// timing of fades, waits and text boxes MEDIUM (decompile reading); nothing here is
// M-VERIFIED (no original Mobile execution of this runner).
namespace trainman::story {
using doja::Bytes;
using field::EventState;

struct Event {
    int id = 0, kind = 0;
    std::array<std::uint8_t, 60> record{};
    std::vector<Bytes> commands;
};
struct Program {
    int map_id = 0;
    std::array<std::uint8_t, 4> entry{};     // layer, x, y, direction of the map header
    std::int32_t map_flags = 0;              // map record offset 30 (class_10.field_356)
    std::vector<Event> map_events;
    std::vector<Event> common_events;        // ids 256.. from the common-event pack
};
// map_id = the map the story starts on; the common-event pack id comes from boot section 18.
Program load_program(const doja::assets::Chapter&, int map_id);

struct Transition { int map = 0, x = 0, y = 0, direction = 0, mode = 0; };

// One text box of op 0x01 (class_10.method_322 / sentence.py boxes, 17 words each).
struct Box {
    std::array<int, 17> w{};
    std::vector<std::string> lines;
};
struct Fade { int state = 0, next = 0, direction = 0, type = 0; std::uint32_t argb = 0; int count = 0, frames = 0; };

using MessageText = std::string (*)(int id, const void* context);

// Field text bank 0 (boot section 14) with <chaN> tags resolved to the default chara_set
// names (renames are not modelled, MEDIUM); any other tag collapses to nothing.
struct Messages {
    std::vector<std::pair<std::string, std::string>> field;
    std::vector<doja::assets::Member> members;
};
Messages load_messages(const doja::assets::Chapter&);
std::string message_text(int id, const void* messages);   // MessageText for a Messages context

class Runner {
public:
    Runner(const Program&, MessageText, const void* context);
    // The player stands on (x, y) of layer `layer`; map events start from this.
    void enter(int layer, int x, int y);
    // One 15 Hz field update. key = a confirm/cancel key went down this frame.
    void tick(bool key);
    bool busy() const { return !stack_.empty() || !pending_.empty(); }
    const std::optional<Transition>& transition() const { return transition_; }
    const std::string& error() const { return error_; }
    // Presentation state.
    const Fade& fade() const { return fade_; }
    std::uint32_t fade_argb(int* alpha) const;       // colour and alpha 0..255 of the current fade
    const std::array<Box, 5>& boxes() const { return boxes_; }
    // Skipped presentation/audio commands by opcode, and executed commands.
    const std::map<int, unsigned>& skipped() const { return skipped_; }
    unsigned executed() const { return executed_; }
    EventState state;
    // Appear conditions of a record (class_10.method_446); groups 3-5 are rejected.
    bool appears(const Event&) const;
private:
    struct Frame { const Event* event; std::size_t pc; };
    enum class Wait { none, frames, key_frames, fade, boxes };
    const Event* find(int id) const;
    void start(const Event&, std::size_t entry, bool call);
    void step();
    void run();
    void update_fade();
    void update_boxes(bool key);
    void fail(const std::string&);
    const Program& program_;
    MessageText text_;
    const void* context_;
    std::vector<Frame> stack_;
    std::vector<const Event*> pending_;
    std::vector<int> started_;
    Wait wait_ = Wait::none;
    int wait_frames_ = 0;
    std::optional<Transition> transition_;
    std::string error_;
    Fade fade_;
    std::array<Box, 5> boxes_{};
    bool boxes_on_ = false;
    std::map<int, unsigned> skipped_;
    unsigned executed_ = 0;
    int layer_ = 0, x_ = 0, y_ = 0;
    bool autorun_done_ = false;
    std::vector<int> region_active_;
};
} // namespace trainman::story
