#include "trainman/story.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace trainman::story {
namespace {
using doja::Bytes;
using field::EventState;
using doja::assets::fail;
[[noreturn]] void reject(const std::string& reason) { throw std::runtime_error(reason); }
int s16(const Bytes& b, std::size_t p) {
    if (p + 2 > b.size()) reject("story_command_truncated");
    const unsigned v = unsigned(b[p]) * 256 + b[p + 1];
    return v >= 32768 ? int(v) - 65536 : int(v);
}
std::int32_t s32(const Bytes& b, std::size_t p) {
    if (p + 4 > b.size()) reject("story_command_truncated");
    std::uint32_t v = 0;
    for (unsigned i = 0; i < 4; ++i) v = v * 256 + b[p + i];
    return std::int32_t(v);
}
std::int32_t wrap(std::int64_t v) { return std::int32_t(std::uint32_t(std::uint64_t(v))); }
std::int32_t java_div(std::int32_t a, std::int32_t b) {
    if (a == INT32_MIN && b == -1) return a;
    return a / b;
}
std::int32_t calculate(std::int32_t a, int op, std::int32_t b) {
    switch (op) {
    case 0: return b;
    case 1: return wrap(std::int64_t(a) + b);
    case 2: return wrap(std::int64_t(a) - b);
    case 3: return wrap(std::int64_t(a) * b);
    case 4: return b ? java_div(a, b) : 0;
    case 5: return (b && !(a == INT32_MIN && b == -1)) ? a % b : 0;
    case 6: return a & b;
    case 7: return a | b;
    case 8: return a ^ b;
    default: return 0;
    }
}
bool compare(std::int32_t a, int op, std::int32_t b) {
    switch (op) {
    case 0: return a == b; case 1: return a != b; case 2: return a > b;
    case 3: return a < b; case 4: return a >= b; case 5: return a <= b;
    case 6: return (a & b) != 0; case 7: return (a | b) != 0; case 8: return (a ^ b) != 0;
    default: return false;
    }
}
int indirect(const EventState& st, bool on, int value) { return on ? st.variable(2, value) : value; }
// class_10.method_407 for the targets the runner models (events.py / field_vm.get_reference).
std::int32_t reference(const EventState& st, std::int32_t map_flags, int target, int p2, int k, int i) {
    switch (target) {
    case 0: if (i < 0 || i > 9) reject("story_constant_index"); return i;
    case 1: return st.flag(k, i) ? 1 : 0;
    case 2: return i != 0 ? 1 : 0;
    case 3: return st.variable(k, i);
    case 9: case 10: return i;
    case 17:                                  // method_402: map-flag queries only (k=1)
        if (k == 1 && i == 0) return (map_flags & 2048) ? 1 : 0;
        if (k == 1 && i == 1) return (map_flags & 256) ? 1 : 0;
        reject("story_unsupported_state_query_" + std::to_string(k) + "_" + std::to_string(i));
    case 16: return wrap(std::int64_t(k) | (std::int64_t(i) << 8) | (std::int64_t(p2) << 20));
    default: reject("story_unsupported_reference_" + std::to_string(target));
    }
}
std::size_t expected_size(const Bytes& c) {
    if (c.empty()) reject("story_empty_command");
    switch (c[0]) {
    case 0x01: return 21; case 0x03: return 17; case 0x04: return 8; case 0x21: return 3;
    case 0x25: return 15; case 0x26: return 2; case 0x27: return 11; case 0x2a: return 9;
    case 0x32: return 2; case 0x34: return 4; case 0x35: return 4; case 0x36: return 4;
    case 0x37: return 1; case 0x3d: return 26; case 0x3f: return 3; case 0x41: return 12;
    case 0x57: return 1; case 0x5a: return 9; case 0x5e: return 10; case 0x66: return 7;
    case 0x67: return 5;
    case 0x6b: if (c.size() < 3) reject("story_command_truncated"); return 3 + 6 * std::size_t(c[2]);
    default: reject("story_unsupported_opcode_" + std::to_string(c[0]));
    }
}
} // namespace

Program load_program(const doja::assets::Chapter& chapter, int map_id) {
    using namespace doja::assets;
    Program program;
    program.map_id = map_id;
    auto read = [&](int id, std::vector<Event>& out) {
        const Bytes record = map_bytes(chapter, id);
        if (record.empty()) return false;
        const MapRecord map = parse_map(record);
        if (id == map_id) { program.entry = map.entry; program.map_flags = map.flags; }
        for (const auto& npc : map.npcs) {
            Event event;
            event.record = npc.record;
            event.id = std::int16_t(npc.record[0] << 8 | npc.record[1]);
            event.kind = npc.record[8];
            event.commands = npc.commands;
            out.push_back(std::move(event));
        }
        return true;
    };
    if (!read(map_id, program.map_events)) reject("story_map_missing");
    const Bytes constants = chapter.section(18);
    if (constants.size() < 142) reject("story_constants_short");
    const int common = std::int16_t(constants[140] << 8 | constants[141]);
    if (!read(common, program.common_events)) reject("story_common_events_missing");
    return program;
}

Messages load_messages(const doja::assets::Chapter& chapter) {
    Messages m;
    m.field = doja::assets::field_names(chapter);
    m.members = doja::assets::chara_set_members(chapter.require("chara_set.dat"));
    return m;
}
std::string message_text(int id, const void* context) {
    const auto& m = *static_cast<const Messages*>(context);
    if (id < 0 || std::size_t(id) >= m.field.size()) return std::string();
    std::string text = m.field[std::size_t(id)].first;
    if (!doja::assets::has_tags(text)) return text;
    auto resolve = [](const std::string& tag, long n, const void* ctx) -> std::string {
        const auto& members = static_cast<const Messages*>(ctx)->members;
        if (tag == "cha" && n >= 0 && std::size_t(n) < members.size()) return members[std::size_t(n)].name;
        return std::string();
    };
    try { return doja::assets::expand_tags(text, resolve, &m); } catch (const std::exception&) { return std::string(); }
}

Runner::Runner(const Program& program, MessageText text, const void* context)
    : program_(program), text_(text), context_(context) {}

const Event* Runner::find(int id) const {
    for (const auto& e : program_.map_events) if (e.id == id) return &e;
    for (const auto& e : program_.common_events) if (e.id == id) return &e;
    return nullptr;
}
bool Runner::appears(const Event& event) const {
    static const std::size_t sizes[6] = {4, 4, 8, 2, 2, 5};
    const auto& r = event.record;
    std::size_t p = 9;
    for (unsigned group = 0; group < 6; ++group) {
        const bool on = r[p++] != 0;
        if (on) {
            Bytes b(r.begin(), r.end());
            bool ok = true;
            if (group == 0 || group == 1) ok = state.flag(r[p], s16(b, p + 1)) == (r[p + 3] != 0);
            else if (group == 2) ok = compare(state.variable(r[p], s16(b, p + 1)), r[p + 7], s32(b, p + 3));
            else reject("story_unsupported_appear_condition_" + std::to_string(group));
            if (!ok) return false;
        }
        p += sizes[group];
    }
    return true;
}
void Runner::fail(const std::string& reason) { if (error_.empty()) error_ = reason; stack_.clear(); wait_ = Wait::none; }

void Runner::start(const Event& event, std::size_t entry, bool call) {
    if (entry > event.commands.size()) reject("story_entry_out_of_range");
    (void)call;
    stack_.push_back({&event, entry});
}
void Runner::enter(int layer, int x, int y) {
    layer_ = layer; x_ = x; y_ = y;
    started_.clear();
    autorun_done_ = false;
}
std::uint32_t Runner::fade_argb(int* alpha) const {
    int a = 0;
    std::uint32_t colour = 0;
    if (fade_.state != 0 && fade_.frames > 0) {
        if (fade_.type == 0) { colour = fade_.argb & 0xFFFFFFu; a = int((std::int64_t(fade_.argb >> 24) * fade_.count) / fade_.frames); }
        else { colour = fade_.type == 2 ? 0xFFFFFFu : 0u; a = int((std::int64_t(255) * fade_.count) / fade_.frames); }
    }
    if (alpha) *alpha = std::clamp(a, 0, 255);
    return colour;
}
void Runner::update_fade() {
    Fade& f = fade_;
    if (f.state == 0 && f.next == 0) return;
    f.state = f.next;
    if (f.state == 1) f.next = 2;
    else if (f.state == 2) {
        if (f.direction == 0) { if (++f.count >= f.frames) { f.count = f.frames; f.next = 3; } }
        else if (--f.count <= 0) f = Fade{};
    }
}
// sentence.py move(): the boxes' share of one field update.
void Runner::update_boxes(bool key) {
    if (!boxes_on_) return;
    bool idle = true;
    for (auto& box : boxes_) {
        auto& v = box.w;
        if (v[0] == 0) continue;
        if (v[0] != v[1]) { v[2] = 0; v[0] = v[1]; }
        idle = false;
        ++v[2];
        if (v[0] == 1) { if (v[2] == v[4]) v[1] = 2; }
        else if (v[0] == 2) {
            if (v[16] & 2) { if (key) v[1] = (v[16] & 4) ? 3 : 0; }
            else if (v[2] == v[5]) v[1] = (v[16] & 4) ? 3 : 0;
        } else if (v[0] == 3) { if (v[2] == v[6]) v[1] = 0; }
    }
    if (idle) { for (auto& box : boxes_) box = Box{}; boxes_on_ = false; }
}

void Runner::step() {
    Frame& frame = stack_.back();
    const Event& event = *frame.event;
    if (frame.pc >= event.commands.size()) { stack_.pop_back(); return; }
    const Bytes& c = event.commands[frame.pc++];
    if (c.size() != expected_size(c)) reject("story_bad_command_length");
    ++executed_;
    static const bool trace = std::getenv("TRAINMAN_STORY_TRACE") != nullptr;   // diagnostic for verify_story.py
    if (trace) std::fprintf(stderr, "ev%d pc%zu op%02x len%zu\n", event.id, frame.pc - 1, c[0], c.size());
    auto jump = [&](int target) {
        if (target < 0 || std::size_t(target) > event.commands.size()) reject("story_jump_out_of_range");
        frame.pc = std::size_t(target);
    };
    switch (c[0]) {
    case 0x01: {                                                  // ScriptSentence: sentence.setup
        for (auto& box : boxes_) {
            auto& v = box.w;
            if (v[0] != 0) continue;
            v[4] = c[3]; v[5] = c[4]; v[7] = c[5]; v[8] = c[6]; v[9] = c[7]; v[10] = c[8];
            v[11] = s16(c, 9); v[12] = c[11]; v[13] = s16(c, 12);
            const bool flag = c[14] != 0;
            v[14] = c[15] << 16 | c[16] << 8 | c[17];
            v[15] = c[18] << 16 | c[19] << 8 | c[20];
            const std::string text = text_ ? text_(s16(c, 1), context_) : std::string();
            box.lines.clear();
            std::size_t start = 0;
            for (;;) {
                const auto end = text.find('\n', start);
                box.lines.push_back(text.substr(start, end == std::string::npos ? std::string::npos : end - start));
                if (end == std::string::npos) break;
                start = end + 1;
            }
            v[3] = int(box.lines.size());
            if (v[7] == 2 && v[3] == 0) reject("story_sentence_without_lines");
            v[6] = v[7] != 2 ? v[4] : v[4] / v[3];
            v[16] = int(flag) | (v[5] == 0 ? 2 : 0) | (v[6] > 0 ? 4 : 0);
            v[0] = v[4] > 0 ? 1 : 2;
            v[2] = 0; v[1] = v[0];
            boxes_on_ = true;
            break;
        }
        boxes_on_ = true;
        if (c[14] != 0) wait_ = Wait::boxes;
        break;
    }
    case 0x03: {
        const int target = c[1];
        int vals[6];
        std::size_t p = 3;
        for (unsigned k = 0; k < 6; ++k) {
            const int raw = k == 5 ? s32(c, p) : s16(c, p);
            p += k == 5 ? 4 : 2;
            vals[k] = indirect(state, (c[2] & (1u << k)) != 0, raw);
        }
        const auto left = state.variable(vals[0], vals[1]);
        const auto right = reference(state, program_.map_flags, target, vals[3], vals[4], vals[5]);
        state.set_variable(vals[0], vals[1], calculate(left, vals[2], right));
        break;
    }
    case 0x04: {
        int v[3];
        for (unsigned i = 0; i < 3; ++i) v[i] = indirect(state, (c[1] & (1u << i)) != 0, s16(c, 2 + 2 * i));
        state.control_flag(v[0], v[1], v[2]);
        break;
    }
    case 0x2a: {                                                  // SetFade: field_screen.fade_start
        Fade f;
        f.state = f.next = 1;
        f.direction = c[1]; f.type = c[2];
        f.argb = std::uint32_t(c[6]) << 24 | std::uint32_t(c[3]) << 16 | std::uint32_t(c[4]) << 8 | c[5];
        f.frames = c[7];
        f.count = f.direction == 1 ? f.frames : 0;
        if (f.type == 1) ++skipped_[0x2a01];                      // shutter drawn as a black fade
        fade_ = f;
        if (c[8] != 0) wait_ = Wait::fade;
        break;
    }
    case 0x32: wait_ = Wait::frames; wait_frames_ = c[1]; break;
    case 0x67: wait_ = Wait::key_frames; wait_frames_ = std::max(0, s32(c, 1)); break;
    case 0x3d: {
        int refs[2][4];
        unsigned bit = 0;
        std::size_t p = 2;
        for (unsigned r = 0; r < 2; ++r) {
            refs[r][0] = c[p + 1]; p += 2;
            for (unsigned i = 1; i < 4; ++i) {
                const int raw = i == 3 ? s32(c, p) : s16(c, p);
                refs[r][i] = indirect(state, (c[1] & (1u << bit++)) != 0, raw);
                p += i == 3 ? 4 : 2;
            }
        }
        const auto left = reference(state, program_.map_flags, refs[0][0], refs[0][1], refs[0][2], refs[0][3]);
        const auto right = reference(state, program_.map_flags, refs[1][0], refs[1][1], refs[1][2], refs[1][3]);
        const int op = indirect(state, (c[1] & (1u << 6)) != 0, s16(c, 22));
        if (!compare(left, op, right)) jump(s16(c, 24));
        break;
    }
    case 0x3f: jump(s16(c, 1)); break;
    case 0x41: {                                                  // MapChange
        int v[5];
        for (unsigned i = 0; i < 5; ++i) v[i] = indirect(state, (c[1] & (1u << i)) != 0, s16(c, 2 + 2 * i));
        transition_ = Transition{v[0], v[1], v[2], v[3], v[4]};
        stack_.clear();
        break;
    }
    case 0x57: stack_.pop_back(); break;
    case 0x66: {                                                  // CallEvent(event id, entry)
        const int id = indirect(state, (c[2] & 1u) != 0, s16(c, 3));
        const int entry = indirect(state, (c[2] & 2u) != 0, s16(c, 5));
        const Event* callee = find(id);
        if (!callee || entry < 0) reject("story_call_target_" + std::to_string(id));
        if (stack_.size() >= 16) reject("story_call_depth");
        start(*callee, std::size_t(entry), true);
        break;
    }
    case 0x6b:
        for (unsigned i = 0; i < c[2]; ++i) state.set_variable(c[1], s16(c, 3 + 6 * i), s32(c, 5 + 6 * i));
        break;
    // Presentation, audio and NPC-appearance commands this runner does not draw or play.
    case 0x21: case 0x25: case 0x26: case 0x27: case 0x34: case 0x35: case 0x36: case 0x37:
    case 0x5a: case 0x5e:
        ++skipped_[c[0]];
        break;
    default: reject("story_unsupported_opcode_" + std::to_string(c[0]));
    }
}
void Runner::run() {
    unsigned budget = 0;
    while (!stack_.empty() && wait_ == Wait::none && !transition_) {
        if (++budget > 4096) reject("story_command_budget");
        step();
    }
}
void Runner::tick(bool key) {
    if (transition_ || !error_.empty()) return;
    try {
        update_fade();
        update_boxes(key);
        switch (wait_) {
        case Wait::frames: if (wait_frames_ == 0 || --wait_frames_ == 0) wait_ = Wait::none; break;
        case Wait::key_frames: if (key || wait_frames_ == 0 || --wait_frames_ == 0) wait_ = Wait::none; break;
        case Wait::fade: if (fade_.state == 0 || fade_.state == 3 || (fade_.state == 2 && fade_.next == 3)) wait_ = Wait::none; break;
        case Wait::boxes: if (!boxes_on_) wait_ = Wait::none; break;
        case Wait::none: break;
        }
        if (stack_.empty() && wait_ == Wait::none) {
            // Appear-conditioned map events: automatic ones (kinds 4, 5) once, regions (kind 7) while
            // the player stands inside them. Each event runs at most once per map entry (LOW).
            for (const auto& event : program_.map_events) {
                if (std::find(started_.begin(), started_.end(), event.id) != started_.end()) continue;
                bool go = false;
                if (event.kind == 4 || event.kind == 5) go = appears(event);
                else if (event.kind == 7) {
                    const int x0 = event.record[2], y0 = event.record[3];
                    go = event.record[46] == layer_ && x_ >= x0 && x_ < x0 + event.record[4] &&
                         y_ >= y0 && y_ < y0 + event.record[5] && appears(event);
                }
                if (!go) continue;
                started_.push_back(event.id);
                start(event, event.kind == 5 ? 1 : 0, false);
                break;
            }
        }
        run();
    } catch (const std::exception& e) { fail(e.what()); }
}
} // namespace trainman::story
