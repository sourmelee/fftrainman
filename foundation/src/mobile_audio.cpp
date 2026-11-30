#include "trainman/mobile_audio.hpp"
#include <set>

namespace trainman::doja {
namespace {
void need(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}
std::uint32_t be(const Bytes& bytes, std::size_t at, unsigned count) {
    need(at <= bytes.size() && count <= bytes.size() - at, "audio_truncated");
    std::uint32_t value = 0;
    for (unsigned i = 0; i < count; ++i) value = (value << 8) | bytes[at + i];
    return value;
}
} // namespace

MfiLayout read_mfi_layout(const Bytes& bytes) {
    need(bytes.size() >= 13 && bytes.size() <= 4 * 1024 * 1024, "mfi_size_limit");
    need(be(bytes, 0, 4) == 0x6d656c6f && be(bytes, 4, 4) == bytes.size() - 8, "mfi_magic_or_length");
    const std::size_t header_size = be(bytes, 8, 2);
    need(header_size >= 3 && header_size <= bytes.size() - 10, "mfi_header_bounds");
    const auto header_end = 10 + header_size;
    const auto track_count = bytes[12];
    need(track_count > 0 && track_count <= 32, "mfi_track_limit");
    MfiLayout result;
    result.major = bytes[10]; result.minor = bytes[11];
    need(result.major == 1 && result.minor == 1, "mfi_type_unsupported");
    std::set<std::uint32_t> tags;
    std::size_t at = 13;
    bool version = false;
    while (at < header_end) {
        need(header_end - at >= 6, "mfi_info_header_truncated");
        const auto tag = be(bytes, at, 4);
        const std::size_t length = be(bytes, at + 4, 2);
        need(length <= header_end - at - 6, "mfi_info_bounds");
        need(tags.insert(tag).second && ++result.header_chunks <= 128, "mfi_duplicate_or_info_limit");
        if (tag == 0x76657273) {
            need(length == 4, "mfi_version_length");
            result.version = be(bytes, at + 6, 4);
            need(result.version == 0x30333031 || result.version == 0x30343030
                || result.version == 0x30353030, "mfi_version_unsupported");
            version = true;
        } else if (tag == 0x6e6f7465 || tag == 0x65787374) {
            need(length == 2, "mfi_event_header_length");
            const auto value = static_cast<std::uint16_t>(be(bytes, at + 6, 2));
            if (tag == 0x6e6f7465) result.note_extra_bytes = value;
            else result.extended_body_bytes = value;
        }
        at += 6 + length;
    }
    need(version, "mfi_version_missing");
    while (at < bytes.size()) {
        need(bytes.size() - at >= 8 && be(bytes, at, 4) == 0x74726163, "mfi_track_chunk_unsupported");
        const std::size_t length = be(bytes, at + 4, 4);
        need(length <= bytes.size() - at - 8 && result.tracks.size() < track_count, "mfi_track_bounds_or_count");
        result.tracks.emplace_back(at + 8, length);
        at += 8 + length;
    }
    need(result.tracks.size() == track_count, "mfi_track_count_mismatch");
    return result;
}

SoundBanks read_sound_banks(const Bytes& bytes) {
    need(bytes.size() >= 12 && bytes.size() <= 4 * 1024 * 1024, "sound_size_limit");
    const std::array<std::size_t, 4> offsets{be(bytes, 0, 4), be(bytes, 4, 4), be(bytes, 8, 4), bytes.size()};
    need(offsets[0] >= 12 && offsets[0] < offsets[1] && offsets[1] < offsets[2] && offsets[2] < offsets[3], "sound_bank_order");
    SoundBanks banks;
    std::size_t total_slots = 0;
    for (std::size_t bank = 0; bank < 3; ++bank) {
        const auto base = offsets[bank], end = offsets[bank + 1];
        need(base <= bytes.size() && end <= bytes.size() && end - base >= 6, "sound_bank_bounds");
        const std::size_t count = be(bytes, base, 2);
        need(count <= 4096 - total_slots && (count + 1) * 4 <= end - base - 2, "sound_slot_limit");
        total_slots += count;
        std::size_t previous = be(bytes, base + 2, 4);
        need(previous >= 2 + (count + 1) * 4 && previous <= end - base, "sound_table_overlap");
        for (std::size_t slot = 0; slot < count; ++slot) {
            const std::size_t next = be(bytes, base + 2 + (slot + 1) * 4, 4);
            need(next >= previous && next <= end - base, "sound_slot_bounds_or_order");
            SoundSlot item{base + previous, next - previous, 0, {}};
            if (item.size) {
                const Bytes melody(bytes.begin() + item.offset, bytes.begin() + item.offset + item.size);
                item.layout = read_mfi_layout(melody);
                item.crc = crc32(melody);
            }
            banks[bank].push_back(std::move(item));
            previous = next;
        }
    }
    return banks;
}
} // namespace trainman::doja
