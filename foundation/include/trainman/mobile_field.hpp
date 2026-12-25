#pragma once
#include "trainman/mobile_saves.hpp"
#include "trainman/mobile_party.hpp"
#include "trainman/mobile_ui.hpp"
#include "trainman/soft_keys.hpp"
#include "trainman/field_events.hpp"
#include "trainman/mobile_assets.hpp"
#include "trainman/mobile_palette.hpp"
#include "trainman/mobile_rng.hpp"
#include "trainman/native_scene.hpp"
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

// Native port of the Mobile field (`class_10`, decompile `i`): map loading, the event
// scheduler, chara actions and collision, messages, text boxes, fades and the 2D / 3D view
// state. Spec and evidence: docs/trainman/MOBILE_FIELD_RUNTIME.md. Java statics are kept as
// int arrays with their decompile indices so the port can be read against the source.
namespace trainman::mfield {
using doja::Bytes;
using doja::assets::Image;
using field::EventState;

// DoJa key masks as the game tests them (bit k = key code k).
namespace keys {
constexpr std::uint32_t up = 131076, down = 524544, left = 65552, right = 262208;
constexpr std::uint32_t confirm = 1048608, soft1 = 2097152, soft2 = 4194304;
constexpr std::uint32_t text = 2032638;              // any key that advances text
}
// held = class_20.field_885, pressed = field_886 (one frame), repeat = field_888 (see KeyRepeat).
struct Input { std::uint32_t held = 0, pressed = 0, repeat = 0; };
// The main loop's repeat (field_888..890): a press, then from the third frame on every frame
// while exactly the same keys stay down.
struct KeyRepeat {
    std::uint32_t last = 0;
    int wait = 0;
    std::uint32_t step(std::uint32_t held, std::uint32_t pressed) {
        if (pressed) { last = pressed; wait = 3; return pressed; }
        if (held && held == last && (wait = wait > 0 ? wait - 1 : 0) == 0) return held;
        return 0;
    }
};

struct Text { std::string text, speaker; };
// Bank 0 = field text (boot section 14), bank 1 = system text (jar sysmes.dat).
using TextSource = std::function<Text(int bank, int id)>;

struct Event {
    std::array<std::uint8_t, 61> rec{};
    std::vector<Bytes> cmds;
    int id() const { return std::int16_t(rec[0] << 8 | rec[1]); }
    int kind() const { return rec[8]; }
};

// class_18 animation playback (method_833 / method_840).
struct Clock {
    int anim = 0, frame = 0, acc = 0, speed = 16;
    void play(int id) { anim = id; frame = 0; acc = 0; }
    void tick(const doja::assets::Animation&);
};

struct Chara {
    std::array<int, 50> w{};            // field_327 slot
    std::array<int, 32> cmds{};         // field_329 slot
    Clock clock;
    int record = -1;                    // loaded §19 record (w[43] at method_262)
};

struct Sheet { int entry = -1, palette = 0; };

// mode = the method_189 load kind: 0 map change, 1 / 2 (2 = continue from a save: queues
// trigger 31), 3 the reload after a battle. Each clears its own event banks (method_180).
struct Transition { int map = 0, layer = 0, x = 0, y = 0, dir = 0, mode = 0; bool keep = false; };   // keep: field_320[5]

// class_7 members, slots, gil and inventories: the shared GameState (mobile_party.hpp).
using Member = mparty::MemberStatus;
using Party = mparty::GameState;

class Field {
public:
    Field(const doja::assets::Chapter&, TextSource, std::uint64_t seed = 0);
    ~Field();

    Party party;
    // boot_data record tables, read on first use (synthetic test chapters may lack them).
    const mdata::Tables& tables() const;
    void change_language();                                                     // after lang::use
    // New Game party state (class_20.method_860 + method_932), jar-verified (verify_party.py).
    void new_game();
    int start_map() const;                                           // class_20.field_943
    // The original's save slots (mobile_saves.hpp). slot_state: what a save of this moment holds
    // besides the party and the event banks. continue_slot: load a slot image of this chapter and
    // enter its map (class_10.method_177, load mode 1). start_from: begin the chapter with earlier
    // chapters' saves (class_20.method_1099), raise = with the recommended level.
    msave::Slot slot_state(int seconds) const;
    bool continue_slot(const doja::Bytes& image, int* seconds = nullptr);
    bool start_from(const std::vector<doja::Bytes>& images, bool raise = false);
    int save_flags = 0, chapters_played = 0;                         // class_20.field_989, 991
    // Screens the field hands to the shell (modes 196608.., 262144.., 1048576..). The field stays
    // frozen until the shell reports the end with finish_ui / finish_name / finish_battle.
    enum Screen { name_input = 1, battle = 2, menu = 3, party_swap = 4, shop = 5, help = 6, save = 7, chapter_save = 8, chapter_end = 9, other_chapter = 10 };
    struct UiRequest {
        int kind = 0, member = 0;
        std::string title, initial;                                  // name input; title also = the shop's keeper line
        std::array<int, 7> args{};                                   // battle operands; help: first, last page, flag; chapter_end: variant (2, 3 = go on with chapter args[1]); other_chapter: its number
        std::vector<int> goods;                                      // shop: field_928
        bool magic_shop = false;                                     // shop: field_925
        Transition resume{};                                         // chapter_save: where the next chapter starts; other_chapter: the place in it
    };
    const std::optional<UiRequest>& ui_request() const { return ui_; }
    // Ways to other chapters (docs/trainman/OPEN_WORLD.md, ENHANCEMENT). Whoever has the other files answers whether chapter
    // `id` is at hand (map >= 0: with that map); without an answer the ways stay closed. A script of the Finale's world that
    // leads to a map of another chapter then ends in the request other_chapter: a fresh Field on that file goes on with
    // what leave() gave to arrive(). stay() refuses: back to where the player stood.
    std::function<bool(int id, int map)> at_hand;
    struct Traveller { Party party; EventState state; int save_flags = 0, chapters_played = 0, timer_flags = 0, timer = 0, menu_rows = -1; std::array<int, 4> dungeon{}; Transition to; };
    Traveller leave() const;
    void arrive(const Traveller&);
    void stay();
    // Mode 200704: the class_5 / save screen closed. `saved` = class_20.field_1090 after a save.
    void finish_ui(bool saved = false);
    void finish_name(const std::string& name);
    // FFTrainman's save point (ENHANCEMENT): the field is idle — free mode, no blocking event,
    // no message, fade, menu or map change pending, the player standing still.
    bool can_save() const;
    std::uint32_t awaited_keys() const;                              // the keys a script waits for (operation 0x67), 0 = none
    std::array<int, 4>& dungeon() { return dungeon_; }              // class_20.field_1011
    // The game's single java.util.Random (class_20.field_1035), shared with the battle.
    doja::MobileRandom& rng() { return rng_; }
    // method_412(0, 2) == 1: the battle keeps a fixed party (class_10.method_281).
    bool battle_fixed_party() const;
    // The return from a battle (modes 262146..266240): reload the map in load mode 3. Until the
    // battle's result layer exists, every battle returns as won (debug).
    void skip_battle();
    // The same return after a battle that ran to its end (method_641): field_608 as the battle left
    // it (bit 512 = lost, 1024 = escaped), which the field's scripts read.
    void finish_battle(int battle_flags);
    // method_189 + method_190: the map loads at the next update.
    void request_map(int map, int layer, int x, int y, int dir, int mode = 0, bool keep = false) {
        pending_ = Transition{map, layer, x, y, dir, mode, keep};
        set_mode_request(0x10000 + mode, 0);
    }
    // One 15 Hz field update (method_180). Returns false once blocked by an error.
    bool update(const Input&);

    EventState state;
    int gil() const { return party.gil[std::size_t(party.item_side)]; }      // method_891
    // A command the runtime does not implement stops the field with this error.
    const std::string& error() const { return error_; }
    std::set<std::string> ghosts;                                     // figures that scripts named and the map does not have ("move 813:16")
    // Map changes the caller must handle itself (none yet; kept for battles/menus).
    int map_id() const { return map_id_; }
    bool loaded() const { return map_id_ >= 0; }
    bool view3d() const { return view_ == 1; }
    bool event_mode() const { return mode_ == 0x20100; }
    int mode() const { return mode_; }                               // class_10.field_312
    bool menu_enabled() const { return (menu_rows & 1) != 0; }        // class_5.field_96 & 1
    // The party chooser as opcode 0x16 opens it (no Chapter 1 script does: for the comparison tools).
    void request_party_chooser(int sides) { UiRequest r; r.kind = party_swap; r.args[0] = sides; next_ui_ = r; set_mode_request(196609, 0); }
    void request_name_input(int member, const std::string& title, const std::string& initial) {   // as opcode 0x6c, for the comparison tools
        UiRequest r; r.kind = name_input; r.member = member; r.title = title; r.initial = initial; next_ui_ = r; set_mode_request(196611, 0);
    }
    // For tools that play the game (trainman_story_probe): the map's events that appear now, what
    // a step of the player from a cell would meet (method_263: 0 free, 1 wall, 2 someone), the
    // cell and layer a step leads to (maps that wrap, cells that change the layer), and the open choice.
    struct Spot { int id = 0, kind = 0, layer = 0, x = 0, y = 0, w = 1, h = 1; bool region = false; };
    std::vector<Spot> spots() const;
    int step_blocked(int layer, int x, int y, int dir) const;
    std::array<int, 3> step_cell(int layer, int x, int y, int dir) const;   // x, y and the layer the cell puts one on (method_234)
    std::pair<int, int> size() const { return {width_, height_}; }
    // Where the map's own filter event (method_461, common event 270) lets the player go from each cell
    // of a layer, bits up / down / left / right: a vehicle's limits. Leaves the state as it was.
    std::vector<std::uint8_t> filtered_ways(int layer);
    int cell_kind(int layer, int x, int y) const { return chip(layer, x, y)[9]; }        // what a vehicle's landing looks at
    int next_mode() const { return mode_request_; }                   // field_314: the mode the next update enters
    int choice_count() const { return choice_[3]; }
    int choice_target() const { return choice_rows_[0][1]; }                   // where the first answer leads: tells lists of the same length apart
    int cell_attribute(int layer, int x, int y) const { return attribute(layer, x, y); }   // method_270
    int cell_ways(int layer, int x, int y) const { return chip(layer, x, y)[1]; }        // the chip's open sides (bits up, down, left, right)
    int choice_cursor() const { return choice_[2]; }
    mui::SoftKeys labels() const { mui::SoftKeys k; if ((mode_ & ~0xFFFF) != 0x30000) k.set(softkeys_[0], softkeys_[1]); return k; }   // before the volume key's
    bool volume_key() const { return volume_key_; }                   // class_20.field_902: soft key 1 changes the volume this frame
    int menu_rows = -1;                                               // class_5.field_96: rows a script may switch off (op 0x70)
    bool can_menu() const { return softkeys_[1] == 4; }              // the soft key labels (method_1060) this frame
    bool can_warp_save() const { return softkeys_[0] == 17; }
    // What class_5 (the menu) asks class_10.
    bool map_flag(int bits) const { return flag(bits); }                // method_209
    bool save_allowed() { return filter_event(29); }                 // method_416
    bool exit_allowed() const;                                       // method_415: a dungeon to leave
    void use_event(int event);                                       // method_458: an item's or spell's common event
    void put_member(int slot, int member);                           // method_286
    void swap_members(int a, int b);                                 // method_285
    const std::string& map_name() const { return map_name_; }
    const doja::assets::Chapter& chapter() const { return chapter_; }
    std::string expand(const std::string&) const;                    // class_20.method_1052 (text tags)
    // The jar's own pictures (icon sheet, system sheet) and boot section 17 layouts, for the windows.
    void set_images(mui::JarImages jar) { jar_ = jar; }
    bool shaking() const { return shake_[0] != -1; }          // field_335[0] != -1
    const Chara& player() const { return charas_[0]; }
    unsigned updates() const { return updates_; }
    const std::map<int, unsigned>& skipped() const { return skipped_; }
    // class_1 calls from the scripts, drained by the shell's sound state in order: kind 0 BGM
    // (method_39), 1 sound effect (method_37), 2 jingle (method_40), 3 fade (method_30, id =
    // direction, frames), 4 mute (method_34), 5 fade cancel (method_29).
    struct SoundRequest { int kind, id, frames; };
    std::vector<SoundRequest> sound_requests;
    // class_1.method_44 as of this frame (the shell sets it); waits 22 / 23 read it.
    bool bgm_playing = false;
    unsigned executed() const { return executed_; }
    const mpal::Bank& palette_bank() const { return pbank_; }   // class_2's slots (tools / tests)
    // The state a run is compared by (tools/trainman/verify_field.py): decompile field number -> ints.
    std::vector<std::pair<std::string, std::vector<int>>> observe() const;
    // Trace of executed commands "event:pc:op" (diagnostics; bounded).
    std::vector<std::string> trace;
    bool tracing = false;

    // Software frame of the field (240 x 320, 0xAARRGGBB). Text uses `font` (PixelMplus 12).
    void draw(Image& screen, const field::PanelFont& font) const;   // mobile_field_draw.cpp

private:
    friend struct Draw;
    const doja::assets::Chapter& chapter_;
    mutable std::unique_ptr<mdata::Tables> tables_;
    TextSource text_;
    doja::MobileRandom rng_;
    Bytes constants_;                   // field_437 = boot section 18
    std::vector<Event> common_;         // field_384/385
    std::vector<Event> events_;         // field_379/381 (map then common)
    int map_count_ = 0;                 // field_378
    std::optional<Transition> pending_;
    std::optional<UiRequest> ui_;
    Text raw_text(int bank, int id) const;                      // as the chapter has it
    Text fetch(int bank, int id) const;                         // method_303 with <cha N> names
    std::string error_;
    std::map<int, unsigned> skipped_;
    unsigned executed_ = 0, updates_ = 0;
    int frame_ = 0;                                      // field_319: field frames since the map load (chip animation)

    // map state
    int map_id_ = -1, width_ = 0, height_ = 0;
    Bytes header_;
    std::int32_t flags_ = 0;            // field_356
    std::int32_t background_ = 0;       // field_355
    int outside_ = 0;                   // field_354
    std::array<int, 2> sheets_{-1, -1}, palettes_{0, 0};
    std::array<std::vector<int>, 2> cells_;
    std::array<Bytes, 2> planes_;       // field_347
    std::array<std::vector<std::array<int, 11>>, 2> chips_;   // field_339
    std::vector<int> areas_;            // field_297
    int far_ = 0, far_palette_ = 0;
    std::array<int, 4> header_bytes_{}; // field_300
    int f298_ = 0, f299_ = 0, f301_ = 0, f302_ = 0, f357_ = 0, f358_ = 0;

    // event state
    std::vector<std::array<std::array<int, 7>, 10>> stacks_;   // field_386
    std::vector<int> depth_;                                    // field_387
    std::vector<std::array<int, 3>> waits_;                     // field_375
    std::array<std::array<int, 2>, 32> triggers_{};             // field_373
    int trigger_count_ = 0;                                     // field_372
    int condition_groups_ = 0;                                  // field_390: condition kinds the map uses
    std::array<int, 17> op_{};                                  // field_388
    Input input_;
    int mode_ = 0, mode_request_ = 0, mode_owner_ = 0;          // field_312 / 314 / 316
    int previous_mode_ = 0, owner_request_ = 0;                 // field_313 / 317
    void set_mode_request(int mode, int owner) { mode_request_ = mode; owner_request_ = owner; }   // method_192
    bool leaving() const { return (mode_ & ~0xFFFF) != (mode_request_ & ~0xFFFF); }   // method_195
    void mode_field(const Input&);                              // the 131072 branch of method_180
    void mode_battle();                                         // 262144
    void mode_gate();                                           // 327680
    void soft_keys();                                           // the label pass of method_180
    bool blocking_event() const;                                // method_464
    bool filter_event(int constant);                            // method_462
    bool floor_damage() const;
    bool poison_step();
    std::array<int, 2> softkeys_{};
    bool volume_key_ = false;
    std::optional<UiRequest> next_ui_;                          // prepared by the command, opened by the mode
    std::array<int, 4> stood_{};                                // where the player last stood free: layer, x, y, direction (stay)
    std::array<int, 4> gate_{};                                 // field_433
    // choices (field_288, field_289): bank, unused, cursor, rows, item id, item count
    int save_result_ = 0;                                       // class_20.field_1090
    bool floor_flash_ = false;                                  // the poison / damage-floor flash this frame
    std::array<int, 6> choice_{};
    std::array<std::array<int, 2>, 24> choice_rows_{};
    std::vector<int> bag_;                                      // item select (method_868 / 875): ids
    int bag_cursor_ = 0, bag_top_ = 0;                          // field_916, field_918
    int bag_input();                                            // method_875: the item confirmed, or -1
    // field effects (ops 0x25 / 0x26): field_281 / field_282 over class_16's engine
    struct FieldEffect { std::array<int, 8> w{}; mfx::Effect* effect = nullptr; std::array<mfx::Obj*, 2> actors{}; };
    std::unique_ptr<mfx::Engine> fx_;
    mutable std::unique_ptr<mfx::ChapterImages> fx_images_;
    std::array<FieldEffect, 13> effects_{};
    void effects_reset();                                       // method_551 / 324
    void effect_start(const Bytes&);
    void effect_stop(FieldEffect&);                             // method_332
    void effects_update();
    int screen_x(int layer, int v) const, screen_y(int layer, int v) const;   // method_201 / 202
    void extra_command(const Bytes&);                           // the commands of mobile_field_modes.cpp
    int run_filter(int constant);                               // method_461
    std::int32_t item_query(int id, int group, int sel) const;  // method_411
    std::int32_t member_query(int member, int group, int sel) const;   // method_407 target 4
    void take(const msave::Slot&);
    int timer_flags_ = 0, timer_show_ = 0;                      // field_277, field_279
    bool gil_window_ = false;                                   // field_290
    mui::JarImages jar_{};
    std::array<int, 4> dungeon_{};
    std::array<int, 2> encounter_{0, 15};                            // field_432 [0] type, [2] frames
    int transition_ = 0;                                        // field_432[1]
    std::vector<int> star_;                                     // this frame's draws for the star of transition type 2
    mutable bool blur_ready_ = false;                           // blur_[0] holds the field before this battle
    mutable std::array<Image, 2> blur_;                         // class_0's work images for the blurred transitions
    void draw_field(Image& screen, const field::PanelFont& font, bool player) const;

    // charas
    std::array<Chara, 32> charas_{};
    std::array<std::array<int, 2>, 32> pictures_{};             // field_331
    std::array<int, 32> picture_users_{};                       // field_331[..][2]
    int camera_ = 0;                                            // field_332
    std::array<int, 24> scroll_{};                              // field_345
    std::map<int, doja::assets::Animation> records_;
    // screen state
    std::array<int, 9> fade_{};                                 // field_280
    std::array<int, 15> shake_{};                               // field_335
    void shake_clear() { shake_.fill(0); shake_[0] = -1; }      // method_314
    void update_shake();
    // Shake offset for a chara slot (method_201/202 + field_335 targets) or the tile scroll.
    bool shaken_tiles() const { return shake_[0] != -1 && (shake_[2] & 1); }
    bool shaken_chara(int slot) const { return shake_[0] != -1 && ((shake_[2] & 2) || (shake_[std::size_t(slot / 32 + 13)] >> (slot % 32) & 1)); }
    std::array<int, 12> message_{};                             // field_283
    std::vector<std::string> lines_;                            // field_284
    std::string speaker_;                                       // field_285
    std::array<std::array<int, 17>, 5> boxes_{};                // field_294
    std::array<std::vector<std::string>, 5> box_lines_;         // field_295
    bool boxes_on_ = false;                                     // field_293
    bool show_name_ = false;                                    // field_291
    std::string map_name_;                                      // field_292
    int view_ = 0, view_request_ = 0;                           // field_303 / 304
    // far backdrop (map flag 0x100000): boot §16 template, one picture per animation
    doja::assets::Animation far_anim_;
    std::vector<Clock> far_clocks_;
    std::array<int, 12> far_state_{};                           // field_341
    std::int32_t fog_colour_ = 0;                               // field_419
    void update_far();
    std::array<int, 5> tilt_{}, zoom_{};                        // field_421 / 422

    mutable std::map<std::pair<int, int>, std::optional<Image>> tile_images_, chara_images_;
    // class_2's palettes for the field's picture slots: 27 + i chara pictures (field_331),
    // 59 / 60 the tile sheets (field_336); ops 0x27..0x29 fade and pause them.
    mpal::Bank pbank_;
    mpal::Selection psel_;
    std::array<std::optional<doja::assets::PalettedImage>, mpal::slots> psrc_;
    mutable std::array<std::optional<Image>, mpal::slots> pimg_;
    void load_slot(int slot, std::optional<doja::assets::PalettedImage>);   // class_2.method_45 / 47 (nullopt: method_65)
    const Image* slot_image(int slot) const;                    // the slot with its live palette
    void load_sheets(bool force);                               // method_190's tile-sheet slots
    void palette_op(const Bytes&);                              // ops 0x27..0x29
    mutable std::map<std::string, Image> text_images_;
    int c(int i) const { return i >= 0 && std::size_t(i) < constants_.size() ? constants_[std::size_t(i)] : 0; }
    int c16(int i) const;
    bool flag(int bits) const { return (flags_ & bits) != 0; }
    void ghost(const char* what, int id);
    [[noreturn]] void fail(const std::string&);

    void load_map(const Transition&, bool fresh);
    // events
    bool appears(const Event&) const;                           // method_446
    int event_index(int id) const;                              // method_450
    bool queued(int type, int id) const;                        // method_440
    void queue(int type, int id);                               // method_439
    void push_frame(int owner, int state, int nonblocking, int event, int pc);   // method_456
    std::array<int, 7>* pop_frame(int owner);                  // method_457
    bool run_event(int index, bool clear);                      // method_481
    void command(const Bytes&);                                 // method_482
    std::int32_t reference(int target, int p2, int k, int i);   // method_407
    std::int32_t event_query(int id, int group, int sel);       // method_407 target 6
    std::int32_t system_value(int group, int sel);              // method_413
    std::int32_t party_value(int p2, int group, int sel);       // method_410
    void set_slot(int slot, int member, int row);                // method_288
    void refresh_leader();                                      // method_293
    void member_condition(Member*, int mask, bool set, bool repair);   // method_491
    void member_hp(Member*, int value, bool absolute);                // method_488
    void member_mp(Member*, int value, bool absolute);                // method_489
    int battle_flags_ = 0;                                      // class_16.field_608 (debug skip leaves it 0 = won)
    std::array<int, 5> battle_slots_{};      // the party when the battle began
    int timer_ = 0;                                             // field_278
    int indirect(bool on, int v) const { return on ? state.variable(2, v) : v; }
    void masked_u8(const Bytes&, int at, int n, int* out) const;    // method_483
    void masked_s16(const Bytes&, int at, int n, int* out) const;   // method_484
    // charas
    Chara* find_chara(int id);                                  // method_216
    void place(Chara&, int layer, int x, int y, int dir, int height = 0);   // method_222
    void face(Chara&, int dir);                                 // method_223
    void set_facing(Chara&, int facing, bool force);            // method_224
    void hide(Chara&);                                          // method_225
    void set_mode(Chara&, int mode);                            // method_226
    bool step(Chara&);                                          // method_230
    bool busy(const Chara& ch) const { return ch.w[17] < ch.w[26]; }   // method_235
    int open_dirs(Chara&, int mask);
    int open_dirs(Chara&, int layer, int x, int y, int mask);                            // method_237/238
    int pick_dir(int mask);                                     // method_239
    void next_command(Chara&);                                  // method_241
    void act(Chara&, int action);                               // method_244
    int anim_offset(const Chara&) const;                        // method_245
    int target_of(const Chara&) const;                          // method_251
    int target(const Chara&, int type, int layer, int x, int y, int h, int dir, int from) const;   // method_252
    int ahead(int layer, int x, int y, int dir) const;          // method_253
    int choose_dir(int facing, int x, int y, int action);       // method_250
    int blocked(Chara&, int layer, int x, int y, int dx, int dy) const;   // method_263
    int attribute(int layer, int x, int y) const;               // method_270
    const std::array<int, 11>& chip(int layer, int x, int y) const;       // method_268
    int chip_id(int layer, int x, int y) const;                 // method_354
    int layer_at(int layer, int x, int y) const;                // method_234
    const Event* region_event(int layer, int x, int y) const;   // method_451
    int event_cell(const Event&) const;                         // method_452
    bool commanded(int event_id) const;                         // method_437
    void bump(Chara&, int dir);                                 // method_229
    void load_picture(Chara&, int sheet, int palette);          // method_279
    void bind_record(Chara&);                                   // method_262
    void play(Chara&, int anim);                                // class_18.method_833
    void update_visibility();                                   // method_447
    void update_charas(const Input&);
    void update_camera();                                       // method_348
    int wrap_x(int layer, int x, int d) const;                  // method_206
    int wrap_y(int layer, int y, int d) const;                  // method_207
    int clamp_px(int layer, int v, int d, bool x) const;        // method_204/205
    // screen
    void fade_start(int dir, int type, std::int32_t argb, int frames);   // method_318
    void update_fade();
    void set_message(int bank, int id, int pos, int auto_close, int style, int align, int flags, bool paged, bool cont);
    void update_message(const Input&);                          // method_312
    void update_boxes(const Input&);
    void sentence(const Bytes&);                                // method_322
};
} // namespace trainman::mfield
