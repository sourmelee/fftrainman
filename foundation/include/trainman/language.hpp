#pragma once
// The game's texts in another language (ENHANCEMENT, opt-in): a pack that FFOracle makes from the player's own Android file
// (tools/chapter_rebuilder.py, ffd/bridge/language.py there). The Japanese text is the key, so the chapter files stay as they are and everything
// that no pack knows stays Japanese. Without a pack in use nothing changes: the comparison tools never load one.
// See docs/trainman/ENGLISH.md.
#include "trainman/mobile_import.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace trainman::lang {
enum Domain { story, speaker, system, battle, place, character, japanese_name, help, name = 16, description = 32 };   // the last two: + section of boot_data
constexpr int any_chapter = 255, letters = 37;                               // half-width letters in a line of the message window

class Pack {
public:
    explicit Pack(const doja::Bytes&);                                       // throws std::runtime_error when it is none
    const std::string* find(int domain, const std::string& japanese, int chapter = any_chapter, int number = -1) const;
    const std::string& code() const { return code_; }
    std::size_t size() const { return texts_.size(); }
private:
    std::string code_;
    std::unordered_map<std::uint64_t, std::string> texts_;
};
void load(std::shared_ptr<const Pack>);                                      // the pack at hand (null = none)
void use(bool);                                                              // whether its texts are shown
const Pack* loaded();
bool active();
// The translation, or the text itself.
std::string tr(int domain, const std::string& japanese, int chapter = any_chapter, int number = -1);
std::string shown_name(const std::string&);                                  // a member's name as the language in use has it, from either
std::string stored_name(const std::string&);                                 // and as saves hold it: Japanese, unless the player chose it
std::string wrap(const std::string&, int columns);                           // new line breaks between words; ASCII is one column, all else two
std::uint64_t key(const std::string& japanese, int number = -1);
// For the probes: TRAINMAN_LANGUAGE names a pack, which is then in use; the messages of sysmes.dat are translated in place.
void from_environment(std::vector<std::string>& sysmes);
}  // namespace trainman::lang
