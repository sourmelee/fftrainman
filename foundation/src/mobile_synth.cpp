// Streaming playback of snd.dat melodies (see mobile_synth.hpp for what is and is not original).
#include "trainman/mobile_synth.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace trainman::msynth {
namespace {

constexpr double kTwoPi = 6.283185307179586;
constexpr int kTable = 4096;
const std::array<float, kTable + 1>& sine_table() {
    static const auto t = [] {
        std::array<float, kTable + 1> a{};
        for (int i = 0; i <= kTable; ++i) a[std::size_t(i)] = float(std::sin(kTwoPi * i / kTable));
        return a;
    }();
    return t;
}
inline float sine(double phase) {                // phase in turns
    const double p = (phase - std::floor(phase)) * kTable;
    const int i = int(p);
    const float f = float(p - i);
    const auto& t = sine_table();
    return t[std::size_t(i)] + (t[std::size_t(i) + 1] - t[std::size_t(i)]) * f;
}
inline double coefficient(double seconds) { return seconds <= 0 ? 0.0 : std::exp(-1.0 / (seconds * sample_rate)); }

// A two-operator FM patch: modulator ratio, carrier ratio, modulation index with its decay
// (time constant, sustained fraction), the amplitude envelope (attack, decay time constant,
// sustain level, release time constant) and a level trim.
struct Patch {
    double mod, car, index, index_tau, index_sus, attack, decay, sustain, release, level;
    double pulse = 0, duty = 0.5;
};

// Two-sample polynomial correction on both pulse edges. Center the waveform
// even at narrow duty cycles and fade its contribution out near Nyquist.
inline double edge(double phase, double step) {
    if (phase < step) { const double x = phase / step - 1; return -x * x; }
    if (phase > 1 - step) { const double x = (phase - 1) / step + 1; return x * x; }
    return 0;
}
inline double pulse(double phase, double step, double duty) {
    const double shifted = phase < duty ? phase + 1 - duty : phase - duty;
    return (phase < duty ? 1.0 : 0.0) - duty + 0.5 * (edge(phase, step) - edge(shifted, step));
}

// General MIDI families (program >> 3); approximations, not the handset's voices.
constexpr Patch kFamilies[16] = {
    {1.0, 1.0, 1.8, 0.40, 0.20, 0.002, 1.20, 0.25, 0.25, 1.0},   // piano
    {3.5, 1.0, 2.0, 0.15, 0.00, 0.001, 0.60, 0.00, 0.30, 0.9},   // chromatic percussion
    {2.0, 1.0, 0.8, 9.00, 1.00, 0.010, 9.00, 1.00, 0.08, 0.7},   // organ
    {1.0, 1.0, 2.2, 0.20, 0.10, 0.002, 0.90, 0.10, 0.20, 1.0},   // guitar
    {1.0, 1.0, 1.5, 0.25, 0.30, 0.003, 0.80, 0.30, 0.10, 1.2},   // bass
    {1.0, 1.0, 1.2, 1.00, 0.80, 0.080, 9.00, 1.00, 0.25, 0.8},   // strings
    {1.0, 1.0, 1.0, 1.00, 0.90, 0.120, 9.00, 1.00, 0.35, 0.8},   // ensemble
    {1.0, 1.0, 3.0, 0.10, 0.60, 0.040, 0.30, 0.80, 0.12, 0.8},   // brass
    {2.0, 1.0, 1.5, 0.30, 0.80, 0.030, 9.00, 0.90, 0.08, 0.8},   // reed
    {1.0, 1.0, 0.4, 0.20, 0.80, 0.050, 9.00, 0.90, 0.10, 0.9},   // pipe
    {1.0, 1.0, 2.5, 9.00, 1.00, 0.005, 9.00, 1.00, 0.05, 0.7},   // synth lead
    {1.0, 1.0, 0.8, 2.00, 0.80, 0.300, 9.00, 1.00, 0.60, 0.7},   // synth pad
    {3.5, 1.0, 2.0, 1.00, 0.50, 0.050, 1.00, 0.50, 0.50, 0.7},   // synth effects
    {3.0, 1.0, 2.0, 0.15, 0.00, 0.002, 0.80, 0.00, 0.20, 0.9},   // ethnic
    {1.4, 1.0, 3.0, 0.05, 0.00, 0.001, 0.25, 0.00, 0.10, 1.0},   // percussive
    {7.1, 1.0, 6.0, 0.50, 0.30, 0.010, 0.50, 0.30, 0.30, 0.6},   // sound effects
};
Patch patch_for(unsigned program) {
    switch (program) {
    case 80: return {2, 1, 0.32, 0.07, 0.20, 0.002, 0.14, 0.80, 0.024, 0.82, 0.86, 0.50};
    case 81: return {1, 1, 1.25, 0.09, 0.58, 0.003, 0.18, 0.76, 0.033, 0.82, 0.65, 0.25};
    case 38: case 39: return {2, 1, 0.9, 0.06, 0.08, 0.002, 0.18, 0.67, 0.028, 1.08, 0.46, 0.50};
    case 45: return {1.0, 1.0, 1.0, 0.10, 0.00, 0.002, 0.30, 0.00, 0.10, 1.0};   // pizzicato strings
    case 46: return {1.0, 1.0, 1.5, 0.10, 0.00, 0.001, 1.00, 0.00, 0.40, 1.0};   // harp
    case 47: return {1.5, 1.0, 2.0, 0.10, 0.00, 0.002, 0.70, 0.00, 0.50, 1.3};   // timpani
    case 52: case 53: case 54: return {1.0, 1.0, 0.5, 2.0, 0.8, 0.150, 9.0, 1.0, 0.40, 0.8};   // voices
    default: {
        const unsigned family = (program & 127) >> 3;
        Patch p = kFamilies[family];
        // Blend a chip oscillator into sustained pitched families only.
        // Percussion, effect voices and their noise generator are unchanged.
        switch (family) {
        case 2: p.pulse = 0.40; break;
        case 4: p.pulse = 0.26; p.release = 0.045; break;
        case 5: case 6: p.pulse = 0.18; p.duty = 0.375; p.attack = 0.036; break;
        case 7: p.pulse = 0.34; p.duty = 0.25; p.attack = 0.012; break;
        case 8: case 9: p.pulse = 0.25; p.attack = 0.012; break;
        case 10: p.pulse = 0.52; p.duty = 0.375; break;
        default: break;
        }
        return p;
    }
    }
}
// GM program from the MFi patch (independent MLD players: bank >= 2 → program | (bank & 1) << 6;
// banks 0 / 1 use a six-entry table).
unsigned gm_program(const doja::MfiPatch& p) {
    static constexpr unsigned low[6] = {0, 9, 16, 24, 13, 74};
    const unsigned program = p.program & 63, bank = p.bank & 63;
    if (bank < 2) return program < 6 ? low[program] : 0;
    return program | (bank & 1) << 6;
}

enum class Drum { none, kick, snare, hat_closed, hat_open, tom, crash, ride, clap, other };
Drum drum_for(unsigned key) {
    switch (key) {
    case 35: case 36: return Drum::kick;
    case 37: case 38: case 40: return Drum::snare;
    case 39: return Drum::clap;
    case 42: case 44: return Drum::hat_closed;
    case 46: return Drum::hat_open;
    case 41: case 43: case 45: case 47: case 48: case 50: return Drum::tom;
    case 49: case 52: case 55: case 57: return Drum::crash;
    case 51: case 53: case 59: return Drum::ride;
    default: return Drum::other;
    }
}

inline std::uint64_t to_sample(std::uint64_t us) { return us * sample_rate / 1000000; }

}  // namespace

struct Voice {
    unsigned channel = 0, key = 0;
    Patch patch{};
    Drum drum = Drum::none;
    double freq = 440, car_phase = 0, mod_phase = 0, amp = 0, gain = 0;
    double t = 0;                 // seconds since the attack
    double level = 0;             // envelope
    int stage = 0;                // 0 attack, 1 decay / sustain, 2 release
    double decay_c = 0, release_c = 0, index_c = 0, transient = 1;
    double hp = 0, last = 0;      // drum noise high-pass
    bool done() const { return stage == 2 && level < 1e-3; }   // -60 dB
};

// ---- bank ------------------------------------------------------------------------------

Bank::Bank(const doja::Bytes& snd) : data_(snd), banks_(doja::read_sound_banks(snd)) {
    for (int b = 0; b < 3; ++b) cache_[b].resize(banks_[std::size_t(b)].size());
}
int Bank::slots(int bank) const { return bank >= 0 && bank < 3 ? int(banks_[std::size_t(bank)].size()) : 0; }
bool Bank::has(int bank, int slot) const {
    return slot >= 0 && slot < slots(bank) && banks_[std::size_t(bank)][std::size_t(slot)].size > 0;
}
std::shared_ptr<const Song> Bank::song(int bank, int slot) const {
    if (!has(bank, slot)) return nullptr;
    auto& cached = cache_[bank][std::size_t(slot)];
    if (!cached) {
        const auto& s = banks_[std::size_t(bank)][std::size_t(slot)];
        doja::Bytes melody(data_.begin() + std::ptrdiff_t(s.offset), data_.begin() + std::ptrdiff_t(s.offset + s.size));
        try { cached = std::make_shared<const Song>(doja::route_mfi_notes(melody)); }
        catch (const std::exception&) { cached = nullptr; }
    }
    return cached;
}

// ---- player ----------------------------------------------------------------------------

Player::Player() = default;
Player::~Player() = default;
Player::Player(Player&&) noexcept = default;
Player& Player::operator=(Player&&) noexcept = default;
std::size_t Player::voices() const { return voices_.size(); }

void Player::play(std::shared_ptr<const Song> song, int volume) {
    stop();
    song_ = std::move(song);
    volume_ = volume;
    completed_ = false;
    for (auto& c : channels_) c = Channel{};
}
void Player::stop() {
    song_.reset();
    voices_.clear();
    pos_ = base_sample_ = base_us_ = 0;
    next_ = next_level_ = next_pitch_ = next_pan_ = 0;
}

void Player::apply_events() {
    const Song& s = *song_;
    const auto due = [&](std::uint64_t us) { return us >= base_us_ && base_sample_ + to_sample(us - base_us_) <= pos_; };
    while (next_level_ < s.level_changes.size() && due(s.level_changes[next_level_].microseconds)) {
        const auto& c = s.level_changes[next_level_++];
        if (c.channel < 64) channels_[c.channel].gain = double(c.level) / doja::mfi_full_channel_level;
    }
    while (next_pitch_ < s.pitch_changes.size() && due(s.pitch_changes[next_pitch_].microseconds)) {
        const auto& c = s.pitch_changes[next_pitch_++];
        if (c.channel < 64) channels_[c.channel].pitch = std::exp2(double(c.pitch.bend) * c.pitch.range / (8192.0 * 12));
    }
    while (next_pan_ < s.pan_changes.size() && due(s.pan_changes[next_pan_].microseconds)) {
        const auto& c = s.pan_changes[next_pan_++];
        if (c.channel < 64) {
            const double pan = std::min(63u, c.pan);
            channels_[c.channel].left = pan <= 32 ? 1.0 : (63 - pan) / 31.0;
            channels_[c.channel].right = pan >= 32 ? 1.0 : pan / 32.0;
        }
    }
    while (next_ < s.actions.size() && due(s.actions[next_].microseconds)) {
        const auto& a = s.actions[next_++];
        const auto& g = a.gate;
        if (!g.on) {
            for (auto& v : voices_)
                if (v.channel == g.channel && v.key == g.key && v.stage != 2) { v.stage = 2; }
            continue;
        }
        if (!g.velocity) continue;
        if (voices_.size() >= 48) {                 // steal the quietest released voice, else the oldest
            auto it = std::min_element(voices_.begin(), voices_.end(), [](const Voice& x, const Voice& y) {
                return (x.stage == 2 ? x.level : 2 + x.t) < (y.stage == 2 ? y.level : 2 + y.t); });
            voices_.erase(it);
        }
        Voice v;
        v.channel = g.channel;
        v.key = g.key;
        v.freq = 440.0 * std::exp2((double(g.key) - 69) / 12);
        v.gain = 0.16 * g.velocity / 127.0;
        if (a.patch.mode == 1) {
            v.drum = drum_for(g.key);
            v.patch = Patch{1, 1, 0, 1, 0, 0.0005, 0.2, 0, 0.05, 1};
            switch (v.drum) {
            case Drum::kick: v.patch.decay = 0.18; break;
            case Drum::snare: case Drum::clap: v.patch.decay = 0.12; break;
            case Drum::hat_closed: v.patch.decay = 0.04; break;
            case Drum::hat_open: v.patch.decay = 0.25; break;
            case Drum::tom: v.patch.decay = 0.22; break;
            case Drum::crash: v.patch.decay = 0.9; break;
            case Drum::ride: v.patch.decay = 0.6; break;
            default: v.patch.decay = 0.08; break;
            }
            v.patch.release = v.patch.decay;
        } else {
            v.patch = patch_for(gm_program(a.patch));
        }
        v.decay_c = coefficient(v.patch.decay);
        v.release_c = coefficient(v.patch.release);
        v.index_c = coefficient(v.patch.index_tau);
        voices_.push_back(v);
    }
}

void Player::render(float* out, std::size_t frames) {
    if (!song_) return;
    const Song& s = *song_;
    const double vol = std::min(std::max(volume_, 0), 100) / 100.0;
    const double dt = 1.0 / sample_rate;
    const auto end_pos = [&] { return base_sample_ + to_sample(s.end_microseconds - std::min(s.end_microseconds, base_us_)); };
    for (std::size_t f = 0; f < frames; ++f, ++pos_) {
        // Loop: past the plan's end, continue from the first infinite rewind with the same state.
        if (s.loops && pos_ >= end_pos()) {
            base_sample_ = pos_;
            base_us_ = s.loop_microseconds;
            next_ = s.loop_action; next_level_ = s.loop_level; next_pitch_ = s.loop_pitch; next_pan_ = s.loop_pan;
        }
        apply_events();
        double l = 0, r = 0;
        for (auto& v : voices_) {
            // Envelope.
            if (v.stage == 0) {
                v.level += v.patch.attack > 0 ? dt / v.patch.attack : 1.0;
                if (v.level >= 1) { v.level = 1; v.stage = 1; }
            } else if (v.stage == 1) {
                v.level = v.patch.sustain + (v.level - v.patch.sustain) * v.decay_c;
            } else {
                v.level *= v.release_c;
            }
            const Channel& c = channels_[v.channel < 64 ? v.channel : 0];
            double sample;
            if (v.drum != Drum::none) {
                noise_ = noise_ * 1664525u + 1013904223u;
                const double n = double(std::int32_t(noise_)) / 2147483648.0;
                const double hp = n - v.last; v.last = n;
                switch (v.drum) {
                case Drum::kick: {
                    const double f0 = 50 + 110 * std::exp(-v.t / 0.03);
                    v.car_phase += f0 * dt; sample = sine(v.car_phase) * 1.4; break;
                }
                case Drum::tom: {
                    const double f0 = v.freq * 0.5 * (1 + std::exp(-v.t / 0.05));
                    v.car_phase += f0 * dt; sample = sine(v.car_phase) * 1.1; break;
                }
                case Drum::snare: case Drum::clap:
                    v.car_phase += 185 * dt; sample = 0.55 * n + 0.45 * sine(v.car_phase) * std::exp(-v.t / 0.04); break;
                case Drum::hat_closed: case Drum::hat_open: sample = 0.7 * hp; break;
                case Drum::crash: case Drum::ride: sample = 0.45 * hp + 0.2 * n; break;
                default: sample = 0.5 * n; break;
                }
            } else {
                const Patch& p = v.patch;
                const double f0 = v.freq * c.pitch;
                const double index = p.index * (p.index_sus + (1 - p.index_sus) * v.transient);
                v.transient *= v.index_c;
                v.mod_phase += f0 * p.mod * dt;
                v.car_phase += f0 * p.car * dt;
                if (v.mod_phase > 1e6) v.mod_phase -= std::floor(v.mod_phase);
                if (v.car_phase > 1e6) v.car_phase -= std::floor(v.car_phase);
                sample = sine(v.car_phase + index * sine(v.mod_phase) / kTwoPi) * p.level;
                const double step = f0 * p.car * dt;
                if (p.pulse > 0 && step > 0 && step < 0.25) {
                    const double mix = p.pulse * std::min(1.0, (0.25 - step) * 8);
                    const double phase = v.car_phase - std::floor(v.car_phase);
                    sample += mix * (1.55 * p.level * pulse(phase, step, p.duty) - sample);
                }
            }
            const double a = sample * v.level * v.gain * c.gain;
            l += a * c.left;
            r += a * c.right;
            v.t += dt;
        }
        out[2 * f] += float(l * vol);
        out[2 * f + 1] += float(r * vol);
        if ((pos_ & 255) == 0)
            voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const Voice& v) { return v.done(); }), voices_.end());
        if (!s.loops && next_ >= s.actions.size() && pos_ >= end_pos()) {
            bool sounding = false;
            for (const auto& v : voices_) sounding = sounding || !v.done();
            if (!sounding) { stop(); completed_ = true; return; }
        }
    }
}

// ---- mixer -----------------------------------------------------------------------------

bool Mixer::play(int channel, int bank, int slot, int volume) {
    if (channel < 0 || channel >= 3) return false;
    auto song = bank_.song(bank, slot);
    if (!song) { players_[channel].stop(); return false; }
    players_[channel].play(std::move(song), volume);
    return true;
}
void Mixer::stop(int channel) { if (channel >= 0 && channel < 3) players_[channel].stop(); }
void Mixer::set_volume(int channel, int volume) { if (channel >= 0 && channel < 3) players_[channel].set_volume(volume); }

void Mixer::render(std::int16_t* out, std::size_t frames, msound::Sound* sound) {
    mix_.assign(frames * 2, 0.0f);
    for (int k = 0; k < 3; ++k) {
        players_[k].render(mix_.data(), frames);
        if (players_[k].take_completed() && sound) sound->media_event(k, 2);
    }
    for (std::size_t i = 0; i < frames * 2; ++i) {
        const double x = mix_[i];
        const double limited = x / (1 + std::abs(x));                      // soft limiter
        out[i] = std::int16_t(std::lround(limited * 32767));
    }
}

}  // namespace trainman::msynth
