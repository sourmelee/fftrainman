#pragma once
// Native port of the Mobile menus (`class_5`, decompile `o`): the main menu and its screens
// (jobs, abilities, items, magic, equipment, status, formation, options, help), shops, the party
// chooser and name entry, with the list helpers and the dialog of `class_20` they use.
// Statics keep their decompile numbers so the port can be read against the source. Drawing
// follows FFOracle's jar-verified model ffd/mobile/menu_text.py; the logic is reimplemented from
// the research decompile and the jar. Spec and evidence: docs/trainman/MOBILE_MENU.md.
#include "trainman/mobile_field.hpp"
#include "trainman/soft_keys.hpp"
#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace trainman::mmenu {
using doja::assets::Image;
using mfield::Input;
using Member = mparty::MemberStatus;

// What the menu needs done outside it; the shell answers with resume().
enum class Want { none, save, suspend, title };

class Menu {
public:
    Menu(mfield::Field&, mui::JarImages);
    // The screen a field request names (class_5.method_85 with field_310's codes).
    void open(const mfield::Field::UiRequest&);
    // One main-loop frame (the dialog, or method_87, or the closing method_86). False once closed.
    bool update(const Input&);
    bool open() const { return f91_; }
    bool entering_name() const { return f91_ && f93 == 15 && !dialog_.on && !f92_ && f100 == 0; }
    void draw(Image& screen, const field::PanelFont&);

    Want want = Want::none;
    void resume(bool done);                                      // the save / suspend the menu asked for ended
    std::vector<std::pair<int, int>> sound_requests;             // (1, id) class_1.method_37, (7, id) method_38
    int volume = 2;                                             // class_20.field_903, kept by the shell
    mui::SoftKeys labels;                                       // this frame's method_1060
    bool volume_changed = false;
    std::int64_t play_seconds = 0;                               // field_973 / 1000
    int frame = 0;                                              // class_20.field_883, the main loop's frame counter (blinks)
    // The state a run is compared by (tools/trainman/verify_menu.py).
    std::vector<std::pair<std::string, std::vector<int>>> observe() const;

private:
    friend struct MenuDraw;
    mfield::Field& field_;
    mparty::GameState& g_;
    const mdata::Tables& t_;
    mparty::Progression prog_;
    mui::JarImages jar_;
    doja::Bytes layout_, btlanm_;
    Input in_;
    bool pressed(std::uint32_t m) const { return (in_.pressed & m) != 0; }
    bool repeat(std::uint32_t m) const { return (in_.repeat & m) != 0; }
    void se(int id) { sound_requests.push_back({1, id}); }
    void se2(int id) { sound_requests.push_back({7, id}); }

    // ---- class_20: the dialog (method_1124..1132)
    struct Dialog {
        bool on = false, keep = false;                           // field_1052, 1053
        int choice = 0, state = 0, result = 0, cursor = 0, keys = 0, sound = -1;   // 1054, 1055, 1058, 1059, 1060, 1062
        bool dim = false;                                       // 1061
        std::string text;                                       // 1057
    } dialog_;
    void ask(int choice, const std::string& text, int cursor, int keys, bool dim);
    void dialog_frame();

    // ---- class_20: lists
    int f914 = 0, f915 = 0, f916 = 0, f917 = 0, f918 = 0;
    std::vector<int> f919, f920;                                // 641 / 640 entries
    std::array<std::uint32_t, 20> f921{};
    std::array<std::int64_t, 640> f922{};
    int f1003 = 0;
    std::array<int, 128> f1004{};
    int f1021 = 0, f1048 = 0;
    std::vector<char> f1022;
    std::vector<int> f1023;
    bool shown(int k) const { return (f921[std::size_t(k / 32)] >> (k % 32) & 1) != 0; }   // method_881
    void show(int k) { f921[std::size_t(k / 32)] |= 1u << (k % 32); }
    int bag_list();                                             // method_868
    void waiting_list();                                        // method_867
    void known_abilities(const Member&);                        // method_908(.., false)
    void sort_abilities(int order);                             // method_909
    void used_abilities(const Member&);                         // method_870
    bool ability_used(int id) const { return shown(id - 1); }   // method_871
    void magic_commands(const Member&);                         // method_910
    int command_list(const Member&, int command, bool all);     // method_872
    void magic_list(const Member&, int command);                // method_873
    bool magic_input(int columns);                              // method_874
    int equip_input(int height);                                // method_876
    void sell_input();                                          // method_878
    void sort(std::vector<int>& values, int from, int to);     // method_887 over field_922
    void sort_bag();                                            // method_884
    bool removes_slots(int ability) const;                      // method_913
    bool would_remove(const Member&, int slot, int ability) const;   // method_914
    int room_for(Member&, int slot, int ability);               // method_912
    Member* at(int slot) { return g_.at(slot); }                // method_929
    int slot_from(int slot, int step) const;                    // method_928
    void heal_hp(int slot, int n);                              // method_899
    void heal_mp(int slot, int n);                              // method_900
    int power(const Member&) const;                             // method_919

    // ---- class_5
    bool f91_ = false, f92_ = false;
    bool volume_key_ = false;                                   // class_20.field_902: this frame's screen lets soft key 1 change the volume
    bool volume_step_ = false;                                  // the key was pressed: the main loop steps the volume after the paint
    int f93 = 0, f94 = 0, f95 = 0;
    std::array<int, 6> f97{};
    int f98 = 0, f99 = 0, f100 = 0, f101 = -1, f102 = 0, f103 = 0;
    std::array<int, 20> f104{};
    int f105 = 0, f106 = 0, f107 = 0;
    bool f108 = false;
    int f109 = 0, f110 = 0, f111 = -1, f112 = -1, f113 = 0;
    std::array<int, 5> f114{};
    int f115 = 0;
    bool f116 = false, f117 = false, f118 = false;
    int f119 = 0;
    std::array<int, 13> f120{}, f121{};
    std::array<int, 20> f122{};
    int f123 = 0, f124 = 0, f125 = 0, f126 = 0;
    int f128 = 0;
    std::array<std::string, 9> f129;                        // five letters; nine half-width ones in another language (ENHANCEMENT)
    int name_length_ = 5;
    std::array<std::array<int, 10>, 10> f130{};
    int f131 = 0;
    std::string f132, f133, f135;
    int f134 = 0;
    bool f136 = false;
    int f137 = 0, f141 = 0;
    std::array<int, 8> f145{};
    std::array<int, 6> f146{}, f147{};
    // shop registers (class_20.field_925..928)
    bool magic_shop_ = false;
    std::vector<int> goods_;                                    // field_928 (16)
    int stock_ = 0;                                             // field_926
    std::string keeper_;
    // sprites (field_143, field_144) and the sheets they show
    std::array<mfx::Picture, 20> f143;
    std::array<int, 20> f144{};
    struct Sheet { int sheet = 0, palette = 0; bool valid = false; };
    std::array<Sheet, 24> sheets_{};
    mutable std::map<std::pair<int, int>, std::optional<Image>> images_;
    const Image* sheet_image(int slot) const;
    int sprite(const Member&, int k, int slot, bool field, bool jobs, int condition);   // class_16.method_648
    // help (class_20.field_1131..1133)
    std::vector<std::vector<std::string>> help_;

    void start(int code);                                       // method_85
    bool step();                                                // method_87
    void enter();                                               // method_88
    void party_sprites(bool jobs);                              // method_163
    void party_sprite(int slot, bool jobs);                     // method_164
    void field_sprite(const Member&, int slot, int k);          // method_165
    void drop_sprite(int k);                                    // method_166
    void job_list(Member&);                                     // method_89
    void stats(const Member&, bool after);                      // method_90
    bool mastered(const Member&, int job) const;                // method_91
    static int hand_flags(const Member& m) { return m.f206 & 7; }   // method_92
    void open_abilities(Member&);                               // method_95
    bool strip_and_refit(Member&);                              // method_96
    void open_seed();                                           // method_98
    void main_screen();
    void jobs_screen();
    void abilities_screen();
    bool items_screen();
    bool magic_screen();
    void equip_screen();                                        // method_99
    void order_screen();                                        // method_100
    void options_screen();                                      // method_101
    void suspend_screen();                                      // method_109
    void open_help(int first, int page, int back, bool index);  // method_104
    bool help_screen();                                         // method_105
    bool help_back();                                           // method_106
    bool shop_info(int item);                                   // method_110
    int sell_price(const mdata::Item& it) const { return (it.f269 & 16) ? 1 : it.f259 / 2; }   // method_111
    bool buying() const { return f100 > 0 && f100 <= 5; }       // method_112
    bool selling() const { return f100 >= 6 && f100 <= 8; }     // method_113
    void shop_reset();                                          // method_114
    bool shop_screen();                                         // method_115
    bool party_screen();                                        // method_126
    void name_reset();                                          // method_128
    void name_table(int hiragana);                              // method_129
    bool name_screen();                                         // method_130
    bool member_input(int mode);                                // method_131
    void stats_before(int member);                              // method_132 + the copy into field_120
    void stats_of(int member);                                  // method_132
    void preview(int member, int slot, int item);               // method_133
    static bool wearable(const mdata::Item* it) { return it && it->f258 > 0 && it->f258 < 24 && it->f258 != 15; }   // method_140
    bool row_enabled(int k) const;                              // method_151
    void play(int k, int anim) { f143[std::size_t(k)].play(anim); }   // method_152
    bool bag_has_room(int member) const;                        // method_153
    int strip(int slot);                                        // method_154
    void equip_list(int slot, int member, bool none, int order);   // method_155
    bool two_handed(int slot, int member) const;                // method_158
    bool refit(Member&);                                        // method_161
    bool cast(int magic, bool pay);                             // method_162
    int step_value(int v, int n, bool wrap) const;              // method_167
    int step_count(int v, int limit) const;                     // method_168
    void scroll(int v, int n, int rows);                        // method_169
    void shop_magic(int magic);                                 // method_170
    void shop_item(int item, int selling);                      // method_171
    void bag_rows();                                            // method_172
    bool discard(int row, bool ask_first);                      // method_173
    const mdata::Item* item(int id) const { return id >= 0 && std::size_t(id) < t_.items.size() ? &t_.items[std::size_t(id)] : nullptr; }
    int bag_at(int k) const { return g_.item_order[std::size_t(g_.item_side)][std::size_t(k)]; }
    int count_of(int id) const { return g_.items[std::size_t(g_.item_side)][std::size_t(id)]; }
    int gil() const { return g_.gil[std::size_t(g_.item_side)]; }
    void pay(int n);                                            // method_893
    // text (class_20.method_950 / 1052 with the user registers)
    std::array<int, 16> u_int_{};
    std::array<std::string, 16> u_str_;
    std::string sys(int id) const { return jar_.sysmes && id >= 0 && std::size_t(id) < jar_.sysmes->size() ? (*jar_.sysmes)[std::size_t(id)] : std::string(); }
    std::string expand(const std::string&) const;
    std::string text(int id) const { return expand(sys(id)); }
    Image buffer_;                                              // class_0's off-screen image 1: the still parts
};
}  // namespace trainman::mmenu
