#pragma once
// The chapter files that lie in one folder (or a few). The Finale's open world (rebuilt chapters) leads into maps of the
// chapters before it, and the gate 0x61 goes on with another chapter: this finds the file for it.
// See docs/trainman/OPEN_WORLD.md. The phone had one chapter at a time (ENHANCEMENT).
#include "trainman/mobile_assets.hpp"
#include "trainman/field_events.hpp"
#include "trainman/mobile_data.hpp"
#include <filesystem>
#include <memory>
#include <optional>

namespace trainman::mshelf {
struct Cartridge {
    std::filesystem::path path;
    std::uint32_t crc = 0;
    std::unique_ptr<doja::assets::Chapter> chapter;
    std::vector<std::pair<std::string, std::string>> names;     // boot_data §14
    std::array<doja::Bytes, 2> slots;                            // the file's own save slots
    int id() const { return chapter->chapter_id(); }
};
std::unique_ptr<Cartridge> open(const std::filesystem::path&);   // throws when it is no chapter

// Whether any script of the file leads to another chapter (variable 5:3). The dumps have none, so a visitor from the Finale would
// never come back: tools/bridge.py of FFOracle writes files "with doors" for them.
bool has_doors(const doja::assets::Chapter&);
// The chapter's name as its title picture has it (the phone's program holds no list of them), or in English after the Android version.
std::string story_name(int id, bool english);

class Shelf {
public:
    explicit Shelf(std::vector<std::filesystem::path> folders = {{}}) : folders_(std::move(folders)) {}
    const std::vector<std::shared_ptr<const Cartridge>>& all();
    // map >= 0: a way of the open world to that map, for which a chapter before the Finale must have doors. map < 0: the chapter
    // itself (a gate). Null = not at hand.
    std::shared_ptr<const Cartridge> find(int id, int map);
    // One file for each chapter, in the order of their numbers, to be played from its beginning: a dump before a file "with doors",
    // which is for visits.
    std::vector<std::shared_ptr<const Cartridge>> stories();
    const std::vector<std::filesystem::path>& folders() const { return folders_; }   // never empty
    void refresh();                                              // reads the folder again when a file came, went or changed
private:
    bool doors(const std::shared_ptr<const Cartridge>&);
    std::vector<std::filesystem::path> folders_;
    using Listing = std::vector<std::pair<std::filesystem::path, std::pair<std::uintmax_t, std::filesystem::file_time_type>>>;
    Listing listing() const;
    Listing read_;                                               // what lay there when all_ was read
    std::optional<std::vector<std::shared_ptr<const Cartridge>>> all_;
    std::map<const Cartridge*, bool> doors_;
};

// The flags and variables that earlier chapters left, for the pages an open world turns to: from clear saves (slot images).
// On Android the chapters of light share one page and never clear it, those of darkness another; a phone begins every chapter
// with empty flags. So all clear saves of a page are laid over each other, the later chapter's variables on top. Pages that
// are there already stay. `starting`: a chapter of the Finale that begins now also gets what the parts before it left on the
// page that is turned up, because its ways lead back into them.
void fill_pages(field::EventState&, const std::vector<doja::Bytes>& images, const mdata::Tables&, int starting = -1);
}  // namespace trainman::mshelf
