#include "trainman/mfi_preview.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string_view>

namespace trainman::doja {
namespace {
constexpr std::size_t attack_frames = MfiPreview::sample_rate * 2 / 1000;
constexpr std::size_t release_frames = MfiPreview::sample_rate * 8 / 1000;
constexpr std::size_t max_voices = 64;
constexpr double turn = 6.283185307179586;
constexpr auto sustained = std::numeric_limits<std::size_t>::max();
constexpr std::uint64_t micros_per_second = 1000000;

double channel_gain(unsigned level) {
    return double(level) / mfi_full_channel_level;
}

double pitch_ratio(MfiPitch pitch) {
    return std::exp2(double(pitch.bend) * pitch.range / (8192 * 12));
}

struct Stereo {
    double left, right;
};

Stereo pan_gains(unsigned pan) {
    constexpr unsigned right_edge = 63;
    return {
        pan <= mfi_center_pan ? 1.0 : double(right_edge - pan) / (right_edge - mfi_center_pan),
        pan >= mfi_center_pan ? 1.0 : double(pan) / mfi_center_pan,
    };
}

std::int16_t to_pcm(double mix) {
    const double limited = mix / (1 + std::abs(mix));
    return static_cast<std::int16_t>(std::lround(limited * 32767));
}

struct ChannelPlayback {
    double gain = 1, pitch_ratio = 1;
    Stereo pan{1, 1};
};

struct Voice {
    unsigned channel, key;
    std::size_t start;
    double amplitude, step;
    bool percussion;
    std::size_t release = sustained;
    double phase = 0, release_level = 1;
    ChannelPlayback release_channel;
    double decay = 1;

    double attack_at(std::size_t frame) const {
        return std::min(1.0, double(frame - start) / attack_frames);
    }

    void release_at(std::size_t frame, ChannelPlayback channel_playback) {
        if (release != sustained)
            return;
        release_level = attack_at(frame);
        release_channel = channel_playback;
        release = frame;
    }

    bool finished(std::size_t frame) const {
        return release != sustained && (release_level == 0 || frame - release >= release_frames);
    }

    Stereo render(std::size_t frame, ChannelPlayback channel_playback) {
        const double envelope = release == sustained ? attack_at(frame)
            : release_level * (1.0 - double(frame - release) / release_frames);
        if (release != sustained)
            channel_playback = release_channel;
        double wave = std::sin(phase);
        if (percussion) {
            wave = (0.65 * wave + 0.35 * std::sin(2 * phase)) * decay;
            decay *= 0.9996;
        }
        phase += step * channel_playback.pitch_ratio;
        if (phase >= turn)
            phase -= turn;
        const auto tone = amplitude * envelope * wave * channel_playback.gain;
        return {tone * channel_playback.pan.left, tone * channel_playback.pan.right};
    }
};

std::size_t sample_from_us(std::uint64_t time_us) {
    constexpr auto safe_us = 30 * micros_per_second;
    return std::size_t(std::min(time_us, safe_us) * MfiPreview::sample_rate / micros_per_second);
}

void append_tag(Bytes& bytes, std::string_view tag) {
    bytes.insert(bytes.end(), tag.begin(), tag.end());
}

void append_little_endian(Bytes& bytes, std::uint32_t value, unsigned count) {
    for (unsigned i = 0; i < count; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
}
} // namespace

MfiPreview render_mfi_preview(const Bytes& data) {
    const auto plan = route_mfi_notes(data);
    constexpr auto last_event_frame = MfiPreview::frame_limit - release_frames;
    const auto plan_end = sample_from_us(plan.end_microseconds);
    const auto cutoff = std::min(plan_end, last_event_frame);
    MfiPreview preview;
    preview.plan_stop_reason = plan.stop_reason;
    preview.duration_capped = plan_end > cutoff;
    // The first recorded pan change is away from center.
    preview.stereo = !plan.pan_changes.empty() && sample_from_us(plan.pan_changes.front().microseconds) < cutoff;
    preview.samples.reserve((cutoff + release_frames) * preview.channel_count());

    std::vector<Voice> voices;
    voices.reserve(max_voices);
    std::size_t next = 0;
    std::size_t next_level = 0;
    std::size_t next_pitch = 0;
    std::size_t next_pan = 0;
    std::array<ChannelPlayback, 64> channels{};
    auto drop_finished = [&](std::size_t frame) {
        voices.erase(std::remove_if(voices.begin(), voices.end(), [&](const Voice& voice) {
            return voice.finished(frame);
        }), voices.end());
    };

    for (std::size_t frame = 0; frame < cutoff + release_frames; ++frame) {
        drop_finished(frame);
        if (frame == cutoff)
            for (auto& voice : voices)
                voice.release_at(frame, channels[voice.channel]);
        while (frame < cutoff && next_level < plan.level_changes.size() &&
               sample_from_us(plan.level_changes[next_level].microseconds) == frame) {
            const auto& change = plan.level_changes[next_level++];
            channels[change.channel].gain = channel_gain(change.level);
        }
        while (frame < cutoff && next_pitch < plan.pitch_changes.size() &&
               sample_from_us(plan.pitch_changes[next_pitch].microseconds) == frame) {
            const auto& change = plan.pitch_changes[next_pitch++];
            channels[change.channel].pitch_ratio = pitch_ratio(change.pitch);
        }
        while (frame < cutoff && next_pan < plan.pan_changes.size() &&
               sample_from_us(plan.pan_changes[next_pan].microseconds) == frame) {
            const auto& change = plan.pan_changes[next_pan++];
            channels[change.channel].pan = pan_gains(change.pan);
        }
        while (frame < cutoff && next < plan.actions.size() &&
               sample_from_us(plan.actions[next].microseconds) == frame) {
            const auto& action = plan.actions[next++];
            const auto& note = action.gate;
            if (!note.on) {
                const ChannelPlayback release{
                    channel_gain(action.release_level), pitch_ratio(action.release_pitch), pan_gains(action.release_pan)};
                for (auto& voice : voices)
                    if (voice.channel == note.channel && voice.key == note.key)
                        voice.release_at(frame, release);
            } else if (note.velocity) {
                drop_finished(frame);
                if (voices.size() == max_voices)
                    throw std::runtime_error("MFi tone preview exceeds the 64-voice limit.");
                // Equal temperament is a diagnostic convention for these native keys.
                const double frequency = 440.0 * std::exp2((double(note.key) - 69) / 12);
                voices.push_back({note.channel, note.key, frame, 0.2 * note.velocity / 127.0,
                                  turn * frequency / MfiPreview::sample_rate, action.patch.mode == 1});
            }
        }
        Stereo mixed{};
        for (auto& voice : voices) {
            const auto tone = voice.render(frame, channels[voice.channel]);
            mixed.left += tone.left;
            mixed.right += tone.right;
        }
        if (frame >= cutoff) {
            // End at zero even if a note was already partway through release at cutoff.
            const double fade = double(cutoff + release_frames - 1 - frame) / (release_frames - 1);
            mixed.left *= fade;
            mixed.right *= fade;
        }
        preview.samples.push_back(to_pcm(mixed.left));
        if (preview.stereo)
            preview.samples.push_back(to_pcm(mixed.right));
    }
    return preview;
}

void write_mfi_preview_wav(const std::filesystem::path& path, const MfiPreview& preview) {
    if (preview.samples.size() % preview.channel_count() != 0)
        throw std::invalid_argument("MFi preview contains an incomplete PCM frame.");
    if (preview.frame_count() > MfiPreview::frame_limit)
        throw std::invalid_argument("MFi preview exceeds the WAV duration limit.");
    const auto block_size = 2 * preview.channel_count();
    const auto data_size = static_cast<std::uint32_t>(2 * preview.samples.size());
    Bytes bytes;
    bytes.reserve(44 + data_size);
    append_tag(bytes, "RIFF");
    append_little_endian(bytes, 36 + data_size, 4);
    append_tag(bytes, "WAVEfmt ");
    append_little_endian(bytes, 16, 4);
    append_little_endian(bytes, 1, 2); // PCM
    append_little_endian(bytes, preview.channel_count(), 2);
    append_little_endian(bytes, MfiPreview::sample_rate, 4);
    append_little_endian(bytes, block_size * MfiPreview::sample_rate, 4);
    append_little_endian(bytes, block_size, 2);
    append_little_endian(bytes, 16, 2);
    append_tag(bytes, "data");
    append_little_endian(bytes, data_size, 4);
    for (auto sample : preview.samples)
        append_little_endian(bytes, static_cast<std::uint16_t>(sample), 2);

    std::FILE* file = nullptr;
#ifdef _WIN32
    _wfopen_s(&file, path.c_str(), L"wbx");
#else
    file = std::fopen(path.c_str(), "wbx");
#endif
    if (!file)
        throw std::runtime_error("Could not create WAV. Choose a new file in an existing folder.");
    const auto written = std::fwrite(bytes.data(), 1, bytes.size(), file);
    const auto close_result = std::fclose(file);
    if (written != bytes.size() || close_result != 0) {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
        throw std::runtime_error("Could not finish writing WAV.");
    }
}
} // namespace trainman::doja
