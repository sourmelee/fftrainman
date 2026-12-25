#pragma once
#include "trainman/field_events.hpp"
#include "trainman/mobile_party.hpp"
#include <filesystem>
#include <array>
#include <optional>
#include <string>

// FFTrainman native save and options files. These are NOT the Mobile .sp save slots and are
// never read or written by the original format code; they hold only the state this engine
// models (map, position, facing, event banks, options). Format contract ftsave-v1/ftopt-v1,
// FFTrainman-defined (ENHANCEMENT); nothing here claims original behaviour. ftsave v2 (0.0.8)
// added the layer, party, gil and return point; v3 (0.0.10) stores the whole GameState
// (every MEMBER_STATUS field, both sides' slots, gil, inventories, learned bits); v4 (0.0.33)
// adds the original slot image. v3 is still read, older versions are refused as unsupported.
namespace trainman::save {
using doja::Bytes;
constexpr int slot_count = 3;

struct Game {
    std::uint32_t chapter_crc = 0;      // CRC32 of the Chapter .sp the save belongs to
    int map = 0, layer = 0, x = 0, y = 0, facing = 0;
    std::uint32_t steps = 0, ticks = 0; // walked tiles, 15 Hz field updates
    std::uint64_t saved_at = 0;         // unix seconds
    field::EventState events;
    // The Mobile field's persistent state: class_20 party / inventory statics, return point.
    mparty::GameState party;
    std::array<int, 4> dungeon{};
    // v4: the same moment as the original's 4,450-byte save slot (msave::save), so that a later
    // chapter can take the party over; and whether the save was made where the original has none
    // (pause menu, suspend), which loads the way its suspend record does.
    Bytes image;
    bool anywhere = true;
    // v5: the open world of the Finale. The chapter whose map the party visits (-1 = the save's own chapter), and the
    // flags and variables of the other chapters (events.pages).
    int visit = -1;
};
Bytes encode(const Game&);
Game decode(const Bytes&);              // throws std::runtime_error on any structural error

struct Options {
    int window_scale = 0;               // 0 = largest integer scale that fits the display
    bool fullscreen = false;
    bool show_help = true;
    int language = 0;                   // 0 = Japanese (default), 1 = English, for FFTrainman's own UI text
    int volume = 2;                     // class_20.field_903: index of the volume table {0, 33, 66, 100}; the jar's default 2
    bool soft_keys = true;              // the soft key labels under the picture
};
Bytes encode(const Options&);
Options decode_options(const Bytes&);

// Files in a user-chosen directory: slotN.ftsave and options.ftopt. Writes go to a temporary
// file first so an interrupted write leaves the previous file intact.
std::filesystem::path slot_path(const std::filesystem::path& directory, int slot);
bool write_slot(const std::filesystem::path& directory, int slot, const Game&, std::string* error = nullptr);
// nullopt when the slot is absent or damaged; `damaged` reports which.
std::optional<Game> read_slot(const std::filesystem::path& directory, int slot, bool* damaged = nullptr);
bool write_options(const std::filesystem::path& directory, const Options&, std::string* error = nullptr);
Options read_options(const std::filesystem::path& directory);   // defaults when absent or damaged
} // namespace trainman::save
