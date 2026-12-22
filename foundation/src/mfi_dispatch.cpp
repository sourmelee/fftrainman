#include "trainman/mfi_dispatch.hpp"
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <numeric>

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

struct ChannelPitch {
    int coarse = 32, fine = 32;
    unsigned range = MfiPitch{}.range;
    MfiPitch applied;

    MfiPitch pending() const {
        return {((coarse - 32) * 32 + (fine - 32)) * 8, range};
    }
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
                    if (slot.remaining < 0 && result.infinite_rewinds == 0) {
                        result.loop_event = result.events.size();
                        result.loop_tick = now;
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

MfiTimeline MfiTimeline::from_tracks(const std::vector<MfiTrackEvents>& tracks, const DispatchLimits& limits) {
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

MfiTimeline time_mfi(const Bytes& bytes, const DispatchLimits& limits) {
    return MfiTimeline::from_tracks(decode_mfi_events(bytes), limits);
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

std::vector<GateAction> NoteGates::stop(std::uint64_t tick) {
    auto actions = advance(tick);
    std::vector<decltype(active_)::value_type*> pending;
    for (auto& entry : active_)
        pending.push_back(&entry);
    std::sort(pending.begin(), pending.end(), [](const auto* a, const auto* b) {
        return a->second.serial < b->second.serial;
    });
    for (const auto* entry : pending)
        actions.push_back({false, tick, entry->first.first, entry->first.second, entry->second.velocity});
    active_.clear();
    return actions;
}

MfiNotePlan route_mfi_notes(const Bytes& bytes, const DispatchLimits& limits) {
    const auto tracks = decode_mfi_events(bytes);
    MfiNotePlan result{MfiTimeline::from_tracks(tracks, limits), {}, {}};
    const auto& dispatch = result.timeline.dispatch();
    result.stop_reason = dispatch.stop_reason;
    std::array<unsigned, 128> voice_map;
    std::iota(voice_map.begin(), voice_map.end(), 0u);
    std::array<MfiPatch, 64> patches{};
    std::array<unsigned, 64> levels;
    levels.fill(mfi_full_channel_level);
    std::array<ChannelPitch, 64> pitches{};
    std::array<unsigned, 64> pans;
    pans.fill(mfi_center_pan);
    NoteGates gates;
    const auto timestamp = [&](std::uint64_t tick) {
        if (tick <= dispatch.end_tick)
            return result.timeline.microseconds_at(tick);
        return time_at(result.timeline.tempo_points().back(), tick);
    };
    const auto emit = [&](const std::vector<GateAction>& actions) {
        for (const auto& action : actions) {
            const auto patch = action.on ? patches[action.channel] : MfiPatch{};
            const auto release_level = action.on ? mfi_full_channel_level : levels[action.channel];
            const auto release_pitch = action.on ? MfiPitch{} : pitches[action.channel].applied;
            const auto release_pan = action.on ? mfi_center_pan : pans[action.channel];
            result.actions.push_back({action, timestamp(action.tick), patch, release_level, release_pitch, release_pan});
            result.end_tick = std::max(result.end_tick, action.tick);
        }
    };
    const auto set_level = [&](std::uint64_t tick, unsigned channel, unsigned level) {
        if (levels[channel] == level)
            return;
        result.level_changes.push_back({tick, timestamp(tick), channel, level});
        levels[channel] = level;
    };
    const auto apply_pitch = [&](std::uint64_t tick, unsigned channel, MfiPitch pitch) {
        auto& current = pitches[channel].applied;
        if (pitch.bend == current.bend && pitch.range == current.range)
            return;
        result.pitch_changes.push_back({tick, timestamp(tick), channel, pitch});
        current = pitch;
    };
    const auto set_pan = [&](std::uint64_t tick, unsigned channel, unsigned pan) {
        if (pans[channel] == pan)
            return;
        result.pan_changes.push_back({tick, timestamp(tick), channel, pan});
        pans[channel] = pan;
    };
    for (std::size_t index = 0; index < dispatch.events.size(); ++index) {
        const auto& dispatched = dispatch.events[index];
        const auto tick = dispatched.tick;
        if (index == dispatch.loop_event) {
            result.loop_action = result.actions.size(); result.loop_level = result.level_changes.size();
            result.loop_pitch = result.pitch_changes.size(); result.loop_pan = result.pan_changes.size();
        }
        result.end_tick = tick;
        emit(gates.advance(tick));
        const auto& event = tracks[dispatched.track].events[dispatched.source_event];
        if (event.kind == MfiEventKind::Note) {
            const auto lane = dispatched.track * 4 + unsigned(event.voice);
            const auto channel = voice_map[lane];
            if (channel >= patches.size()) {
                result.stop_reason = "unmapped_note_channel";
                break;
            }
            constexpr std::array<int, 4> octave_shift{0, 12, -24, -12};
            const int base = patches[channel].mode == 1 ? 35 : 45;
            const auto key = unsigned(base + event.pitch + octave_shift[event.octave]);
            emit(gates.note(tick, channel, key, unsigned(event.velocity * 2), unsigned(event.gate)));
        } else if (event.kind == MfiEventKind::System) {
            const auto value = unsigned(event.value);
            const auto lane = dispatched.track * 4 + (value >> 6);
            switch (event.command) {
            case 0xe5:
                voice_map[lane] = value & 63;
                break;
            case 0xe0:
            case 0xe1:
                if (const auto channel = voice_map[lane]; channel < 16) {
                    if (event.command == 0xe0) patches[channel].program = value & 63;
                    else patches[channel].bank = value & 63;
                }
                break;
            case 0xe2:
            case 0xe6:
                if (const auto channel = voice_map[lane]; channel < 16) {
                    const auto payload = int(value & 63);
                    const auto level = event.command == 0xe2 ? payload
                        : std::clamp(int(levels[channel]) + payload - 32, 0, int(mfi_full_channel_level));
                    set_level(tick, channel, unsigned(level));
                }
                break;
            case 0xe3:
                if (const auto channel = voice_map[lane]; channel < 16)
                    set_pan(tick, channel, value & 63);
                break;
            case 0xe4:
            case 0xe7:
            case 0xe8:
            case 0xe9:
                if (const auto channel = voice_map[lane]; channel < 16) {
                    auto& pitch = pitches[channel];
                    const auto payload = int(value & 63);
                    if (event.command == 0xe7) {
                        if (payload <= 24)
                            pitch.range = unsigned(payload);
                    } else if (event.command == 0xe4) {
                        pitch.coarse = payload;
                        apply_pitch(tick, channel, pitch.pending());
                    } else {
                        pitch.fine = payload;
                        if (event.command == 0xe8)
                            apply_pitch(tick, channel, pitch.pending());
                    }
                }
                break;
            case 0xba:
                if (dispatched.track == 0 && value < 128) {
                    const auto mode = value & 7;
                    if (mode > 1)
                        result.stop_reason = "unsupported_note_mode";
                    else
                        patches[value >> 3].mode = mode;
                }
                break;
            case 0xbe:
                if (dispatched.track == 0 && value == 0)
                    emit(gates.stop(tick));
                break;
            case 0xbf:
                if (dispatched.track == 0) {
                    emit(gates.stop(tick));
                    std::iota(voice_map.begin(), voice_map.end(), 0u);
                    patches.fill(MfiPatch{});
                    for (unsigned channel = 0; channel < 16; ++channel) {
                        set_level(tick, channel, mfi_full_channel_level);
                        apply_pitch(tick, channel, MfiPitch{});
                        pitches[channel] = {};
                        set_pan(tick, channel, mfi_center_pan);
                    }
                }
                break;
            }
            if (result.stop_reason == "unsupported_note_mode")
                break;
        }
    }
    if (result.stop_reason == "complete") {
        const auto remaining = add(result.end_tick, std::min<std::uint64_t>(255, limits.max_tick - result.end_tick));
        emit(gates.advance(remaining));
        if (gates.active())
            result.stop_reason = "gate_tick_limit";
    }
    result.open_gates = gates.active();
    result.end_microseconds = timestamp(result.end_tick);
    if (result.stop_reason == "infinite_preview_limit" && dispatch.loop_event != static_cast<std::size_t>(-1)) {
        if (dispatch.loop_event >= dispatch.events.size()) {   // the rewind was the last event
            result.loop_action = result.actions.size(); result.loop_level = result.level_changes.size();
            result.loop_pitch = result.pitch_changes.size(); result.loop_pan = result.pan_changes.size();
        }
        result.loops = result.end_microseconds > timestamp(dispatch.loop_tick);
        result.loop_microseconds = timestamp(dispatch.loop_tick);
    }
    return result;
}
} // namespace trainman::doja
