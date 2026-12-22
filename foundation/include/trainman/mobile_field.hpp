#pragma once
#include "trainman/mobile_party.hpp"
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
struct Input { std::uint32_t held = 0, pressed = 0; };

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
    // New Game party state (class_20.method_860 + method_932), jar-verified (verify_party.py).
    void new_game();
    // Menus the field hands to the shell (class_5). The field stays frozen until finished.
    // kind 1 = name input (0x6c); kind 2 = battle (0x50, args = the seven method_281 operands).
    struct UiRequest { int kind = 0; int member = 0; std::string title, initial; std::array<int, 7> args{}; };
    const std::optional<UiRequest>& ui_request() const { return ui_; }
    void finish_name(const std::string& name);
    // FFTrainman's save point (ENHANCEMENT): the field is idle — free mode, no blocking event,
    // no message, fade, menu or map change pending, the player standing still.
    bool can_save() const;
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
    void request_map(int map, int layer, int x, int y, int dir, int mode = 0) { pending_ = Transition{map, layer, x, y, dir, mode}; }
    // One 15 Hz field update (method_180). Returns false once blocked by an error.
    bool update(const Input&);

    EventState state;
    int gil() const { return party.gil[std::size_t(party.item_side)]; }      // method_891
    // A command the runtime does not implement stops the field with this error.
    const std::string& error() const { return error_; }
    // Map changes the caller must handle itself (none yet; kept for battles/menus).
    int map_id() const { return map_id_; }
    bool loaded() const { return map_id_ >= 0; }
    bool view3d() const { return view_ == 1; }
    bool event_mode() const { return mode_ == 0x20100; }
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
    std::array<int, 17> op_{};                                  // field_388
    Input input_;
    int mode_ = 0x20000, mode_request_ = 0x20000, mode_owner_ = 0;   // field_312 / 314 / 316
    std::array<int, 4> dungeon_{};
    std::array<int, 2> encounter_{};                            // field_432 [0] type, [2] frames                              // class_20.field_1011

    // charas
    std::array<Chara, 32> charas_{};
    std::array<std::array<int, 2>, 32> pictures_{};             // field_331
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
    [[noreturn]] void fail(const std::string&);

    void load_map(const Transition&);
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
    std::array<std::uint8_t, 3> member_bits_{};                // class_20.field_1002
    std::array<int, 5> lineup_{10, 10, 10, 10, 10};             // class_20.field_1049
    int battle_flags_ = 0;                                      // class_16.field_608 (debug skip leaves it 0 = won)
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
    int open_dirs(Chara&, int mask);                            // method_237/238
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
