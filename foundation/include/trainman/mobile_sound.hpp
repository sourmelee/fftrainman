#pragma once
// class_1 of the Mobile jar (class s in Final_Fantasy_Legends.jar): the game's sound requests.
// Three DoJa AudioPresenters: 0 plays the BGM (snd.dat bank 0) or a jingle (bank 1), 1 and 2
// play sound effects (bank 2). Requests are latched and acted on once per frame (method_33);
// volumes run 1..100 (the options' 0 / 33 / 66 / 100, clamped to at least 1); field_12 carries a
// BGM fade. The presenter is abstract so the state machine runs without audio (tests, probes).
#include <array>
#include <cstddef>

namespace trainman::msound {

// The DoJa side: AudioPresenter.setSound + play, stop, setAttribute(VOLUME), getMediaResource().
class Presenter {
public:
    virtual ~Presenter() = default;
    // setSound(bank / slot) then play(); false if the slot holds no sound (the jar's null MediaSound).
    virtual bool play(int channel, int bank, int slot, int volume) = 0;
    virtual void stop(int channel) = 0;
    virtual void set_volume(int channel, int volume) = 0;
    virtual int slots(int bank) const = 0;                    // field_24[bank] (0 before snd.dat loads)
    virtual bool has_sound(int bank, int slot) const = 0;     // field_23[bank][slot] != null
};

class Sound {
public:
    explicit Sound(Presenter* presenter = nullptr) : p_(presenter) {}   // class_1()
    void attach(Presenter* p) { p_ = p; }

    void request_se(int id) { requested_[1] = true; bank_[1] = 2; id_[1] = id; }          // method_37
    void request_se2(int id) { requested_[2] = true; bank_[2] = 2; id_[2] = id; }         // method_38
    void request_bgm(int id);                                 // method_39
    void request_jingle(int id);                              // method_40
    void frame();                                             // method_33 (the main loop, every frame)
    void resume();                                            // method_28 (after a suspend)
    void fade_cancel() { fade_ = -1; }                        // method_29
    void fade(int direction, int frames);                     // method_30: 1 = in, 0 = out (then stop)
    bool fade_step();                                         // method_31 (true when a fade ended)
    void mute_bgm() { set_volume(0, 0); }                     // method_34
    void volume_all(int v) { for (int k = 0; k < 3; ++k) set_volume(v, k); }   // method_35
    void stop(int channel);                                   // method_42
    bool bgm_playing() const { return playing_[0]; }          // method_44

    // mediaAction: 1 = played, 2 = complete, 3 = stopped.
    void media_event(int channel, int event);
    // class_20.field_876[field_903]: the options' volume.
    int option_volume = 100;

    // State, named after the research decompile's fields.
    std::array<bool, 3> requested_{};      // field_9
    std::array<int, 3> bank_{-1, -1, -1};  // field_10
    std::array<int, 3> id_{-1, -1, -1};    // field_11
    int pending_volume_ = -1;              // field_12
    std::array<int, 3> volume_{100, 100, 100};   // field_13
    int current_bgm_ = 0;                  // field_14
    int fade_ = -1, fade_t_ = 0, fade_len_ = 0;   // field_15..17
    std::array<bool, 3> playing_{};        // field_18 (the presenter's PLAYED / COMPLETE events)
    std::array<bool, 3> started_{};        // field_19
    std::array<int, 3> frames_{};          // field_20
    std::array<int, 3> last_id_{};         // field_21
    std::array<bool, 3> resource_{};       // getMediaResource() != null
private:
    void set_volume(int v, int channel);   // method_36
    bool start(int channel, int bank, int id, bool keep);   // method_41
    void halt(int channel);                // method_43
    Presenter* p_;
};

}  // namespace trainman::msound
