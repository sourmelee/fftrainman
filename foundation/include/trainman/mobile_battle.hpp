#pragma once
// The Mobile battle runtime: class_16 (jar class c) — setup, the per-frame state machine and the
// battle screen. Reimplemented from the research decompile and checked against the original jar
// under FFOracle's JVM oracle (docs/trainman/BATTLE.md has the layer table and evidence).
// Field numbers in names and comments are the research decompile's (class_16.field_NNN,
// class_17.field_NNN); sprites are class_4 / class_18 objects of the effect engine.
//
// Layer 1 (0.0.15): start (method_281 / 810), setup (method_553 case 0), the entrance phases
// (field_549 0 and 1), the ATB clock of phase 2 up to the first ready member, and the screen
// (method_554 / 555 with method_699 / 701). Commands, the battle-script VM, actions, effects,
// victory and defeat are the next layers; until then the shell offers a labelled debug continue.
#include "trainman/mobile_battle_math.hpp"
#include "trainman/mobile_effects.hpp"
#include "trainman/mobile_ui.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace trainman::mbattle {
using doja::assets::Image;

// One actor's pictures besides the Actor fields: f816 (the object, from the engine's pool),
// f817 (the second picture), f818[2] (which picture is the body), f819 (the status overlay).
struct ActorGfx {
    mfx::Obj* obj = nullptr;                // f816
    mfx::Picture second;                    // f817
    std::array<mfx::Picture*, 2> body{};    // f818
    mfx::Picture overlay;                   // f819
};

struct Start {                              // the 0x50 operands after method_406 (method_281)
    std::array<int, 7> args{};              // formation, bg, palette, pre-emptive kind, bgm, field bgm, flags
    bool fixed_party = false;               // method_412(0, 2) == 1
};

class Battle {
public:
    Battle(const doja::assets::Chapter&, const mdata::Tables&, mparty::GameState&, doja::MobileRandom&,
           mui::JarImages jar);
    // method_281 + method_810: formation, background, BGM and flags; the battle starts with the
    // next update (field_545 = 0).
    void begin(const Start&);
    // The same, from values (probes and oracle comparisons).
    void begin(int formation, int bg, int palette, int bgm, int f604, int f607);
    // One 15 Hz battle frame (method_553). Keys: DoJa masks pressed since the last frame.
    void update(std::uint32_t pressed, std::uint32_t held);
    // method_554: the screen, into a 240 x 320 image.
    void draw(Image& screen, const field::PanelFont& font);

    // Where layer 1 ends: a party member's gauge is full and the command window would open.
    bool waiting_for_command() const { return ready_ >= 0; }
    int ready_member() const { return ready_; }
    const std::string& error() const { return error_; }
    // What this battle needed that the port does not have yet (skipped, not an error); empty when
    // the battle ran exactly as the jar would up to the command window. Codes: "script" (the
    // formation's opening battle script, method_782 / 785), "guest" (class_10.method_286),
    // "status" (method_730 kinds 3 / 16), "timer" (method_663 / 664 / 665 / 734), "mimic"
    // (method_653 with field_724 bit 30).
    const std::vector<std::string>& unported() const { return unported_; }
    int phase() const { return f549; }
    int state() const { return f545; }

    std::array<Actor, 13> actors{};         // field_540
    std::array<ActorGfx, 13> gfx{};
    int f541 = 0, f542 = 0;
    std::array<int, 32> f543{};             // formation monsters: id, x, y, flags
    int f545 = 0, f546 = 0, f547 = 0, f548 = 0, f549 = 0, f550 = 0, f551 = 0, f552 = 0;
    int f598 = 0, f599 = 0, f600 = 0, f601 = 0, f602 = 0, f603 = 0, f604 = 0, f605 = 0, f606 = 0, f607 = 0;
    int f608 = 0, f609 = 0, f610 = 0, f611 = 0, f612 = 0, f613 = 0;
    int f627 = 0, f628 = 0, f629 = 0, f630 = 0, f631 = 0;
    std::optional<std::array<std::array<int, 2>, 5>> f680;   // fixed party placements
    int f681 = 0, f682 = 0;
    std::vector<int> bgm_requests;          // class_1.method_39 calls (no audio yet)

private:
    // setup and actors
    void setup();                           // method_553 case 0
    void frame();                           // method_553 case 1 (layer 1)
    void reset_actor(int slot);             // class_17.method_820
    void party_actor(Actor&, int member);   // method_652
    void member_stats(Actor&, int member);  // method_651
    void monster_actor(int index);          // the case-0 loop over field_543
    void party_sprite(Actor&);              // method_647 + method_648
    void monster_picture(Actor&, int model, int palette, bool second);   // method_649
    bool load_monster_image(int slot, int model, int palette);           // method_655 / 646
    bool load_sheet(int slot, int sheet, int palette);                   // method_646
    void anim(mfx::Picture&, int bank, int entry);                       // method_633
    void hands(Actor&);                     // method_650
    void abilities(Actor&);                 // method_653
    void auto_status(Actor&);               // method_819 -> method_730
    bool apply_timed(Actor&, int k, int time);   // method_730
    void timed(Actor&, int k, int time, bool force);   // method_731
    void pose(Actor&);                      // method_742
    void walk_to(Actor&, int x, int y, int frames, int then);   // method_744
    void enter(Actor&, int frames);         // method_745
    int atb_length(const Actor&) const;     // method_702
    void start_turn(Actor&);                // method_674
    bool low_hp(Actor&);                    // method_703
    int prio_of(const Actor&) const;        // method_645
    static void drop_action(Actor&);        // method_738
    void set_phase(int p) { f549 = p; f550 = f551 = f552 = 0; }   // method_559
    void atb_tick();                        // method_565 (the clock only)

    // drawing
    void draw_setup_buffer(const field::PanelFont&);                // method_609 + 701 + 699 into buffer 0
    void draw_background(Image&);          // method_609
    void party_window(mui::Painter&);       // method_699
    void enemy_window(mui::Painter&);       // method_701 (+ method_698)
    void overlap();                         // method_698
    const Image* slot_image(int slot) const;

    const doja::assets::Chapter& chapter_;
    const mdata::Tables& t_;
    mparty::GameState& g_;
    doja::MobileRandom& rng_;
    Math math_;
    mui::JarImages jar_;
    std::unique_ptr<mfx::Engine> fx_;       // class_16's object pool (method_624) and effects
    mfx::Picture bg_;                       // field_528
    std::array<std::optional<Image>, 26> slots_{};   // class_20.field_1033
    Image buffer0_{256, 336, 0xFF000000u};  // class_20.method_1062(0)
    bool buffer_dirty_ = true;
    std::array<std::array<int, 2>, 5> f660{};
    doja::Bytes section15_;
    int ready_ = -1;
    std::string error_;
    std::vector<std::string> unported_;
    void unported(const char* what);
};
}  // namespace trainman::mbattle
