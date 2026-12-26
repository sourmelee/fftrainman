// Synthetic contracts for class_1 (mobile_sound) and the native player (mobile_synth).
// No game files: the melodies are generated MFi containers in a generated snd.dat.
#include "trainman/mobile_sound.hpp"
#include "trainman/mobile_synth.hpp"

#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

using namespace trainman;

namespace {
void need(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(std::string("failed: ") + what);
}

// ---- class_1 against a recording presenter ------------------------------------------
struct Recorder : msound::Presenter {
    std::vector<std::string> log;
    bool play(int c, int b, int s, int v) override { log.push_back("play " + std::to_string(c) + " " + std::to_string(b) + " " + std::to_string(s) + " " + std::to_string(v)); return true; }
    void stop(int c) override { log.push_back("stop " + std::to_string(c)); }
    void set_volume(int c, int v) override { log.push_back("vol " + std::to_string(c) + " " + std::to_string(v)); }
    int slots(int b) const override { return b == 0 ? 40 : b == 1 ? 4 : 134; }
    bool has_sound(int b, int s) const override { return !(b == 0 && s == 9); }   // bank 0 slot 9 is empty
    std::string take() { std::string s; for (auto& l : log) s += (s.empty() ? "" : "; ") + l; log.clear(); return s; }
};

void sound_state() {
    Recorder r;
    msound::Sound s(&r);
    s.request_bgm(5);
    need(r.take().empty(), "method_39 only latches when nothing played yet");
    s.frame();
    need(r.take() == "play 0 0 5 100; vol 0 100", "method_33 starts the BGM on presenter 0, then applies field_12 (method_32)");
    need(s.current_bgm_ == 5 && s.bgm_playing(), "field_14 and field_18");
    s.request_bgm(5);
    s.frame();
    need(r.take().empty(), "the same BGM again is not restarted");

    s.request_se(3); s.frame();
    need(r.take() == "play 1 2 3 100", "method_37 plays bank 2 on presenter 1");
    s.request_se(3); s.frame();
    need(r.take().empty(), "the same effect within two frames while it plays is dropped");
    s.frame(); s.request_se(3); s.frame();
    need(r.take() == "stop 1; play 1 2 3 100", "after two frames it restarts (method_42 stops presenter 1 first)");
    s.request_se2(17); s.frame();
    need(r.take() == "play 2 2 17 100", "method_38 uses presenter 2");

    s.request_jingle(2);
    need(r.take() == "stop 0", "method_40 stops presenter 0 at once");
    s.frame();
    need(r.take() == "vol 0 1; play 0 1 2 100; vol 0 100" && s.current_bgm_ == 0, "the jingle plays bank 1; field_14 = 0");
    s.media_event(0, 2);
    need(!s.bgm_playing(), "the COMPLETE event clears field_18 (method_44)");

    s.request_bgm(9); s.frame();
    need(s.current_bgm_ == 0 && !s.bgm_playing(), "an empty slot plays nothing and leaves field_14");
    r.take();

    s.option_volume = 66;
    s.volume_all(66);
    need(s.volume_[0] == 66 && s.volume_[1] == 66, "method_35 sets every presenter");
    need(r.take() == "vol 1 66; vol 2 66", "only presenters still playing take the new volume");
    s.request_bgm(7); s.frame();
    need(r.take() == "stop 0; vol 0 1; play 0 0 7 66; vol 0 66", "the BGM starts at the options' volume (method_39 halts presenter 0 first)");
    s.fade(0, 4);
    std::vector<int> volumes;
    for (int k = 0; k < 4; ++k) { s.fade_step(); s.frame(); volumes.push_back(s.volume_[0]); }
    need(volumes == std::vector<int>({49, 33, 16, 66}), "method_31 fades out over 4 frames, then method_39(0) and the volume returns");
    need(s.current_bgm_ == 0 && !s.bgm_playing(), "the fade-out ends the BGM");
    s.volume_all(0);
    need(s.volume_[2] == 1, "volumes clamp to at least 1 (method_36)");
}

// ---- generated MFi ------------------------------------------------------------------
using Bytes = doja::Bytes;
void put16(Bytes& b, unsigned v) { b.push_back(std::uint8_t(v >> 8)); b.push_back(std::uint8_t(v)); }
void put32(Bytes& b, std::uint32_t v) { for (int k = 3; k >= 0; --k) b.push_back(std::uint8_t(v >> (8 * k))); }
Bytes note(unsigned delta, unsigned pitch, unsigned gate) { return {std::uint8_t(delta), std::uint8_t(pitch), std::uint8_t(gate)}; }
Bytes dd(unsigned delta, unsigned operation, unsigned repeats) {
    return {std::uint8_t(delta), 255, 221, std::uint8_t((repeats << 2) | operation)};
}
Bytes end(unsigned delta) { return {std::uint8_t(delta), 255, 223, 0}; }
Bytes cat(std::initializer_list<Bytes> parts) { Bytes out; for (const auto& p : parts) out.insert(out.end(), p.begin(), p.end()); return out; }
Bytes mfi(const Bytes& track) {
    const std::string h = std::string("vers\x00\x04" "0500", 10) + std::string("note\x00\x02\x00\x00", 8) + std::string("exst\x00\x02\x00\x00", 8);
    Bytes body;
    put16(body, unsigned(3 + h.size())); body.push_back(1); body.push_back(1); body.push_back(1);
    body.insert(body.end(), h.begin(), h.end());
    body.insert(body.end(), {'t', 'r', 'a', 'c'}); put32(body, std::uint32_t(track.size()));
    body.insert(body.end(), track.begin(), track.end());
    Bytes out = {'m', 'e', 'l', 'o'}; put32(out, std::uint32_t(body.size()));
    out.insert(out.end(), body.begin(), body.end());
    return out;
}
// snd.dat (class_1.method_27): three big-endian bank offsets; each bank a u16 count and
// count + 1 offsets relative to the bank, then the melodies.
Bytes snd_dat(const std::vector<std::vector<Bytes>>& banks) {
    Bytes out(12, 0);
    for (std::size_t b = 0; b < 3; ++b) {
        const auto at = out.size();
        for (int k = 3; k >= 0; --k) out[b * 4 + std::size_t(3 - k)] = std::uint8_t(at >> (8 * k));
        const auto& slots = banks[b];
        Bytes table;
        put16(table, unsigned(slots.size()));
        std::uint32_t offset = std::uint32_t(2 + 4 * (slots.size() + 1));
        for (const auto& s : slots) { put32(table, offset); offset += std::uint32_t(s.size()); }
        put32(table, offset);
        out.insert(out.end(), table.begin(), table.end());
        for (const auto& s : slots) out.insert(out.end(), s.begin(), s.end());
    }
    return out;
}

double rms(const std::vector<std::int16_t>& pcm, std::size_t from, std::size_t to) {
    double sum = 0;
    for (std::size_t i = 2 * from; i < 2 * to; ++i) sum += double(pcm[i]) * pcm[i];
    return std::sqrt(sum / double(2 * (to - from)));
}

void synth() {
    // 125 BPM, 48 ticks per beat: one tick is 10 ms. Loop: a 400 ms note every 500 ms, forever.
    const Bytes looping = mfi(cat({dd(0, 0, 0), note(0, 0, 40), dd(50, 1, 0), end(1)}));
    const Bytes finite = mfi(cat({note(0, 0, 20), end(30)}));
    const Bytes snd = snd_dat({{Bytes{}, looping}, {Bytes{}, finite}, {Bytes{}, finite}});
    msynth::Bank bank(snd);
    need(bank.slots(0) == 2 && !bank.has(0, 0) && bank.has(0, 1), "the generated snd.dat reads as two slots, the first empty");
    const auto song = bank.song(0, 1);
    need(song && song->loops && song->loop_microseconds == 500000 && song->end_microseconds == 1000000,
         "the infinite loop is marked: rewind at 500 ms, the plan's end at the next rewind (1000 ms)");

    msynth::Mixer mixer{bank};
    msound::Sound sound(&mixer);
    sound.request_bgm(1); sound.frame();
    const std::size_t seconds = 4, frames = seconds * msynth::sample_rate;
    std::vector<std::int16_t> pcm(frames * 2);
    for (std::size_t at = 0; at < frames; at += 960) mixer.render(pcm.data() + 2 * at, 960, &sound);
    const std::size_t half = msynth::sample_rate / 2;
    // Each pass starts over the earlier passes' release tails, which converge: compare from pass 3.
    need(rms(pcm, 50 * 48, 350 * 48) > 100, "the loop sounds");
    const double first = rms(pcm, 3 * half + 50 * 48, 3 * half + 350 * 48);
    for (std::size_t k = 4; k < 2 * seconds; ++k) {
        const double r = rms(pcm, k * half + 50 * 48, k * half + 350 * 48);
        need(std::abs(r - first) < first * 0.02, "every loop pass sounds the same (the jump keeps the state)");
    }
    need(sound.bgm_playing() && mixer.player(0).active(), "a looping BGM never completes");

    // Like the game: one method_33 per 15 Hz tick, a tick's samples after it. (Within two frames
    // of the BGM's start the jar drops a request whose id equals the BGM's, whatever the bank.)
    sound.frame(); sound.frame();                                       // the BGM has run two frames
    sound.request_jingle(1);
    std::vector<std::int16_t> tail(msynth::sample_rate / 15 * 2);
    for (int tick = 0; tick < 45; ++tick) { sound.frame(); mixer.render(tail.data(), msynth::sample_rate / 15, &sound); }
    need(!sound.bgm_playing() && !mixer.player(0).active(), "a finite melody completes and reports COMPLETE (method_44 false)");

    // Volume 100 against 50 on the same melody, at levels far below the limiter.
    auto level = [&](int volume) {
        msynth::Player p;
        p.play(bank.song(2, 1), volume);
        std::vector<float> out(9600 * 2, 0.0f);
        p.render(out.data(), 9600);
        double peak = 0; for (float x : out) peak = std::max(peak, double(std::abs(x)));
        return peak;
    };
    const double full = level(100), half_level = level(50);
    // Same isolated test tone with the two lead patches. Check harmonics,
    // not a recording or a particular device's instrument samples.
    auto harmonic = [&](unsigned program, int multiple) {
        auto tone = std::make_shared<msynth::Song>(*bank.song(2, 1));
        for (auto& action : tone->actions) {
            action.patch = {0, 3, program - 64};
            action.gate.key = 69;
        }
        msynth::Player player;
        player.play(tone, 100);
        std::vector<float> out(2 * 8400);
        player.render(out.data(), 8400);
        double re = 0, im = 0;
        for (int i = 3600; i < 8400; ++i) {
            const double a = 6.283185307179586 * 440 * multiple * i / msynth::sample_rate;
            need(std::isfinite(out[2 * i]) && std::abs(out[2 * i]) < 1, "bounded lead voice");
            re += out[2 * i] * std::cos(a); im += out[2 * i] * std::sin(a);
        }
        return std::hypot(re, im) / 4800;
    };
    const double fundamental = harmonic(80, 1);
    need(fundamental > 0.001 && harmonic(80, 3) > fundamental * 0.1, "square lead has odd harmonics");
    need(harmonic(81, 2) > harmonic(80, 2) + 0.0001, "narrow lead has a distinct second harmonic");
    need(full > 0.01 && std::abs(half_level / full - 0.5) < 1e-6, "presenter volume scales linearly (1..100)");
}
}  // namespace

int main() {
    try {
        sound_state();
        synth();
        std::printf("mobile sound contracts passed\n");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    return 0;
}
