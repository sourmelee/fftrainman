// class_1 (jar class s), reimplemented from the jar's bytecode and CFR, cross-checked with the
// research decompile. method_31 steps its counter before both fade branches (bytecode; CFR's
// rendering hides the step on the fade-in branch).
#include "trainman/mobile_sound.hpp"

#include <algorithm>

namespace trainman::msound {

void Sound::request_bgm(int id) {                                         // method_39
    requested_[0] = current_bgm_ != id;
    bank_[0] = 0;
    id_[0] = id;
    if (id != 0 && requested_[0]) halt(0);
}
void Sound::request_jingle(int id) {                                      // method_40
    requested_[0] = true;
    bank_[0] = 1;
    id_[0] = id;
    halt(0);
}
void Sound::frame() {                                                     // method_33
    for (int k = 0; k < 3; ++k) {
        ++frames_[std::size_t(k)];
        if (!requested_[std::size_t(k)]) continue;
        // The same effect again within two frames of its start, while it plays, is dropped.
        if (playing_[std::size_t(k)] && id_[std::size_t(k)] != 0 && id_[std::size_t(k)] == last_id_[std::size_t(k)] && frames_[std::size_t(k)] < 2) {
            requested_[std::size_t(k)] = false;
            continue;
        }
        if (start(k, bank_[std::size_t(k)], id_[std::size_t(k)], false)) {
            requested_[std::size_t(k)] = false;
            frames_[std::size_t(k)] = 0;
            last_id_[std::size_t(k)] = id_[std::size_t(k)];
        }
        if (k != 0) requested_[std::size_t(k)] = false;
    }
    if (pending_volume_ != -1) {
        set_volume(pending_volume_, 0);
        pending_volume_ = -1;
    }
}
void Sound::resume() {                                                    // method_28
    for (int k = 0; k < 3; ++k) {
        if (k == 0 && started_[0]) start(0, bank_[0], id_[0], true);
        else stop(k);
    }
}
void Sound::fade(int direction, int frames) {                             // method_30
    fade_ = direction;
    fade_t_ = 0;
    if (frames != -1) fade_len_ = frames;
}
bool Sound::fade_step() {                                                 // method_31
    if (fade_ == -1) return false;
    ++fade_t_;
    // Java int division; a zero length throws in the jar (no retail script uses one).
    const int len = fade_len_ == 0 ? 1 : fade_len_;
    pending_volume_ = fade_ == 1 ? option_volume * fade_t_ / len : option_volume * (fade_len_ - fade_t_) / len;
    if (fade_t_ >= fade_len_) {
        if (fade_ == 0) {
            request_bgm(0);
            pending_volume_ = option_volume;                              // method_32
        }
        fade_ = -1;
        return true;
    }
    return false;
}
void Sound::set_volume(int v, int channel) {                              // method_36
    if (channel < 0 || channel >= 3) return;
    volume_[std::size_t(channel)] = std::min(std::max(v, 1), 100);
    if (playing_[std::size_t(channel)] && resource_[std::size_t(channel)] && p_) p_->set_volume(channel, volume_[std::size_t(channel)]);
}
bool Sound::start(int channel, int bank, int id, bool keep) {             // method_41
    if (!keep) stop(channel);
    else halt(channel);
    if (id == 0) {
        if (channel == 0) current_bgm_ = bank == 0 ? id : 0;
        return true;
    }
    if (channel == 0) {
        fade_ = -1;
        pending_volume_ = option_volume;                                  // method_32
    }
    if (!p_ || id < 0 || bank < 0 || bank >= 3 || id >= p_->slots(bank) || !p_->has_sound(bank, id)) return true;
    p_->play(channel, bank, id, volume_[std::size_t(channel)]);
    resource_[std::size_t(channel)] = true;
    playing_[std::size_t(channel)] = true;
    started_[std::size_t(channel)] = true;
    if (channel == 0) current_bgm_ = bank == 0 ? id : 0;
    return true;
}
void Sound::stop(int channel) {                                           // method_42
    if (channel == 0) {
        current_bgm_ = 0;
        if (resource_[0] && p_) p_->set_volume(0, 1);
    }
    started_[std::size_t(channel)] = false;
    if (channel != 0) halt(channel);
    playing_[std::size_t(channel)] = false;
}
void Sound::halt(int channel) {                                           // method_43
    if (resource_[std::size_t(channel)] && p_) p_->stop(channel);
}
void Sound::media_event(int channel, int event) {                         // mediaAction
    if (channel < 0 || channel >= 3) return;
    if (event == 1) playing_[std::size_t(channel)] = true;
    else if (event == 2 || event == 3) playing_[std::size_t(channel)] = false;
}

}  // namespace trainman::msound
