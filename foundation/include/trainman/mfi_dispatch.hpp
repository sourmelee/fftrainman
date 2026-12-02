#pragma once
#include "trainman/mfi_events.hpp"
#include <map>

namespace trainman::doja {
struct DispatchLimits {
    std::size_t events = 131072, rewinds = 256, infinite_rewinds = 1;
    std::uint64_t max_tick = 1ULL << 40;
};
struct DispatchedEvent { std::size_t track, source_event; std::uint64_t tick; };
struct MfiDispatch {
    std::vector<DispatchedEvent> events;
    std::string stop_reason = "complete";
    std::size_t finite_rewinds = 0, infinite_rewinds = 0;
    std::uint64_t end_tick = 0;
};
MfiDispatch dispatch_mfi(const Bytes&, const DispatchLimits& = {});

struct MfiTempoPoint {
    std::uint64_t tick = 0, microseconds = 0;
    unsigned ticks_per_beat = 48, beats_per_minute = 125;
};

class MfiTimeline {
public:
    const MfiDispatch& dispatch() const { return dispatch_; }
    const std::vector<MfiTempoPoint>& tempo_points() const { return tempo_points_; }
    // Valid only through the last emitted tick, including for partial dispatches.
    std::uint64_t microseconds_at(std::uint64_t tick) const;
private:
    explicit MfiTimeline(MfiDispatch dispatch);
    friend MfiTimeline time_mfi(const Bytes&, const DispatchLimits&);
    MfiDispatch dispatch_;
    std::vector<MfiTempoPoint> tempo_points_{MfiTempoPoint{}};
};

MfiTimeline time_mfi(const Bytes&, const DispatchLimits& = {});

struct GateAction {
    bool on;
    std::uint64_t tick;
    unsigned channel, key, velocity;
};
// Operates on already-resolved channel/key identities. MFi voice mapping, patch
// modes, suppression and instruments must be resolved separately by the caller.
class NoteGates {
    struct Active { std::uint64_t end, serial; unsigned velocity; };
    std::map<std::pair<unsigned, unsigned>, Active> active_;
    std::size_t capacity_;
    std::uint64_t now_ = 0, serial_ = 0;
public:
    explicit NoteGates(std::size_t capacity = 256) : capacity_(capacity) {}
    std::vector<GateAction> advance(std::uint64_t tick);
    std::vector<GateAction> note(std::uint64_t tick, unsigned channel, unsigned key,
        unsigned velocity, std::uint64_t gate);
    std::size_t active() const { return active_.size(); }
};
} // namespace trainman::doja
