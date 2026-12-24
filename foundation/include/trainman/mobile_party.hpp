#pragma once
// FFL Mobile party state: MEMBER_STATUS (class_7, jar class m) and the GameClass (class_20)
// party, inventory and learned-ability statics, with the progression routines.
// Authority: the jar. Progression (level_for_exp, SetJobStatus with InitMemberAbilitySlot,
// SetMemberEquipStatus, AddMemberSlotAbility, magic/ability learned tests, AddAp) is ported
// from FFOracle ffd/mobile/progression.py, which is jar-verified (HIGH); it follows the jar
// where the research decompile is older (per-item 99 clamp, 26/27 maximum rule, 32-entry
// modifier block, InitMemberAbilitySlot). New Game setup (method_860 + method_932) and the
// slot-ability helpers (method_911/915/916) are read from the research decompile (MEDIUM).
#include "trainman/mobile_data.hpp"
#include <array>
#include <string>
#include <utility>
#include <vector>

namespace trainman::mparty {
using mdata::Tables;

struct MemberStatus {                // class_7; field names follow the research decompile
    std::string name;                // f171
    int id = 0;                      // f172 (0..19)
    int f173 = 0;                    // graphics variant
    int side_mask = 0;               // f174 (1 Light, 2 Dark)
    int hand = 0;                    // f175 dominant hand
    int job = 0;                     // f176
    int exp = 0;                     // f177
    int hp_bonus = 0, mp_bonus = 0;  // f178, f179
    std::array<int, 7> flat{};       // f180 HP MP STR SPD VIT INT MND
    std::array<int, 5> equip{};      // f181 R, L, head, body, accessory
    int equip_lock = 0;              // f182
    std::array<std::uint8_t, 64> magic_bits{};     // f183
    std::array<std::uint8_t, 16> ability_bits{};   // f184
    int ability_selection = 0;       // f185
    int sheet = 0, palette = 0, record = 1;         // f186 gfx, f187 palette, f188 field record
    int gfx_base = 0, gfx_palette = 0, chara_flags = 0;   // f189, f190, f191
    bool custom_gfx = false;         // f192
    int f193 = 0, f194 = 0, f195 = 0, hero = 0;     // f196 hero byte
    std::array<int, 20> job_level{}, job_cap{}, job_points{};   // f197 (s8), f198 (s8), f199 (s16)
    int level = 0;                   // f200 (level - 1)
    int hp = 0, mp = 0;              // f201, f202
    int condition = 0;               // f203 status word
    int f204 = 0, f205 = 0, f206 = 0, f207 = 0;
    int row = 0;                     // f208 back row
    std::array<int, 32> mods{};      // f209 modifier block (32 in the jar build)
    std::array<int, 7> f210{}, f211{};
    std::array<int, 13> totals{};    // f212 maxHP maxMP STR SPD VIT INT MND ATK HIT DEF EVA MDEF MEVA
    std::array<int, 2> f213{}, f214{}, f215{}, f216{}, f217{}, f218{}, f219{}, f220{};
    std::array<int, 5> f221{};
    std::array<int, 3> f222{};
    int f223 = 0, f224 = 0, f225 = 0;
    std::array<int, 20> f226{}, f227{};
    std::array<std::uint8_t, 64> f228{};   // castable spell bits
    int f229 = 0; std::array<int, 6> f230{};
    int f231 = 0; std::array<int, 6> f232{};
    int f233 = 0; std::array<int, 128> f234{};
    int f235 = 0; std::array<int, 64> f236{};
    int f237 = -1;
    std::array<int, 4> f238{{-1, -1, -1, -1}}, f239{{-1, -1, -1, -1}};
    std::array<int, 21> f240{};
    MemberStatus() { f240.fill(-1); }
};

struct GameState {                   // class_20 statics the field and battle share
    std::array<MemberStatus, 20> members{};          // f993
    int member_count = 0;                            // f992
    std::array<std::array<int, 5>, 2> slots{{{-1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1}}};   // f998
    int side = 0;                                    // f997 party side
    int item_side = 0;                               // f1006 (method_882)
    std::array<int, 2> gil{};                        // f999
    std::array<std::array<int, 640>, 2> items{}, item_order{};   // f1007, f1008
    std::array<std::array<std::uint8_t, 32>, 2> side_magic{};    // f1000
    std::array<std::array<std::uint8_t, 16>, 2> side_abilities{};  // f1001
    std::array<std::uint8_t, 3> unlocked_jobs{};     // f1002
    std::array<int, 5> memory_pool{{10, 10, 10, 10, 10}};   // f1049
    int max_level = 98, max_job_level = 20, f986 = 0;      // f984 = v946, f985 = v949, f986 = v950
    int battle_speed = 2, message_speed = 2;         // f975, f976 (battle field_524 / 525 index)
    int f974 = 0, f977 = 0, f978 = 1, f996 = 0;
    std::array<int, 3> f1005{};

    // Party slot queries on the current side (method_894 / method_290 / method_291).
    int member_at(int slot) const { return slot >= 0 && slot < 5 ? slots[std::size_t(side)][std::size_t(slot)] : -1; }
    MemberStatus* at(int slot) { const int m = member_at(slot); return m >= 0 && m < 20 ? &members[std::size_t(m)] : nullptr; }
    int slot_of(int member) const;
    int free_slot() const;
    int leader_slot() const;         // method_928(0, 1): first slot whose member can act
};

class Progression {                  // ffd.mobile.progression.Ctx + the routines
public:
    Progression(const Tables& tables, GameState& state) : t_(tables), g_(state) {}
    int level_row(int level, int k) const;                       // method_931
    int level_for_exp(int exp) const;                            // method_922
    bool job_unlocked(int job) const;                            // method_993
    void unlock_job(int job);                                    // method_994
    bool magic_learned(const MemberStatus&, int id) const;       // method_999
    bool ability_learned(const MemberStatus&, int id) const;     // method_1007
    static void learn_magic(MemberStatus&, int id);              // method_1001
    static void learn_ability(MemberStatus&, int id);            // method_1009
    void job_status(MemberStatus&, bool reset_abilities);        // method_907 (+ method_918)
    void equip_status(MemberStatus&);                            // method_918
    void innate_slots(MemberStatus&, bool clear_selection);      // jar InitMemberAbilitySlot
    void change_job(MemberStatus&, int job, bool unequip);       // method_903
    void merge_sides();                                          // method_897: side 1's bag, gil and lists join side 0's
    bool slot_fits(const MemberStatus&, int slot, int ability) const;   // method_911
    bool set_slot(MemberStatus&, int slot, int ability);        // method_915
    void clear_slot(MemberStatus&, int slot);                   // method_916
    // AddAp (method_926) for party slot `slot`; returns (level gained, reported (kind, id)).
    std::pair<bool, std::vector<std::pair<int, int>>> add_ap(int slot, int ap);
    // method_860 + method_932: reset and build the chapter's members from chara_set.dat.
    void new_game(const doja::Bytes& chara_set, const mdata::ChapterRecord& chapter, int chapter_id);
    int add_item(int id, int count);                             // method_888 (the bag of field_1006's side): what did not fit
    void sort_bag(int side);                                     // method_883: drops what is no item, orders the rest
    // class_5 (equipment): slot 0 / 1 hands, 2 head, 3 body, 4 accessory; member = field_993 index.
    bool slot_free(int slot, int member) const;                  // class_5.method_159
    bool can_equip(int item, int slot, int member, bool strict) const;   // class_5.method_160
    bool unequip(int slot, int member);                          // class_5.method_157 (back to the bag)
    bool equip(int item, int slot, int member);                  // class_5.method_156 (from the bag)
    int equip_refused = 0;                                       // class_5.field_105 (set when a swap does not fit)
private:
    void add_ability(MemberStatus&, int id);                     // method_917
    void modifier(MemberStatus&, int kind, int value);
    static void reset_markers(MemberStatus&);                    // method_1148
    const Tables& t_;
    GameState& g_;
};
}  // namespace trainman::mparty
