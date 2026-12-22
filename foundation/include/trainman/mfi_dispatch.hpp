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
    // The first infinite rewind: its tick and the index of the first event dispatched after it.
    // Past it the dispatcher's state repeats, so a player may jump from the preview's end (the
    // next infinite rewind) back to this point.
    std::size_t loop_event = static_cast<std::size_t>(-1);
    std::uint64_t loop_tick = 0;
};
MfiDispatch dispatch_mfi(const Bytes&, const DispatchLimits& = {});

struct MfiNotePlan;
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
    friend MfiNotePlan route_mfi_notes(const Bytes&, const DispatchLimits&);
    static MfiTimeline from_tracks(const std::vector<MfiTrackEvents>&, const DispatchLimits&);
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
    std::vector<GateAction> stop(std::uint64_t tick);
    std::vector<GateAction> note(std::uint64_t tick, unsigned channel, unsigned key,
        unsigned velocity, std::uint64_t gate);
    std::size_t active() const { return active_.size(); }
};

struct MfiPatch {
    unsigned mode = 0, bank = 0, program = 0;
};

inline constexpr unsigned mfi_full_channel_level = 63;
inline constexpr unsigned mfi_center_pan = 32;

struct MfiPitch {
    // Signed displacement from the center of the 14-bit bend scale.
    int bend = 0;
    unsigned range = 2;
};

struct MfiNoteAction {
    GateAction gate;
    std::uint64_t microseconds;
    // Snapshot on attack. Releases address the already active channel/key.
    MfiPatch patch;
    // Channel state at gate release, before subsequent controllers.
    unsigned release_level = mfi_full_channel_level;
    MfiPitch release_pitch;
    unsigned release_pan = mfi_center_pan;
};

struct MfiLevelChange {
    std::uint64_t tick, microseconds;
    unsigned channel, level;
};

struct MfiPitchChange {
    std::uint64_t tick, microseconds;
    unsigned channel;
    MfiPitch pitch;
};

struct MfiPanChange {
    std::uint64_t tick, microseconds;
    unsigned channel, pan;
};

struct MfiNotePlan {
    MfiTimeline timeline;
    std::vector<MfiNoteAction> actions;
    std::string stop_reason;
    std::uint64_t end_tick = 0, end_microseconds = 0;
    std::size_t open_gates = 0;
    std::vector<MfiLevelChange> level_changes;
    std::vector<MfiPitchChange> pitch_changes;
    std::vector<MfiPanChange> pan_changes;
    // Set when the stream loops forever (stop reason infinite_preview_limit): playing past
    // end_microseconds continues at loop_microseconds with the actions, level, pitch and pan
    // changes from these indices (the state at both points is the same).
    bool loops = false;
    std::uint64_t loop_microseconds = 0;
    std::size_t loop_action = 0, loop_level = 0, loop_pitch = 0, loop_pan = 0;
};

// Ordinary modes 0 and 1 only. A complete stream can drain ending gates at
// its final tempo. Bounded and unsupported streams expose outstanding gates.
MfiNotePlan route_mfi_notes(const Bytes&, const DispatchLimits& = {});
} // namespace trainman::doja
