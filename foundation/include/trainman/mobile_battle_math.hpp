#pragma once
// FFL Mobile battle resolution: the actor (class_17, jar class b) and the damage / hit /
// status routines of class_16 (jar class c). Ported from FFOracle ffd/mobile/battle.py, whose
// routines are verified against the original jar under the JVM oracle (HIGH); the 90 exported
// jar vectors replay in trainman_battle_math_contracts. Integer semantics are Java int.
#include "trainman/mobile_data.hpp"
#include "trainman/mobile_party.hpp"
#include "trainman/mobile_rng.hpp"
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace trainman::mbattle {

struct Actor {                                    // class_17; numbers = research decompile fields
    bool f683 = false;                            // present
    int f684 = 0;                                 // slot (0-4 party, 5-12 enemies)
    mparty::MemberStatus* f685 = nullptr;         // member
    int f686 = 0, f687 = 0, f688 = 0;             // member / monster id, side (0 party), script id
    int f689 = 0, f690 = 0, f691 = 0;
    int f692 = 0, f693 = 0, f694 = 0, f695 = 0, f696 = 0;   // level, max HP, HP, max MP, MP
    int f697 = 0, f698 = 0, f699 = 0, f700 = 0;   // STR, VIT, INT, MND
    int f701 = 0, f702 = 0, f703 = 0, f704 = 0, f705 = 0, f706 = 0, f707 = 0, f708 = 0;
    // weapon attack, enemy power, hit %, DEF, EVA, MDEF, MEVA, SPD
    std::array<int, 5> f709{};                    // elements: attack, weak, half, null, absorb
    std::array<int, 3> f710{};                    // race: killer, membership (bit7 undead), resist
    int f711 = 0, f712 = 0, f713 = 0, f714 = 0, f715 = 0;   // on-hit status, chance, immunity, timed immunity, auto timed
    int f716 = 0, f717 = 0, f718 = 0, f719 = 0, f720 = 0;   // row, boss class, damage rate %, element / race override
    int f721 = 0, f722 = 0, f723 = 0, f724 = 0, f725 = 0;   // status, state, result, act, inflicted
    int f726 = 0, f727 = 0, f728 = 0, f729 = 0;   // pending / committed HP and MP deltas
    int f730 = 0, f731 = 0, f732 = 0, f733 = 0, f734 = 0;   // status removal / add (pending, committed), timed mask
    std::array<int, 18> f735{};                   // timed durations
    int f736 = 0, f737 = 0, f738 = 0, f739 = 0, f740 = 0, f741 = 0, f742 = 0, f743 = 0;
    bool f744 = false;
    int f745 = 0;
    std::array<int, 2> f746{}, f747{};            // hand item ids / types
    int f748 = 0, f749 = 0, f750 = 0;             // hand in use (-1 both), hand index, weapon in use
    int f753 = 0, f754 = 0, f755 = 0, f756 = 0, f757 = 0, f758 = 0, f759 = 0, f760 = 0;
    std::array<int, 44> f761{};                   // timers / boosts
    std::array<bool, 16> f762{};
    std::array<int, 16> f763{};
    std::array<int, 64> f764{};
    std::array<bool, 64> f765{};
    int f766 = 0;
    std::array<int, 4> f767{};
    int f768 = 0, f769 = 0, f770 = 0, f771 = 0, f772 = 0, f773 = 0, f774 = 0;
    std::array<int, 4> f775{}, f776{};
    std::array<Actor*, 4> f777{};
    int f778 = 0, f779 = 0, f780 = 0, f781 = 0, f782 = 0;
    std::array<int, 4> f783{}, f784{};
    std::array<Actor*, 4> f785{};
    int f786 = 0;
    Actor *f787 = nullptr, *f788 = nullptr, *f789 = nullptr;
    int f790 = 0, f791 = 0, f792 = 0;
    bool f793 = false, f794 = false, f795 = false;
    std::array<std::array<int, 8>, 8> f796{};
    int f797 = 0;
    Actor* f798 = nullptr;
    std::int64_t f799 = 0;
    bool f800 = false, f801 = false, f802 = false, f803 = false, f804 = false, f805 = false;
    bool f806 = false, f807 = false, f808 = false, f809 = false, f810 = false;
    int f811 = 0, f812 = 0, f813 = 0, f814 = 0, f815 = 0;
    bool has_sprite = false;                      // f816 != null (the battle sprite object)
};

// Thrown where the original throws (ArithmeticException, ArrayIndexOutOfBounds, NullPointer).
struct JavaException : std::runtime_error { using std::runtime_error::runtime_error; };

class Math {                                      // ffd.mobile.battle.MBattle
public:
    Math(const mdata::Tables* tables, doja::MobileRandom* rng) : t_(tables), rng_(rng) {}
    std::vector<Actor*> selected;                 // c.d (class_16.field_637), first c.ap entries
    std::array<Actor*, 13> cover{};               // c.e (field_639)
    std::vector<Actor*> targets;                  // c.c (field_635)
    std::array<int, 17> side{}, side2{};          // c.n (field_539) side modifiers
    int flags = 0;                                // c.S (field_609)
    std::vector<Actor*> actors;                   // c.a (field_540)
    int field_magic = 0;                          // c.N (field_597)
    int speed = 45;                               // c.Q (field_605)
    const mparty::MemberStatus* members = nullptr;          // j.a (class_20.field_993) for equip_flag
    std::size_t member_count = 0;
    std::vector<mdata::Magic>* magic_override = nullptr;    // tests: synthetic magic records

    int rand(int n);
    int stat(const Actor&, int k, int which);                  // method_818
    int element_point(Actor& t, int elem);                     // method_704
    static int race_point(const Actor& t, int race);           // method_705
    static int mod_up(const Actor&, int v, int k);
    static int mod_down(const Actor&, int v, int k);
    int revision(Actor&, int v, bool phys);                    // method_706
    bool equip_flag(const Actor&, int mask);
    int phys_damage(Actor& a, Actor& t, int pct);              // method_710
    void clamp_hp_delta(Actor&);                               // method_708
    void add_hp(Actor*, int v);                                // method_707
    void add_mp(Actor*, int v);                                // method_709
    void build_targets(Actor* a);                              // method_695
    int live_targets() const;                                  // method_697
    static int split_damage(int side, int v, int n);           // method_696
    bool physical_hit(Actor& a, Actor& t);
    void normal_attack(Actor& a, bool heal);                   // method_711
    int magic_power(Actor& a, bool use_int);                   // method_714
    void spell_attack(Actor& a, bool use_int, bool heal, int power);   // method_712
    bool magic_hit(Actor& a, Actor& t, bool retry);            // method_713
    void select_hand(Actor* a, int hand);                      // method_749
    int ability_damage(Actor& a, Actor& t);                    // method_715
    static bool add_status(int mask, Actor& t, bool force);    // method_717
    static void dispel(Actor& t);                              // method_718
    void rebuild_side_mods();                                  // method_816
    bool timed_status(Actor& t, int k, int time, int n);
    void magic_damage(Actor& a, Actor& t);                     // method_720
    void magic_attack(Actor& a);                               // method_721
    const mdata::Item* item(int id) const;
    const mdata::Magic& spell(int id) const;
private:
    int mdef_reduce(Actor& t, int d, bool neg);
    void hp_effect(Actor& a, Actor& t, const mdata::Magic& m);
    void mp_effect(Actor& a, Actor& t, const mdata::Magic& m);
    const mdata::Tables* t_;
    doja::MobileRandom* rng_;
};

// Field access by decompile number (vectors, traces). Arrays and references are separate.
int* actor_int(Actor&, int number);
bool* actor_bool(Actor&, int number);
}  // namespace trainman::mbattle
