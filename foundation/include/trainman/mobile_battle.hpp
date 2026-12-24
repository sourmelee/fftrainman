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
#include "trainman/mobile_palette.hpp"
#include "trainman/mobile_ui.hpp"
#include "trainman/soft_keys.hpp"
#include <functional>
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
    // The jar's field_86 points at one of two picture objects (field_818); here the current
    // one always lives in obj->pic, the other in `second`. swapped: obj->pic holds the jar's
    // field_817 object (class_16.method_771 exchanges them).
    bool swapped = false;
    mfx::Effect* attack = nullptr;          // f751 (the swing / cast effect)
    mfx::Effect* stand = nullptr;           // f752 (the standing effect, field_753..755)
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

    // Where the port ends for now (layer 2): a party member's gauge is full and the command
    // window would open (stop_ = command), or an action would start (stop_ = action, the
    // acting actor's slot in ready_member()).
    enum class Stop { none, command, action, end };   // end: victory / defeat / escape (layer 3)
    bool waiting_for_command() const { return stop_ != Stop::none; }
    Stop stop() const { return stop_; }
    int ready_member() const { return ready_; }
    // The top message (method_592), if one is showing.
    const std::string& top_message() const { return f578 ? top_text_ : empty_; }
    const std::string& error() const { return error_; }
    mui::SoftKeys labels;                                       // this frame's method_1060
    bool volume_key() const { return volume_key_; }             // the pause: soft key 1 is the volume key (method_863)
    // What this battle needed that the port does not have yet (skipped, not an error); empty when
    // the battle ran exactly as the jar would up to the command window. Codes: "script" (the
    // formation's opening battle script, method_782 / 785), "guest" (class_10.method_286),
    // "status" (method_730 kinds 3 / 16), "timer" (method_663 / 664 / 665 / 734), "mimic"
    // (method_653 with field_724 bit 30).
    const std::vector<std::string>& unported() const { return unported_; }
    int phase() const { return f549; }
    // The end (method_641 ran): the main-loop mode the jar hands over (field_679: the mode before
    // the battle, 1 after a defeat without field_604 bit 1, 3 for the special loss) and field_608
    // (the field reads bit 512 = lost, bit 1024 = escaped).
    bool finished() const { return finished_; }
    int next_mode() const { return f679; }
    int result_flags() const { return f608; }
    // class_20.field_900 (the mode before the battle) for field_679: 3 when a battle starts from
    // the field (read from the jar under the JVM oracle).
    int return_mode = 3;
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
    // class_1 calls in order, drained by the shell's sound state: {kind, id} with kind 0 BGM
    // (method_39), 1 sound effect (method_37), 7 second sound effect channel (method_38).
    std::vector<std::pair<int, int>> sound_requests;

    // ---- battle scripts (layer 2): the VM state (bsc.dat, method_782..799)
    struct Frame { std::array<int, 11> v{}; };   // field_673[k]: bank, mode, priority, owner, selected, pc, op, attacker, target, preset mode, preset target
    std::array<Frame, 32> f673{};
    int f670 = -1, f647 = 0, f671 = 0, f672 = 0;
    std::array<bool, 128> f674{};           // battle flags
    std::array<int, 128> f675{};            // battle vars
    std::array<bool, 13> f678{};            // init hook run
    int f633 = 0, f634 = 0, f636 = 0, f638 = 0;
    std::array<Actor*, 13> f635{}, f637{}, f639{};   // target lists
    std::array<std::array<int, 13>, 9> f676{};
    std::array<int, 9> f677{};
    Actor* f632 = nullptr;
    int f640 = 0, f641 = 0, f643 = 0, f644 = 0, f648 = 0;
    std::array<Actor*, 13> f642{}, f645{};  // command queue, ready queue
    std::array<int, 13> f649{};             // actors with queued actions
    std::array<int, 17> f539{};             // battle-wide regen / degen (method_816)
    bool f553 = false, f554 = false, f564 = false, f573 = false;
    std::u32string f582;                    // the bottom message (null: f582_set false)
    bool f582_set = false, f590 = false;
    int f583 = 0, f585 = 0, f586 = 0, f587 = 0, f588 = 0, f589 = 0, f591 = -1;
    bool f578 = false, f580 = false, f581 = false, f592 = false, f594 = false, f595 = false, f596 = false;
    int f579 = 0, f614 = 0, f615 = 0, f616 = 0, f617 = 0, f618 = 0;
    bool f593 = false, f665 = false;
    std::array<int, 7> f537{}, f538{};      // shakes (method_605..607); 537 moves the background
    std::array<int, 11> f535{}, f536{};     // fades (method_602 / 598 / 599): 535 battle area, 536 whole screen
    bool f531 = false; int f532 = 0, f533 = 0;   // method_643's key wait
    int f679 = 2;
    bool finished_ = false;
    std::vector<std::pair<int, int>> learned_;   // class_20.field_919 / 920 (field_915 entries)
    // the command window (method_571 / 582)
    int f555 = 0, f556 = 0, f557 = 0, f559 = 0, f562 = 0, f565 = 0, f569 = 2, f570 = 0, f574 = 0, f575 = 0, f577 = 0;
    bool f560 = false, f561 = false, f563 = true;
    Actor* f558 = nullptr;                  // the member choosing
    Actor* f576 = nullptr;                  // the target under the cursor
    std::array<int, 64> f566{};             // the command list
    std::array<bool, 64> f567{};            // usable commands
    std::array<int, 21> f568{};             // cursors
    std::array<int, 640> f571{};            // list entries
    std::array<bool, 640> f572{};
    int f666 = 0, f667 = 0, f668 = 0;     // an effect the script chose for the impact (ops 111..114)
    int f597 = 0;                           // field magic to start (method_817)
    int f619 = 0, f620 = 0, f621 = 0, f622 = 0, f623 = 0, f624 = 0;   // reward modifiers, drop count
    std::array<int, 10> f625{}, f626{};     // dropped items, counts
    mpal::Bank palettes;                    // class_2's palettes of the image slots

    std::array<int, 256> ops_run{};         // coverage: battle-script ops executed (tools only)
    std::array<int, 64> kinds_run{};        // coverage: action kinds stepped (tools only)
private:
    // setup and actors
    void setup();                           // method_553 case 0
    void frame();                           // method_553 case 1
    bool waits();                           // method_642
    std::uint32_t held_ = 0;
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
    bool walk_to(Actor&, int x, int y, int frames, int then);   // method_744
    void enter(Actor&, int frames);         // method_745
    int atb_length(const Actor&) const;     // method_702
    void start_turn(Actor&);                // method_674
    bool low_hp(Actor&);                    // method_703
    int prio_of(const Actor&) const;        // method_645
    // the command window
    void read_keys(std::uint32_t pressed, std::uint32_t held);   // class_20: 885 held, 886 pressed, 888 repeat
    void clear_choice(Actor&);              // method_685
    Actor* command_pop();                   // method_676
    void open_command(Actor&);              // method_571
    void close_command(bool ok);            // method_572 (+ 573)
    void queue_command(Actor&, int command);   // method_684
    bool command_usable(const Actor&, int command) const;   // method_574
    void list_commands(Actor*);             // method_575 (+ 809)
    bool targetable(const Actor*) const;    // method_588
    bool target_mode(int mode);             // method_589
    void party_target_window();             // method_580
    void choose_target(int flags);          // method_587
    void after_command();                   // method_584
    void command_menu();                    // method_582
    // Layer 3b-2b (mobile_battle_list.cpp): the list screens, method_582 states 3..6.
    std::vector<int> list_for(const mparty::MemberStatus&, int command, bool all) const;   // class_20.method_872
    bool item_fits(const mdata::Command&, const mdata::Item&, bool battle) const;          // class_20.method_869
    void open_list(bool fresh);             // method_577
    void list_usable();                     // method_581
    int list_step();                        // method_583
    bool choose_item();                     // method_585
    void list_menu(Actor* cur);             // method_582 states 3..6
    using DrawQueue = std::function<void(int, std::function<void()>)>;
    void draw_list(const DrawQueue& add, mui::Painter& p);   // method_555 for states 3..6
    // Buffer 1 paints the list code makes (drawn by draw()): 1 = black over 0,160,240,136,
    // 2 = method_578's windows, 3 = method_579's windows with the caster's name.
    // ops 5..8: the bottom message (method_595 / 597): 5 = window over 0,160,240,136 and the pen
    // back to x 16; 6 = one character at the pen (y, colour), the pen advancing by its width;
    // 7 = the pen back to x 16 (a new line); 8 = the window alone (the message closed).
    struct ListPaint { int op; std::string name; int y = 0; std::uint32_t colour = 0xFFFFFFFFu; };
    int bottom_pen_ = 16;                   // field_584 (kept on the drawing side: it needs the font)
    void bottom_open(const std::string&);   // method_595
    void bottom_close();                    // method_596
    void bottom_step();                     // method_597
    // Layer 3b-4 (mobile_battle_script.cpp)
    bool f529 = false;                      // the background's palettes are fading
    std::array<mfx::Effect*, 2> f530{};     // background effects (method_611)
    const mdata::Magic* magic_or_null(int id) const;   // class_20.method_939
    void swap_picture(Actor&);              // field_86 = the other of field_818
    bool is_second(const Actor&, const mfx::Picture*) const;   // picture == field_817
    void palette_fade_group(int which, int colour, int s, int frames, bool reverse);   // method_802
    void tint_group(int which);             // method_803
    void show_group(int which, bool show);  // method_805
    void event_group(int which, bool on, bool revive);   // method_807
    void palette_flash(Actor*, int colour);  // method_756
    void palette_flash_targets(int colour); // method_757
    void palette_tint_targets(int colour);  // method_759
    void palette_fade(Actor*, int colour, int s, int frames, bool reverse);   // method_801
    void show_actor(Actor*, bool show);     // method_804
    void event_mark(Actor*, bool on, bool revive);   // method_806
    void background_tint(int colour, int s, int frames, bool reverse);   // method_610
    bool load_background(int bg, int palette);   // method_608
    bool background_effect(int layer, int bank, int entry, int variant);   // method_611
    void background_effect_stop(int layer); // method_612
    mfx::Effect* script_effect(int kind, int entry, Actor* a, Actor* t, int variant);   // method_800
    void background_step();                 // case 1's field_529 block (method_609 when a fade runs)
    void kind_cover(Actor&);                // method_769 (13)
    void kind_transform(Actor&);            // method_771 (21)
    void kind_appear(Actor&);               // method_772 (22)
    void kind_revive_all(Actor&);           // method_776 (29)
    void kind_self_destruct(Actor&);        // method_777 (32)
    void kind_pass_on(Actor&);              // method_778 (33)
    void monster_show(Actor&);              // method_671
    std::vector<ListPaint> list_paints_;
    bool cannot_act(Actor&);                // method_741
    bool step_forward(Actor&, int frames);  // method_746
    bool spell_allowed(const Actor&, int spell) const;   // method_752
    int combo_spell(Actor&, int kind, int id);   // method_724
    void kind_party(Actor&);                // method_766 (10)
    // magic
    int spell_cost(const Actor&, const mdata::Magic&) const;   // method_683
    void top_message_icon(const std::string&, int icon);   // method_593
    void shake_start(std::array<int, 7>&, int x, int y, int period);   // method_605
    void shake_stop(std::array<int, 7>&);   // method_606
    void shake_step(std::array<int, 7>&);   // method_607
    void flash_fade_to(int colour, int a0, int a1, int frames, bool reverse);   // method_602 on field_534
    void spell_targets(Actor&, const mdata::Magic&);   // method_753
    void spell_hits(Actor&);                // method_716
    void spell_damage(Actor&);              // method_719
    mfx::Effect* spell_effect(Actor& a, Actor& t, const mdata::Magic*, int layer);   // method_754
    void target_tint(Actor&, int colour, int delay);   // method_758
    void spell_animation(const mdata::Magic&, Actor&, bool tint_targets);   // method_755 (+ 759)
    void kind_cast(Actor&);                 // method_767 (2)
    void kind_spell(Actor&);                // method_763 (11)
    void kind_spell_show(Actor&);           // method_764 (12)
    void kind_scan(Actor&);                 // method_768 (14)
    // Layer 3c (mobile_battle_end.cpp).
    static void fade_to(std::array<int, 11>&, int colour, int a0, int a1, int frames, bool reverse);   // method_602
    void key_wait(int frames);              // method_643
    std::string sys_text(int index) const;  // class_20.method_950 with the battle's tags
    std::string expand(std::string) const;   // class_20.method_1052: the tags of field_879
    void victory();                         // method_566 (phase 3)
    void defeat();                          // method_567 (4)
    void escape();                          // method_568 (5)
    void fade_out();                        // method_569 (6)
    void warp_out();                        // method_570 (7)
    void result_window();                   // method_556 (field_546 = 2)
    void end_battle();                      // method_641 (field_546 = 3)
    struct ResultRow { int item, count, x, y; bool below_99; };
    std::vector<ResultRow> result_rows_;    // method_556 case 0's picture, painted into buffer 1 by draw()
    bool result_paint_ = false;
    struct Fill { int x, y, w, h, prio; };
    std::vector<Fill> frame_fills_;         // black class_0.method_21 fills queued by this frame's update
    int top_icon_ = 0;
    static constexpr std::array<int, 2> row_commands{{3, 4}};   // field_523
    std::uint32_t k885_ = 0, k886_ = 0, k888_ = 0, k889_ = 0;
    int k890_ = 0;
    bool buffer1_ready_ = false;
    void drop_action(Actor&);               // method_738
    std::array<int, 8>& action_row(Actor&); // field_796[field_797], throwing like the jar
    void end_action(Actor&);                // method_739
    // layer 3: actions and their presentation
    void escape_keys(bool& skip);           // case 1's held-key block (escape, field_608 bit 0)
    bool show_damage();                     // case 1's field_592 block; true: the frame ends there
    bool apply_damage();                    // case 1's field_595 block; true: no scheduler this frame
    void act(Actor&);                       // the scheduler's dispatch on field_796[field_797][0]
    void kind_fight(Actor&);                // method_765 (1)
    void kind_return(Actor&);               // method_761 (16)
    void kind_damage(Actor&);               // method_762 (17)
    void kind_monster(Actor&);              // method_770 (18)
    void finish_action(Actor&);             // method_740
    mfx::Effect* effect(int bank, int entry, Actor* a, Actor* t, int variant = -1, int prio = 7);   // method_636
    mfx::Effect* status_effect(int entry, Actor&);   // method_638
    mfx::Effect* hit_effect(int entry, Actor&);      // method_639
    mfx::Effect* number_effect(Actor&, bool hp);     // method_727
    void swing(Actor&);                     // method_750
    void impact(Actor&, bool all);          // method_751
    void flash_actor(Actor&);               // method_760
    void tint(Actor&);                      // method_659
    void release_stand(Actor&);             // method_743
    void hide_overlay(Actor&);              // method_660
    bool home(Actor&, int frames, bool keep_facing);   // method_745
    static void clear_action(Actor&);       // method_686
    void reset_turn(Actor&);                // method_673
    void kill(Actor&, bool hooks);          // method_667
    void revive(Actor&);                    // method_666
    void clear_status(Actor&);              // method_662 (+ 663 / 664 / 665 / 661)
    void reward(Actor&);                    // method_670 (+ 669)
    void vanish(Actor&);                    // method_672
    void after_ko(Actor&);                  // method_657
    void reshape(Actor&, int model, int palette, bool restart);   // method_658
    void field_magic_end(bool wait);        // method_817
    void sync_math();                       // Math's copies of field_635..639 / 539 / 609
    void unsync_math();
    void set_phase(int p) { f549 = p; f550 = f551 = f552 = 0; }   // method_559
    void atb();                             // method_565
    void status_ticks(bool& blocked);       // method_565's battle-wide and timed statuses
    int battle_end() const;                 // method_560
    bool end_check();                       // method_561
    bool party_can_act() const;             // method_563
    static bool can_act(const Actor&);      // method_675
    void command_queue(Actor&);             // method_677
    Actor* ready_pop();                     // method_678
    void ready_push(Actor&);                // method_679
    bool auto_command(Actor&);              // method_564
    void cancel_charge(Actor&);             // method_811
    void show_damage_flag(bool all) { sync_math(); math_.build_targets(nullptr); unsync_math(); f592 = true; f593 = all; }   // method_725
    void commit_flag(bool all) { f595 = true; f596 = all; }               // method_728
    bool petrify_step(Actor&, int step);   // method_729
    void end_timer663(Actor&);              // method_663
    void end_timer664(Actor&);              // method_664
    void end_timer665(Actor&);              // method_665
    void field_status();                    // method_816
    // VM
    bool script_start(int bank, Actor* a, int mode, int id);   // method_782
    void script_pop() { if (f670 >= 0) --f670; }                // method_783
    bool scripting() const { return f670 >= 0; }               // method_784
    bool script_run();                                          // method_785
    bool script_hook(int hook, int id) const;                   // method_781
    void set_flag(int bank, int key, bool on);                  // method_786
    bool flag(int bank, int key);                               // method_787
    void set_value(int bank, int key, int value);               // method_788
    int value(int bank, int key);                               // method_789
    int param(const Actor*, int key);                           // method_790
    void set_status(int field, int value);                      // method_791
    int status(int field);                                      // method_792
    Actor* selected();                                          // method_793
    Actor* search(int kind, int id);                            // method_794
    Actor* free_place();                                        // method_779
    void join(int slot, int member);                            // class_10.method_286: into the party's formation
    bool target(int mode);                                      // method_795
    void load_targets(int slot);                                // method_796
    static void attack_bits(Actor*, int bits);                  // method_797
    static void clear_attack_bits(Actor*);                      // method_798
    bool set_action(int type, int id);                          // method_799
    Actor* find(int id, int side);                              // method_780
    // targets
    void clear_targets() { f634 = 0; f635.fill(nullptr); }     // method_687
    bool add_target(Actor*, int flags);                         // method_690
    bool dead_targets(int side, int flags);                     // method_691
    bool random_target(int side, int flags);                    // method_692
    void build_targets(int mode, Actor* self, Actor* preset, int flags);   // method_693
    void restore_targets();                                     // method_694
    bool wears(const Actor&, int bits) const;                   // method_680
    // actions
    int action_index(const Actor&) const;                       // method_733
    void queue_action(Actor&, int kind, bool keep_overlay);     // method_734
    void push_action(Actor&, int kind);                         // method_736
    // messages
    void top_message(const std::string&, int time);             // method_592
    void top_tick();                                            // method_594
    std::string sys(int index) const;                           // class_20.method_950
    std::string bem(int index) const;                           // bem.dat (field_527)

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
    struct Slot { std::optional<doja::assets::PalettedImage> src; Image img; bool valid = false; };
    mutable std::array<Slot, 26> slots_{};  // class_20.field_1033 (pictures with live palettes)
    void set_slot(int slot, std::optional<doja::assets::PalettedImage>);
    std::unique_ptr<mfx::ChapterImages> effect_images_;   // effect layers' pictures (engine slots >= 26)
    Image buffer0_{256, 336, 0xFF000000u};  // class_20.method_1062(0)
    bool buffer_dirty_ = true;
    std::array<std::array<int, 2>, 5> f660{};
    doja::Bytes section15_, weapons_;
    int ready_ = -1;
    Stop stop_ = Stop::none;
    bool volume_key_ = false;
    std::string error_;
    doja::Bytes bsc_;                       // field_669
    std::vector<std::string> bem_;          // field_527
    std::string top_text_, empty_;
    Image buffer1_{240, 320, 0xFF000000u};  // class_20.method_1062(1): message windows
    bool top_dirty_ = false;
    std::vector<std::string> unported_;
    void unported(const char* what);
};
}  // namespace trainman::mbattle
