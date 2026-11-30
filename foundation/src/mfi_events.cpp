#include "trainman/mfi_events.hpp"

namespace trainman::doja {
namespace {
void need(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}
} // namespace

std::vector<MfiTrackEvents> decode_mfi_events(const Bytes& bytes, std::size_t event_limit) {
    const auto layout = read_mfi_layout(bytes);
    std::vector<MfiTrackEvents> result;
    std::size_t total_events = 0;
    for (const auto& track : layout.tracks) {
        MfiTrackEvents decoded;
        const auto start = track.first, end = start + track.second;
        std::size_t at = start;
        std::uint64_t tick = 0;
        std::uint32_t extended = 0;
        bool prefix_pending = false;
        auto byte = [&]() {
            need(at < end, "mfi_event_truncated");
            return bytes[at++];
        };
        while (at < end) {
            need(total_events < event_limit, "mfi_event_limit");
            ++total_events;
            MfiEvent event;
            event.delta = static_cast<std::uint32_t>(byte()) + extended;
            extended = 0; prefix_pending = false;
            event.status = byte();
            tick += event.delta; event.raw_tick = tick;
            bool terminal = false;
            if ((event.status & 0x3f) != 0x3f) {
                event.kind = MfiEventKind::Note;
                event.voice = event.status >> 6; event.pitch = event.status & 0x3f;
                event.gate = byte(); event.velocity = 63; event.octave = 0;
                need(layout.note_extra_bytes <= end - at, "mfi_note_extra_truncated");
                if (layout.note_extra_bytes) {
                    event.velocity = bytes[at] >> 2; event.octave = bytes[at] & 3;
                }
                at += layout.note_extra_bytes;
            } else {
                event.command = byte();
                if (event.status == 0xff && event.command >= 0x80 && event.command < 0xf0) {
                    event.kind = MfiEventKind::System;
                    event.value = byte();
                    if (event.command == 0xdc) {
                        extended = static_cast<std::uint32_t>(event.value) << 8;
                        prefix_pending = true;
                    }
                    terminal = event.command == 0xdf;
                } else {
                    event.kind = event.status == 0x7f ? MfiEventKind::Resource
                        : event.status == 0xff && event.command == 0xff ? MfiEventKind::Machine
                        : MfiEventKind::Reserved;
                    if (event.command >= 0xf0) {
                        const auto high = byte(); const auto low = byte();
                        event.payload_size = (static_cast<std::size_t>(high) << 8) | low;
                    } else event.payload_size = event.command < 0x80 ? 1 + layout.extended_body_bytes : 1;
                    need(event.payload_size <= end - at, "mfi_envelope_truncated");
                    const Bytes payload(bytes.begin() + at, bytes.begin() + at + event.payload_size);
                    event.payload_crc = crc32(payload);
                    at += event.payload_size;
                }
            }
            decoded.events.push_back(event);
            if (terminal) break;
        }
        // A declared prefix without a following event is rejected rather than
        // silently mistaken for a complete timeline.
        need(!prefix_pending, "mfi_dangling_delta_prefix");
        decoded.used_bytes = at - start; decoded.trailing_bytes = end - at;
        result.push_back(std::move(decoded));
    }
    return result;
}
} // namespace trainman::doja
