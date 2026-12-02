#pragma once

#include "trainman/mfi_dispatch.hpp"

namespace trainman::doja {

struct MfiPreview {
    static constexpr unsigned sample_rate = 48000;
    static constexpr std::size_t sample_limit = 30 * sample_rate;
    std::vector<std::int16_t> samples;
    std::string plan_stop_reason;
    bool duration_capped = false;
};

// Diagnostic tones for an ordinary-note timeline. No instrument bank is used.
MfiPreview render_mfi_preview(const Bytes&);
void write_mfi_preview_wav(const std::filesystem::path&, const MfiPreview&);

} // namespace trainman::doja
