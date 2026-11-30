#pragma once
#include "trainman/mobile_import.hpp"
#include <array>

namespace trainman::doja {
struct MfiLayout {
    std::uint8_t major = 0, minor = 0;
    std::uint32_t version = 0;
    std::size_t header_chunks = 0;
    std::uint16_t note_extra_bytes = 0, extended_body_bytes = 0;
    // Track spans are relative to the original melody.
    std::vector<std::pair<std::size_t, std::size_t>> tracks;
};
struct SoundSlot {
    std::size_t offset = 0, size = 0;
    std::uint32_t crc = 0;
    MfiLayout layout;
};
using SoundBanks = std::array<std::vector<SoundSlot>, 3>;
MfiLayout read_mfi_layout(const Bytes&);
SoundBanks read_sound_banks(const Bytes&);
} // namespace trainman::doja
