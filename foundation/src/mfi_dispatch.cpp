#include "trainman/mfi_dispatch.hpp"
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>

namespace trainman::doja {
namespace {
std::uint64_t add(std::uint64_t left, std::uint64_t right) {
    if (right > std::numeric_limits<std::uint64_t>::max() - left) throw std::runtime_error("tick_overflow");
    return left + right;
}
struct Cursor { std::size_t index = 0; std::uint64_t due = 0; bool done = true; };
struct Slot {
    bool valid = false, active = false;
    int remaining = 0;
    std::uint64_t start = 0;
    std::vector<Cursor> snapshot;
};

MfiDispatch dispatch_tracks(const std::vector<MfiTrackEvents>& tracks, const DispatchLimits& limits) {
    std::vector<Cursor> cursors(tracks.size());
    for (std::size_t i = 0; i < tracks.size(); ++i)
        if (!tracks[i].events.empty()) cursors[i] = {0, tracks[i].events[0].raw_tick, false};
    std::array<Slot, 4> slots;
    MfiDispatch result;
    auto advance = [&](std::size_t track, std::uint64_t now) {
        auto& cursor = cursors[track];
        if (++cursor.index == tracks[track].events.size()) cursor.done = true;
        else cursor.due = add(now, tracks[track].events[cursor.index].delta);
    };
    while (true) {
        std::size_t selected = cursors.size();
        for (std::size_t i = 0; i < cursors.size(); ++i)
            if (!cursors[i].done && (selected == cursors.size() || cursors[i].due < cursors[selected].due)) selected = i;
        if (selected == cursors.size()) return result;
        if (result.events.size() >= limits.events) { result.stop_reason = "event_limit"; return result; }
        const auto now = cursors[selected].due;
        if (now > limits.max_tick) { result.stop_reason = "tick_limit"; return result; }
        const auto& event = tracks[selected].events[cursors[selected].index];
        result.end_tick = now;
        result.events.push_back({selected, cursors[selected].index, now});
        if (selected == 0 && event.kind == MfiEventKind::System && event.command == 0xdd) {
            auto& slot = slots[(event.value >> 6) & 3];
            const auto operation = event.value & 3;
            if (operation == 0) {
                advance(selected, now);
                slot.valid = true; slot.start = now; slot.snapshot = cursors;
                // A new bookmark replaces positions, not an already-active counter.
                for (auto& cursor : slot.snapshot) if (!cursor.done) cursor.due -= now;
                continue;
            }
            if (operation == 1 && slot.valid) {
                if (now == slot.start) { result.stop_reason = "zero_duration_loop"; return result; }
                if (!slot.active) {
                    const auto repeats = (event.value >> 2) & 15;
                    slot.remaining = repeats ? repeats : -1;
                    slot.active = true;
                } else if (slot.remaining > 0) --slot.remaining;
                if (slot.remaining == 0) {
                    slot.active = slot.valid = false; advance(selected, now);
                } else {
                    if (result.finite_rewinds + result.infinite_rewinds >= limits.rewinds) {
                        result.stop_reason = "rewind_limit"; return result;
                    }
                    if (slot.remaining < 0 && result.infinite_rewinds >= limits.infinite_rewinds) {
                        result.stop_reason = "infinite_preview_limit"; return result;
                    }
                    if (slot.remaining < 0) ++result.infinite_rewinds; else ++result.finite_rewinds;
                    cursors = slot.snapshot;
                    for (auto& cursor : cursors) if (!cursor.done) cursor.due = add(now, cursor.due);
                }
                continue;
            }
        }
        advance(selected, now);
    }
}

std::uint64_t convert_duration(std::uint64_t ticks, unsigned timebase, unsigned tempo) {
    constexpr std::uint64_t minute_us = 60000000;
    const auto divisor = std::uint64_t(timebase) * tempo;
    const auto quotient = ticks / divisor;
    if (quotient > std::numeric_limits<std::uint64_t>::max() / minute_us)
        throw std::runtime_error("mfi_time_overflow");
    const auto whole = quotient * minute_us;
    const auto fraction = (ticks % divisor) * minute_us / divisor;
    if (fraction > std::numeric_limits<std::uint64_t>::max() - whole)
        throw std::runtime_error("mfi_time_overflow");
    return whole + fraction;
}

std::uint64_t time_at(const MfiTempoPoint& point, std::uint64_t tick) {
    const auto duration = convert_duration(tick - point.tick, point.ticks_per_beat, point.beats_per_minute);
    if (duration > std::numeric_limits<std::uint64_t>::max() - point.microseconds)
        throw std::runtime_error("mfi_time_overflow");
    return point.microseconds + duration;
}

bool apply_tempo(const MfiEvent& event, MfiTempoPoint& point) {
    constexpr std::array<unsigned, 16> timebases{6, 12, 24, 48, 96, 192, 384, 0,
                                                15, 30, 60, 120, 240, 480, 960, 0};
    if (event.kind != MfiEventKind::System)
        return false;
    if (event.command >= 0xc0 && event.command <= 0xcf) {
        const auto timebase = timebases[event.command - 0xc0];
        if (!timebase)
            return false;
        point.ticks_per_beat = timebase;
        point.beats_per_minute = unsigned(std::max(20, event.value));
    } else if (event.command == 0xbc && event.value < 0x80) {
        const int adjusted = int(point.beats_per_minute) + event.value - 0x40;
        point.beats_per_minute = unsigned(std::clamp(adjusted, 20, 255));
    } else if (event.command == 0xbf) {
        point.beats_per_minute = 125;
    } else {
        return false;
    }
    return true;
}
} // namespace

MfiDispatch dispatch_mfi(const Bytes& bytes, const DispatchLimits& limits) {
    return dispatch_tracks(decode_mfi_events(bytes), limits);
}

MfiTimeline::MfiTimeline(MfiDispatch dispatch) : dispatch_(std::move(dispatch)) {}

std::uint64_t MfiTimeline::microseconds_at(std::uint64_t tick) const {
    if (tempo_points_.empty() || tick > dispatch_.end_tick)
        throw std::out_of_range("mfi_time_outside_dispatch");
    const auto next = std::upper_bound(tempo_points_.begin(), tempo_points_.end(), tick,
        [](std::uint64_t target, const MfiTempoPoint& point) { return target < point.tick; });
    return time_at(*std::prev(next), tick);
}

MfiTimeline time_mfi(const Bytes& bytes, const DispatchLimits& limits) {
    const auto tracks = decode_mfi_events(bytes);
    MfiTimeline result(dispatch_tracks(tracks, limits));
    for (const auto& dispatched : result.dispatch_.events) {
        if (dispatched.track != 0)
            continue;
        const auto& prior = result.tempo_points_.back();
        auto point = prior;
        if (!apply_tempo(tracks[0].events[dispatched.source_event], point))
            continue;
        point.tick = dispatched.tick;
        point.microseconds = time_at(prior, point.tick);
        if (point.tick == prior.tick)
            result.tempo_points_.back() = point;
        else
            result.tempo_points_.push_back(point);
    }
    // Reject a timeline whose tail cannot be represented before exposing it.
    result.microseconds_at(result.dispatch_.end_tick);
    return result;
}

std::vector<GateAction> NoteGates::advance(std::uint64_t tick) {
    if (tick < now_) throw std::runtime_error("gate_time_reversed");
    now_ = tick;
    std::vector<GateAction> actions;
    while (!active_.empty()) {
        const auto first = std::min_element(active_.begin(), active_.end(), [](const auto& a, const auto& b) {
            return a.second.end < b.second.end || (a.second.end == b.second.end && a.second.serial < b.second.serial);
        });
        if (first->second.end > tick) break;
        actions.push_back({false, first->second.end, first->first.first, first->first.second, first->second.velocity});
        active_.erase(first);
    }
    return actions;
}

std::vector<GateAction> NoteGates::note(std::uint64_t tick, unsigned channel, unsigned key,
    unsigned velocity, std::uint64_t gate) {
    if (channel >= 64 || key >= 256 || velocity >= 128) throw std::runtime_error("invalid_gate_identity");
    const auto end = add(tick, gate);
    auto actions = advance(tick);
    const auto identity = std::make_pair(channel, key);
    const auto existing = active_.find(identity);
    if (existing != active_.end()) existing->second.end = end;
    else {
        if (active_.size() >= capacity_) throw std::runtime_error("active_gate_limit");
        active_.emplace(identity, Active{end, serial_++, velocity});
        actions.push_back({true, tick, channel, key, velocity});
    }
    return actions;
}
} // namespace trainman::doja
