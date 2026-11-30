#pragma once
#include "trainman/mobile_audio.hpp"

namespace trainman::doja {
enum class MfiEventKind { Note = 0, System = 1, Resource = 2, Reserved = 3, Machine = 4 };
struct MfiEvent {
    std::uint32_t delta = 0;
    std::uint64_t raw_tick = 0;
    MfiEventKind kind = MfiEventKind::Reserved;
    int status = -1, command = -1, value = -1;
    int voice = -1, pitch = -1, gate = -1, velocity = -1, octave = -1;
    std::size_t payload_size = 0;
    std::uint32_t payload_crc = 0;
};
struct MfiTrackEvents {
    std::vector<MfiEvent> events;
    std::size_t used_bytes = 0, trailing_bytes = 0;
};
// First-pass raw timeline only. No loop expansion, pitch mapping, gate scheduler,
// device command execution, tempo conversion or sound synthesis is implied.
std::vector<MfiTrackEvents> decode_mfi_events(const Bytes&, std::size_t event_limit = 65536);
} // namespace trainman::doja
