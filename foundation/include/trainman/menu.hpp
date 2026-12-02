#pragma once
#include "trainman/field.hpp"
#include <array>
#include <map>

namespace trainman::menu {
enum Label : unsigned {
    jobs, abilities, items, magic, equipment, status, order, config, suspend, save,
    title, back, confirm, read_only, empty, language, scale, help, fullscreen,
    right_hand, left_hand, head, body, accessory, level, hp, mp, strength, speed,
    vitality, intelligence, mind, attack, hit, defence, evade, magic_defence,
    magic_evade, experience, gil, time, details, japanese, english, on, off,
    controls, settings_hint, status_hint, item_hint, equipment_hint, label_count
};
struct Glyph { std::uint32_t codepoint = 0; unsigned advance = 0; };
struct Item { unsigned id = 0, count = 0; std::string name, description; };
struct Member {
    unsigned id = 0, level = 1, hp = 0, mp = 0, experience = 0;
    std::array<unsigned, 13> totals{};
    std::array<unsigned, 5> equipment{};
    std::string name, job;
    field::Surface sprite;
};
struct Data {
    std::array<std::array<std::string, 2>, label_count> labels;
    std::array<std::array<unsigned, 2>, 10> command_positions{};
    std::string location;
    unsigned gil = 0;
    std::vector<Member> members;
    std::vector<Item> items;
    std::vector<unsigned> inventory;
    std::vector<Glyph> glyphs;
    field::Surface atlas;
    std::map<std::uint32_t, std::size_t> glyph_index;
    const Item* item(unsigned id) const;
};
std::vector<std::uint32_t> utf8(const std::string&);
Data parse(const doja::Bytes&);
Data load(const std::filesystem::path&);
enum class Screen : unsigned { closed, root, member_select, inventory, item_details, equipment, status, settings };
enum class Input { up, down, left, right, confirm, back };
class Controller {
public:
    Controller(unsigned members, unsigned inventory);
    bool open(bool field_idle);
    void input(Input);
    bool active() const { return screen_ != Screen::closed; }
    Screen screen() const { return screen_; }
    unsigned command() const { return command_; }
    unsigned member() const { return member_; }
    unsigned item() const { return item_; }
    unsigned equipment_slot() const { return slot_; }
    unsigned page() const { return page_; }
    unsigned setting() const { return setting_; }
    unsigned language() const { return language_; }
    unsigned scale() const { return scale_; }
    bool help() const { return help_; }
    bool fullscreen() const { return fullscreen_; }
    void sync_display(bool help, bool fullscreen) { help_=help;fullscreen_=fullscreen; }
    static bool enabled(unsigned command);
private:
    Screen screen_ = Screen::closed;
    unsigned members_, inventory_, command_ = 2, member_ = 0, item_ = 0, slot_ = 0;
    unsigned page_ = 0, setting_ = 0, language_ = 0, scale_ = 2;
    bool help_ = true, fullscreen_ = false;
};
} // namespace trainman::menu
