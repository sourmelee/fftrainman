#pragma once
// The original Mobile save slots (class_20.method_1090 / 1091, class_10.method_183..185) and the
// start of a chapter from earlier chapters' saves (class_20.method_1099).
//
// A chapter's scratchpad holds two 4,450-byte slots at 128 and 4,578 (after the dump's 64-byte
// header). FFTrainman reads them and never writes them: the .sp files stay as they are.
#include "trainman/field_events.hpp"
#include "trainman/mobile_assets.hpp"
#include "trainman/mobile_party.hpp"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace trainman::msave {
using doja::Bytes;
constexpr std::size_t slot_size = 4450;
constexpr int slot_count = 2;

// What a slot holds besides the party (GameState) and the event banks (EventState; its bank 5 is
// class_20.field_987 / 988 = chapter ids and field_990 = the chapters cleared).
struct Slot {
    int f989 = 0;                        // flag word (bit 0 is cleared by every save)
    int played = 0;                      // field_991: chapters played, one bit each
    int seconds = 0;                     // field_973 / 1000
    int map = 0, layer = 0, x = 0, y = 0, dir = 0;   // field_350, field_327[0][2, 3, 4, 6]
    std::string map_name;                // field_292
    int bgm = 0, ambient = 0, f298 = 0;  // class_10.field_357, 301, 298
    int timer_flags = 0, timer = 0;      // class_10.field_277, 278
    std::array<int, 4> dungeon{};        // field_1011
};

// The slot list's view of an image (method_1095).
struct Preview {
    int chapter = 0, chapter2 = 0, flags = 0, played = 0, cleared = 0, seconds = 0, gil = 0;
    std::string map_name;
    std::array<int, 5> party{{-1, -1, -1, -1, -1}};
    bool is_clear() const { return (cleared >> chapter & 1) != 0; }   // the save was made after its chapter's end
};

// The image of slot 0 / 1 inside a dumped scratchpad file; empty when the slot holds no save.
Bytes slot_image(const Bytes& sp_file, int slot);
bool valid(const Bytes& image);          // marker 13 and checksum, as method_1091 asks
std::optional<Preview> preview(const Bytes& image);

// method_1094 without the scratchpad: the party must stand as New Game leaves it (method_862).
bool load(const Bytes& image, const mdata::Tables&, int chapter, mparty::GameState&, field::EventState&, Slot&);
// method_1093's image: clears bit 0 of f989 and marks the chapter as played, then method_1090.
Bytes save(const mdata::Tables&, int chapter, const mparty::GameState&, const field::EventState&, Slot);

// What a chapter asks of the save it starts from (chapter table of its boot_data).
struct Needs {
    bool required = false;               // field_955 & 6: New Game asks for a save (never starts empty)
    int source = -1;                     // field_942[0] - 1: the chapter the save comes from
    int clear_mask = 0;                  // field_944: the save must have cleared one of these chapters
    int full_mask = 0;                   // field_961: without one of these cleared, the level offer is made
    int level = 0;                       // field_947: the recommended level
};
Needs needs(const mdata::Tables&, int chapter);
// method_1081: a clear save the chapter can start from.
bool can_inherit(const mdata::Tables&, int chapter, const Preview&);
// How many saves a chapter starts from (Dusk asks for one of each side), and whether a save can be the k-th of them:
// field_942[k] names the group (chapter table v936) it must come from.
int sources(const mdata::Tables&, int chapter);
bool fits(const mdata::Tables&, int chapter, int k, const Preview&);

// method_1099 with one source image per asked chapter: New Game, then members, bags, gil, learned
// magic and jobs from the images. False (state undefined) when an image is not a slot.
bool inherit(const std::vector<Bytes>& images, const doja::assets::Chapter&, const mdata::Tables&, mparty::GameState&, field::EventState&, Slot&);
// Class_20 state 122: whether the original offers to raise the members to the recommended level,
// and the raise itself (then everyone is healed).
bool offers_level(const std::vector<Bytes>& images, const mdata::Tables&, int chapter);
void raise_level(const std::vector<Bytes>& images, const mdata::Tables&, int chapter, mparty::GameState&);
}  // namespace trainman::msave
