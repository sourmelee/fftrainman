#pragma once
// Native playback of the Mobile game's own snd.dat MFi melodies: one streaming player per DoJa
// AudioPresenter (class_1's three channels), mixed to 16-bit stereo PCM.
//
// Scheduling (tempo, loops, gates, levels, pitch bends, pan) comes from the bounded MFi note plan
// (mfi_dispatch); an infinitely looping BGM jumps from the plan's end back to its first infinite
// rewind. The voices are a two-operator FM approximation chosen per General MIDI family (MFi
// bank >= 2 gives GM program = program | (bank & 1) << 6, as independent MLD players do) and a
// noise / sweep drum voice for percussion lanes. The handset's own FM patches, its volume curve
// and its output stage are unknown: the timbre is an A-FALLBACK approximation, not the phone's.
#include "trainman/mfi_dispatch.hpp"
#include "trainman/mobile_sound.hpp"

#include <cstdint>
#include <memory>
#include <vector>

namespace trainman::msynth {

inline constexpr int sample_rate = 48000;

using Song = doja::MfiNotePlan;

// snd.dat's three banks; each melody is planned on first use (a melody that does not plan, or
// stops on an unsupported command, plays what was planned before that point).
class Bank {
public:
    Bank() = default;
    explicit Bank(const doja::Bytes& snd_dat);
    int slots(int bank) const;
    bool has(int bank, int slot) const;
    std::shared_ptr<const Song> song(int bank, int slot) const;
private:
    doja::Bytes data_;
    doja::SoundBanks banks_{};
    mutable std::vector<std::shared_ptr<const Song>> cache_[3];
};

struct Voice;

// One presenter: plays a song from its start, optionally looping, at a 1..100 volume.
class Player {
public:
    Player();
    ~Player();
    Player(Player&&) noexcept;
    Player& operator=(Player&&) noexcept;
    void play(std::shared_ptr<const Song>, int volume);
    void stop();
    void set_volume(int volume) { volume_ = volume; }
    bool active() const { return song_ != nullptr; }
    // True once after a song that does not loop has played out (DoJa's COMPLETE event).
    bool take_completed() { const bool c = completed_; completed_ = false; return c; }
    // Adds frames of interleaved stereo into out (not cleared).
    void render(float* out, std::size_t frames);
    std::size_t voices() const;
private:
    void apply_events();
    std::shared_ptr<const Song> song_;
    std::vector<Voice> voices_;
    struct Channel { double gain = 1, pitch = 1, left = 1, right = 1; };
    Channel channels_[64];
    std::uint64_t pos_ = 0, base_sample_ = 0, base_us_ = 0;
    std::size_t next_ = 0, next_level_ = 0, next_pitch_ = 0, next_pan_ = 0;
    int volume_ = 100;
    bool completed_ = false;
    std::uint32_t noise_ = 0x1234567u;
};

// class_1's presenters over a Bank, plus the master gain.
class Mixer : public msound::Presenter {
public:
    Mixer() = default;
    explicit Mixer(Bank bank) : bank_(std::move(bank)) {}
    bool play(int channel, int bank, int slot, int volume) override;
    void stop(int channel) override;
    void set_volume(int channel, int volume) override;
    int slots(int bank) const override { return bank_.slots(bank); }
    bool has_sound(int bank, int slot) const override { return bank_.has(bank, slot); }
    // Renders interleaved 16-bit stereo; reports finished songs to the sound state (mediaAction 2).
    void render(std::int16_t* out, std::size_t frames, msound::Sound* sound);
    const Player& player(int k) const { return players_[k]; }
private:
    Bank bank_;
    Player players_[3];
    std::vector<float> mix_;
};

}  // namespace trainman::msynth
