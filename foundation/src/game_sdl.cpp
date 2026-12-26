// FFTrainman game shell: title screen, New Game, Load Game, Options and play, in one window.
// See docs/trainman/TITLE_AND_SAVES.md and docs/trainman/MOBILE_FIELD_RUNTIME.md.
//
// Evidence: the title flow, menus, name entry and saves are FFTrainman's own design
// (ENHANCEMENT). Play runs the native port of the Mobile field (trainman::mfield): the
// chapter's real scripts, charas, messages, 2D and 3D views. Battles are not implemented; the
// shell says so and offers a labelled debug continue. Nothing here is M-VERIFIED.
#if !defined(__ANDROID__) && !defined(__3DS__)
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include "device_sdl.hpp"
#ifdef CONSOLE_UPDATES
#include "update.h"
#endif
#if defined(__PS3__) || defined(__PS4__)
#include "console_runtime.h"
#endif
#ifdef __3DS__
extern "C" {
unsigned int __stacksize__ = 2 * 1024 * 1024;
void osSetSpeedupEnable(bool);
}
#elif defined(__vita__)
extern "C" {
unsigned int sceUserMainThreadStackSize = 2 * 1024 * 1024;
unsigned int _newlib_heap_size_user = 224 * 1024 * 1024;
unsigned int _pthread_stack_default_user = 512 * 1024;
}
#endif
#include "trainman/mobile_battle.hpp"
#include "trainman/mobile_effects.hpp"
#include "trainman/mobile_field.hpp"
#include "trainman/mobile_logo.hpp"
#include "trainman/mobile_menu.hpp"
#include "trainman/mobile_saves.hpp"
#include "trainman/language.hpp"
#include "trainman/launch.hpp"
#include "trainman/mobile_shelf.hpp"
#include "trainman/mobile_screen_change.hpp"
#include <functional>
#include "trainman/mobile_sound.hpp"
#include "trainman/mobile_synth.hpp"
#include "trainman/native_scene.hpp"
#include "trainman/save.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {
using namespace trainman;
using field::Surface;
using Image = doja::assets::Image;

struct Config {
    std::vector<std::filesystem::path> folders;    // chapter files; the rebuilder writes into the last one
    std::filesystem::path scratchpad, jar, font, saves, capture, report, references;
    std::string replay;
    int map = 500;                 // the prototype map offered on the title screen
    bool smoke = false;
};
Config parse_args(int argc, char** argv) {
    Config c;
#ifdef TRAINMAN_DEVICE
    // Loaders can pass their own arguments. Keep writes in our app directory.
    const auto root = device_root();
    c.folders.push_back(root / "game");
    c.saves = root / "saves";
    const auto jar = root / "game" / "Final_Fantasy_Legends.jar";
    std::error_code ec;
    if (std::filesystem::is_regular_file(jar, ec)) c.jar = jar;
#ifdef __vita__
    c.font = "app0:/PixelMplus12-Regular.ttf";
#elif defined(__PS4__)
    c.font = "/app0/PixelMplus12-Regular.ttf";
#else
    c.font = root / "PixelMplus12-Regular.ttf";
#endif
    return c;
#endif
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--smoke") { c.smoke = true; continue; }
        if (arg != "--sp" && arg != "--game" && arg != "--jar" && arg != "--font" && arg != "--saves" && arg != "--map" &&
            arg != "--capture" && arg != "--report" && arg != "--replay" && arg != "--field-references")
            throw std::runtime_error("unknown option: " + arg);
        if (++i == argc) throw std::runtime_error("missing option value");
        if (arg == "--sp") { c.scratchpad = std::filesystem::u8path(argv[i]); c.folders.clear(); }   // the last of the two counts
        else if (arg == "--game") { c.folders.push_back(std::filesystem::u8path(argv[i])); c.scratchpad.clear(); }
        else if (arg == "--jar") c.jar = std::filesystem::u8path(argv[i]);
        else if (arg == "--font") c.font = std::filesystem::u8path(argv[i]);
        else if (arg == "--field-references") c.references = std::filesystem::u8path(argv[i]);
        else if (arg == "--saves") c.saves = std::filesystem::u8path(argv[i]);
        else if (arg == "--capture") c.capture = std::filesystem::u8path(argv[i]);
        else if (arg == "--report") c.report = std::filesystem::u8path(argv[i]);
        else if (arg == "--replay") c.replay = argv[i];
        else {
            const std::string value = argv[i];
            if (value.empty() || value.size() > 5 || value.find_first_not_of("0123456789") != std::string::npos)
                throw std::runtime_error("invalid map id");
            c.map = std::stoi(value);
        }
    }
    if (c.scratchpad.empty() && c.folders.empty())
        throw std::runtime_error("usage: fftrainman_game --game FOLDER [--game FOLDER] | --sp Chapter1.sp  [--field-references DIR] [--jar game.jar] [--font font.ttf] [--saves DIR] [--map ID] "
                                 "[--smoke --replay UDLRIBMWKO. --capture image.bmp --report session.json]");
    if (c.replay.size() > 8192 || c.replay.find_first_not_of("UDLRIBMWKO.") != std::string::npos || (!c.smoke && !c.replay.empty()))
        throw std::runtime_error("invalid smoke replay");
    return c;
}

void checked(int result) { if (result < 0) throw std::runtime_error(SDL_GetError()); }
template <class T> T* checked(T* result) { if (!result) throw std::runtime_error(SDL_GetError()); return result; }
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
Texture texture(SDL_Renderer* renderer, const Surface& surface, bool blend = true) {
    Texture result(checked(SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
                                             int(surface.width), int(surface.height))), SDL_DestroyTexture);
    checked(SDL_UpdateTexture(result.get(), nullptr, surface.pixels.data(), int(surface.width) * 4));
    checked(SDL_SetTextureBlendMode(result.get(), blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE));
    return result;
}
Texture texture(SDL_Renderer* renderer, const Image& image, bool blend = true) {
    Surface s;
    s.width = image.width; s.height = image.height; s.pixels = image.pixels;
    return texture(renderer, s, blend);
}
std::filesystem::path base_path() {
    std::filesystem::path result = ".";
    if (char* base = SDL_GetBasePath()) { result = std::filesystem::u8path(base); SDL_free(base); }
    return result;
}
std::filesystem::path default_font() {
    const auto beside = base_path() / "PixelMplus12-Regular.ttf";
    if (std::filesystem::exists(beside)) return beside;
    return std::filesystem::u8path(TRAINMAN_SOURCE_FONT);
}


enum class Mode { logo, quit, title, story, options, load, save, pause, play, menu, battle, notice, start, level };
enum class Key { up, down, left, right, confirm, back };

std::string local_time(std::uint64_t seconds) {
    const std::time_t t = std::time_t(seconds);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d %H:%M", &tm);
    return buffer;
}

// Starting party of the Prototype Map entry (ENHANCEMENT, debug): member 4 alone, as the
// 0.0.x field prototype used. New Game starts with the empty party of class_20.method_860.
constexpr int prototype_member = 4;
// The phone's picture, and the strip for its soft key labels under it (ENHANCEMENT: placement).
constexpr SDL_Rect picture{0, 0, 240, 320};
constexpr int strip_height = 16;

// Two captions of icon_all.bmp are drawn words (ジョブアビリティ, アビリティ): the English ones are put in their place.
void small_words(Image& im, int x, int y, int w, const char* text) {
    static const std::map<char, std::array<std::uint8_t, 6>> letters = {
        {'A', {6, 9, 15, 9, 9, 9}}, {'B', {14, 9, 14, 9, 9, 14}}, {'I', {14, 4, 4, 4, 4, 14}}, {'J', {1, 1, 1, 1, 9, 6}},
        {'L', {8, 8, 8, 8, 8, 15}}, {'O', {6, 9, 9, 9, 9, 6}}, {'T', {31, 4, 4, 4, 4, 4}}, {'Y', {17, 10, 4, 4, 4, 4}}};
    if (x + w > int(im.width) || y + 8 > int(im.height)) return;
    std::uint32_t ink = 0;
    const auto at = [&](int i, int j) -> std::uint32_t& { return im.pixels[std::size_t(y + j) * im.width + std::size_t(x + i)]; };
    for (int j = 0; j < 8; ++j) for (int i = 0; i < w; ++i) {
        if ((at(i, j) >> 24) && (at(i, j) & 0xFFFFFF) > (ink & 0xFFFFFF)) ink = at(i, j);
        at(i, j) = 0;
    }
    for (int px = 0; *text; ++text) {
        const auto it = letters.find(*text);
        if (it == letters.end()) { px += 4; continue; }
        const int n = *text == 'T' || *text == 'Y' ? 5 : 4;
        for (int j = 0; j < 6; ++j) for (int i = 0; i < n; ++i)
            if ((it->second[std::size_t(j)] >> (n - 1 - i) & 1) && px + i < w) at(px + i, j + 1) = ink;
        px += n + 1;
    }
}
class App {
#ifdef CONSOLE_UPDATES
    console_update::Updater updates_;
#endif
public:
    explicit App(const Config& config)
        : cfg_(config),
          font_(doja::read_local_file(config.font.empty() ? default_font() : config.font, 8 * 1024 * 1024)) {
        saves_ = cfg_.saves.empty() ? base_path() / "saves" : cfg_.saves;
        options_ = save::read_options(saves_);
        shelf_ = mshelf::Shelf(cfg_.folders.empty() ? std::vector{cfg_.scratchpad.parent_path()} : cfg_.folders);
        if (cfg_.folders.empty()) home_ = mshelf::open(cfg_.scratchpad);
        else {                                               // the chapter of the last time, else the first
            const auto last = std::filesystem::u8path(remembered());
            if (!last.empty() && last == last.filename())
                for (const auto& f : cfg_.folders) if (!home_) try { home_ = mshelf::open(f / last); } catch (const std::exception&) {}
            if (!home_) {
                const auto stories = shelf_.stories();
                if (stories.empty()) throw std::runtime_error("no chapter (.sp) in " + cfg_.folders.front().u8string());
                home_ = stories.front();
            }
        }
        try { tables_ = mdata::read_tables(*home_->chapter); } catch (const std::exception&) {}
        use_sound();
        find_language();
        if (!cfg_.jar.empty())
            for (const auto& m : doja::read_zip(doja::read_local_file(cfg_.jar, 8 << 20)))
                if (m.name == "sysmes.dat" && m.valid) system_japanese_ = doja::assets::system_messages(m.data);
                else if (m.name == "icon_all.bmp" && m.valid) {
                    if (const auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) icons_japanese_ = doja::assets::render_indexed(*ix);
                } else if ((m.name == "se_logo.bmp" || m.name == "matrix.bmp") && m.valid) {
                    if (const auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) logos_[m.name == "matrix.bmp"] = doja::assets::render_indexed(*ix);
                } else if (m.name == "btl_system.bmp" && m.valid) {
                    if (const auto ix = doja::assets::decode_indexed(m.data.data(), m.data.size())) btl_system_ = doja::assets::render_indexed(*ix);
                }
        apply_language();
    }
    int run();
private:
    const Config& cfg_;
    field::PanelFont font_;
    // The chapter that is played, the one whose map is on the screen while the party visits another (the Finale's open world:
    // docs/trainman/OPEN_WORLD.md), and all files in the folder: their saves can start a later chapter, their maps be visited.
    std::shared_ptr<const mshelf::Cartridge> home_, guest_;
    mshelf::Shelf shelf_;
    const mshelf::Cartridge& here() const { return guest_ ? *guest_ : *home_; }
    void use_sound();                                       // class_1.method_27: the snd.dat of the chapter on the screen
    void visit(std::shared_ptr<const mshelf::Cartridge>);   // the world goes on in that file (null = back home)
    void come_home();                                       // a new start or a load ends the visit
    void go_on(int chapter);                                // the gate 0x61: the next chapter begins with this party
    std::filesystem::path cleared_path(int chapter) const;   // the last clear save of a chapter, kept apart from the slots
    void keep_clear(const doja::Bytes& image, int chapter);
    std::vector<doja::Bytes> clear_images();                // every clear save at hand, for the flags of the visited chapters
    // One line of the slot screens: a native slot, a dump's slot, a start without a save, or Back.
    struct Row { enum Kind { native, dump, cold, back, story, rebuild } kind = back; int slot = -1; std::string label; doja::Bytes image; bool usable = false; };
    std::vector<Row> rows_;
    std::vector<doja::Bytes> carried_;                      // the chosen earlier saves (Dusk: one of each side), while the level question is open
    void open_rows(Mode mode);                              // load, save or start
    // The jar's ストーリー選択 (class_20 state 4 asked its server for the list): here the chapter files in the folder.
    void open_stories();
    void take_story(std::shared_ptr<const mshelf::Cartridge>);   // another chapter is the one that is played
    void rebuild_chapters();                                // starts the converter that makes the lost chapters
    std::string remembered() const;
    std::filesystem::path pack_file_;
    std::filesystem::file_time_type pack_time_{};
    std::shared_ptr<const mshelf::Cartridge> owner(const save::Game&);   // the file a slot belongs to, null = none here
    std::vector<std::shared_ptr<const mshelf::Cartridge>> stories_;
    std::string dump_label(const std::string& name, int slot, const doja::Bytes& image) const;
    doja::Bytes image_of(const save::Game&);
    std::filesystem::path saves_;
    save::Options options_;
    std::vector<std::string> system_japanese_, system_;       // the jar's sysmes.dat, and as it is shown
    void find_language();                                     // the pack (.ftlang) in the folders
    void apply_language();                                    // after a change of options_.language
    std::optional<mdata::Tables> tables_;

    SDL_Window* window_ = nullptr;
    SDL_Renderer* r_ = nullptr;
    std::map<std::string, Texture> panels_, lines_;
    Image title_{256, 336, 0xFFFFFFFFu};           // the jar's 256 x 336 title picture (t.a(0))
    std::uint32_t title_text_ = 0xFF000000u;       // record field 939 (j.ab)
    std::optional<Image> icons_japanese_, icons_;                   // icon_all.bmp from the jar (j.a[0])
    std::optional<Image> btl_system_;              // btl_system.bmp from the jar (j.a[1])
    std::array<std::optional<Image>, 2> logos_;    // se_logo.bmp, matrix.bmp from the jar (j.a[2], [4])
    mui::Logo logo_;                               // class_20's state 0
    mui::SoftKeys shown_{0, 0};                    // the soft key labels in the strip under the picture (class_20.field_891)
    std::unique_ptr<mbattle::Battle> battle_;
    bool title_menu_ = false;                      // j.V: 1 = PUSH ANY KEY, 2 = menu
    unsigned title_ticks_ = 0;                     // j.D
    std::map<std::string, Image> text_images_;
    Texture frame_{nullptr, SDL_DestroyTexture};
    Texture kept_{nullptr, SDL_DestroyTexture};                // the picture a screen change keeps (class_0 image 2)
    mui::ScreenChange change_;                                 // class_20.method_1013
    std::function<void()> change_then_;                        // what method_852 does when the cover is whole
    void change_screen(int next, int out, int in, std::function<void()> then);
    Image screen_{240, 320, 0xFF000000u};

    Mode mode_ = Mode::title;
    Pad* pad_ = nullptr;
    Mode after_slots_ = Mode::title;               // where the slot picker came from
    int cursor_ = 0;
    bool running_ = true, focused_ = true, show_help_ = true;
    std::string notice_, toast_;
    unsigned toast_ticks_ = 0;
    std::vector<std::optional<save::Game>> slot_cache_;
    std::vector<bool> slot_damaged_;

    std::unique_ptr<mfield::Field> world_;
    std::unique_ptr<mmenu::Menu> menu_;            // class_5: its registers live as long as the game (after world_: it refers to it)
    unsigned frames_ = 0;                          // class_20.field_883: the main loop's frame counter
    std::uint32_t pressed_ = 0;                    // DoJa keys pressed since the last update
    unsigned play_ticks_ = 0;
    std::string last_error_;

    const char* tr(const char* ja, const char* en) const { return options_.language ? en : ja; }
    SDL_Texture* panel(const std::string& text, unsigned height);
    SDL_Texture* line(const std::string& text);
    void draw_panel(const std::string& text, unsigned height, int x, int y, bool selected);
    void load_title();
    void put_text(const std::string&, int x, int top, std::uint32_t argb);
    int text_width(const std::string& s) const { return int(font_.measure(s)); }
    std::string sysmes(int index, const char* fallback) const {
        return index >= 0 && std::size_t(index) < system_.size() && !system_[std::size_t(index)].empty() ? system_[std::size_t(index)] : fallback;
    }
    void apply_window();
    void persist_options();
    void refresh_slots();
    std::string slot_label(int slot) const;

    void go_logo() { sound_.request_bgm(0); mode_ = Mode::logo; logo_ = {}; pressed_ = 0; }
    int height() const { return options_.soft_keys ? 320 + strip_height : 320; }
    void soft_keys();                                       // the labels this tick asks for (class_20.method_1060)
    void draw_soft_keys();
    void cycle_volume();                                    // the phone's volume key (class_20's main loop)
    void window(int x, int y, int w, int h);                // class_20.method_990, into screen_
    void present();                                         // screen_ to the renderer
    void draw_logo();
    void draw_quit();
    void press_quit(Key);
    void go_title() { sound_.request_bgm(1); mode_ = Mode::title; after_slots_ = Mode::title; cursor_ = 0; title_menu_ = false; title_ticks_ = 0; battle_.reset(); menu_.reset(); world_.reset(); }
    void show_notice(const std::string& text) { notice_ = text; mode_ = Mode::notice; }
    void leave_to_title() { change_screen(1, 0, 0, [this] { go_title(); }); }   // method_1013(1, 0, 0): bars close and open
    std::unique_ptr<mfield::Field> make_world();
    void new_game();
    void load_slot(int slot);
    void load_image(const doja::Bytes& image);
    void carry(const doja::Bytes& image);                   // start this chapter from an earlier chapter's save
    void begin_carried(bool raise);
    void write_slot(int slot);
    void start_prototype();

    void press(Key);
    void press_title(Key);
    void press_options(Key);
    void press_slots(Key);
    void press_level(Key);
    void press_pause(Key);
    void press_battle(Key);
    std::uint32_t held_keys() const;
    void tick();
    void tick_game();
    std::pair<const void*, unsigned> drawn_{};                  // the field frame in screen_
    void open_screen();                                         // a screen the field asked for (class_5, save, battle)
    mfield::KeyRepeat repeat_;
    mui::JarImages jar_images() const { return {icons_ ? &*icons_ : nullptr, btl_system_ ? &*btl_system_ : nullptr, &system_}; }
    // Sound: the class_1 state, the native player, the SDL queue (rendered in step with the ticks).
    void pump_sound();
    void take_sounds(int kind, int id, int frames);
    void apply_volume() { static const int table[4] = {0, 33, 66, 100}; sound_.option_volume = table[std::clamp(options_.volume, 0, 3)]; sound_.volume_all(sound_.option_volume); }
    std::unique_ptr<msynth::Mixer> mixer_;
    msound::Sound sound_;
    SDL_AudioDeviceID audio_ = 0;
    std::vector<std::int16_t> pcm_;
    void render();
    void draw_title();
    std::vector<std::string> title_entries() const;
    void draw_options();
    void draw_slots();
    void draw_level();
    void draw_pause();
    void draw_world();
    void draw_menu();
    void draw_battle();
    void draw_notice();
    void write_report() const;
    void handle(const SDL_Event&);
};

SDL_Texture* App::panel(const std::string& text, unsigned height) {
    const std::string key = std::to_string(height) + ":" + text;
    auto found = panels_.find(key);
    if (found == panels_.end()) {
        if (panels_.size() > 256) panels_.clear();
        found = panels_.emplace(key, texture(r_, font_.panel(text, height))).first;
    }
    return found->second.get();
}
SDL_Texture* App::line(const std::string& text) {
    auto found = lines_.find(text);
    if (found == lines_.end()) {
        if (lines_.size() > 512) lines_.clear();
        found = lines_.emplace(text, texture(r_, font_.line(text))).first;
    }
    return found->second.get();
}
void App::draw_panel(const std::string& text, unsigned height, int x, int y, bool selected) {
    SDL_Texture* t = panel(text, height);
    const Uint8 shade = selected ? 255 : 120;
    checked(SDL_SetTextureColorMod(t, shade, shade, selected ? 255 : shade));
    SDL_Rect dest{x, y, 240, int(height)};
    checked(SDL_RenderCopy(r_, t, nullptr, &dest));
}
void App::load_title() {
    // j.java case 1: the chapter record (§0 fields 938..941) names three bank-7 effects; they
    // run to their end and are drawn over the background colour into a 256 x 336 picture.
    try {
        if (!tables_ || home_->id() >= tables_->chapters.size()) return;
        const auto& rec = tables_->chapters[home_->id()];
        std::array<std::array<int, 2>, 3> pos{};
        for (std::size_t k = 0; k < 3; ++k) pos[k] = {rec.v941[k][0], rec.v941[k][1]};
        title_ = mfx::compose_title(*home_->chapter, rec.v940, pos, mfx::jar_colour(rec.v938));
        title_text_ = mfx::jar_colour(rec.v939);
    } catch (const std::exception&) {}
}
void App::put_text(const std::string& s, int x, int top, std::uint32_t argb) {
    if (s.empty()) return;
    auto it = text_images_.find(s);
    if (it == text_images_.end()) {
        if (text_images_.size() > 128) text_images_.clear();
        it = text_images_.emplace(s, font_.line(s)).first;
    }
    const Image& t = it->second;
    for (unsigned j = 0; j < t.height; ++j) for (unsigned i = 0; i < t.width; ++i) {
        const int px = x + int(i), py = top - 1 + int(j);
        if ((t.pixels[j * t.width + i] >> 24) && px >= 0 && py >= 0 && px < 240 && py < 320)
            screen_.pixels[std::size_t(py) * 240 + std::size_t(px)] = argb | 0xFF000000u;
    }
}
void App::apply_window() {
#ifdef TRAINMAN_DEVICE
    checked(SDL_RenderSetLogicalSize(r_, 240, height()));
#else
    const int scale = options_.window_scale == 0 ? 2 : options_.window_scale;
    const bool full = (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    if (options_.fullscreen != full) checked(SDL_SetWindowFullscreen(window_, options_.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    checked(SDL_RenderSetLogicalSize(r_, 240, height()));
    SDL_SetWindowMinimumSize(window_, 240, height());
    if (!options_.fullscreen) SDL_SetWindowSize(window_, scale * 240, scale * height());
#endif
    show_help_ = options_.show_help;
}
void App::persist_options() {
    std::string error;
    if (!save::write_options(saves_, options_, &error)) {
        toast_ = std::string(tr("オプションを保存できません: ", "Cannot save options: ")) + error;
        toast_ticks_ = 60;
    }
}
void App::refresh_slots() {
    slot_cache_.assign(save::slot_count, std::nullopt);
    slot_damaged_.assign(save::slot_count, false);
    for (int i = 0; i < save::slot_count; ++i) {
        bool damaged = false;
        slot_cache_[std::size_t(i)] = save::read_slot(saves_, i, &damaged);
        slot_damaged_[std::size_t(i)] = damaged;
    }
}
std::string App::slot_label(int slot) const {
    const auto& game = slot_cache_[std::size_t(slot)];
    const std::string head = std::to_string(slot + 1) + "  ";
    if (slot_damaged_[std::size_t(slot)]) return head + tr("こわれています", "Damaged file");
    if (!game) return head + tr("(あき)", "(empty)");
    const unsigned minutes = game->ticks / (15 * 60);
    char detail[96];
    std::snprintf(detail, sizeof detail, "map %d  (%d,%d)  %u:%02u", game->map, game->x, game->y, minutes / 60, minutes % 60);
    const auto p = msave::preview(game->image);
    std::string text = head + local_time(game->saved_at);
    if (p && p->chapter != home_->id()) text += "  " + mshelf::story_name(p->chapter, options_.language != 0);
    else if (!p && game->chapter_crc != home_->crc) text += tr("  別チャプター", "  other chapter");
    text += "\n   ";
    if (p && !p->map_name.empty()) {                                        // the original's place name (class_10.field_292)
        std::snprintf(detail, sizeof detail, "  %u:%02u", minutes / 60, minutes % 60);
        text += lang::tr(lang::place, p->map_name);
    }
    text += detail;
    return text;
}

void App::use_sound() {
    const int bgm = sound_.current_bgm_;
    sound_.request_bgm(0);
    sound_.attach(nullptr);
    mixer_.reset();
    if (const doja::Bytes* snd = here().chapter->find("snd.dat"))
        try { mixer_ = std::make_unique<msynth::Mixer>(msynth::Bank(*snd)); } catch (const std::exception&) { mixer_.reset(); }
    sound_.attach(mixer_.get());
    apply_volume();
    if (bgm > 0) sound_.request_bgm(bgm);                                 // the same song goes on until the map names its own
}
std::vector<doja::Bytes> App::clear_images() {
    std::vector<doja::Bytes> out;
    for (const auto& c : shelf_.all()) for (const auto& image : c->slots) if (msave::valid(image)) out.push_back(image);
    refresh_slots();
    for (const auto& game : slot_cache_) if (game) if (auto image = image_of(*game); !image.empty()) out.push_back(std::move(image));
    for (int k = 0; k < 16; ++k)                                          // written at every chapter's end (write_slot)
        try { if (auto image = doja::read_local_file(cleared_path(k), msave::slot_size); msave::valid(image)) out.push_back(std::move(image)); } catch (const std::exception&) {}
    return out;
}
std::string App::dump_label(const std::string& name, int slot, const doja::Bytes& image) const {
    const auto p = msave::preview(image);
    if (!p) return name;
    char time[32];
    std::snprintf(time, sizeof time, "%d:%02d", p->seconds / 3600, p->seconds / 60 % 60);
    return name + (slot < 0 ? std::string() : " #" + std::to_string(slot + 1)) + (p->is_clear() ? tr("  クリア", "  cleared") : "") + "\n   " + lang::tr(lang::place, p->map_name) + "  " + time;
}
// A native slot as the original's slot image. A v3 file has none: it is made from the stored
// state when the chapter it belongs to lies beside this one.
doja::Bytes App::image_of(const save::Game& game) {
    if (!game.image.empty() || !tables_) return game.image;
    if (game.visit >= 0) return {};                                       // a place in another chapter: the original has no such save
    for (const auto& c : shelf_.all()) {
        const auto& b = *c;
        if (b.crc != game.chapter_crc) continue;
        msave::Slot s;
        s.seconds = int(game.ticks / 15); s.map = game.map; s.layer = game.layer; s.x = game.x; s.y = game.y; s.dir = game.facing; s.dungeon = game.dungeon;
        auto events = game.events;
        events.bank5_variables = {b.id(), b.id()};
        try { return msave::save(*tables_, b.id(), game.party, events, s); } catch (const std::exception&) { return {}; }
    }
    return {};
}
void App::open_rows(Mode mode) {
    refresh_slots();
    rows_.clear();
    const int chapter = home_->id();
    const auto takes = [&](const doja::Bytes& image) {
        if (image.empty() || !tables_) return false;
        const auto p = msave::preview(image);
        return p && (mode == Mode::start ? msave::fits(*tables_, chapter, int(carried_.size()), *p) : msave::sources(*tables_, chapter) == 1 && msave::can_inherit(*tables_, chapter, *p));
    };
    for (int i = 0; i < save::slot_count; ++i) {
        const auto& game = slot_cache_[std::size_t(i)];
        const auto of = game ? owner(*game) : nullptr;
        const bool here = of && of->id() == home_->id();
        Row row{Row::native, i, slot_label(i), {}, mode == Mode::save || here};
        if (game && mode != Mode::save && (mode == Mode::start || !here)) {
            row.image = image_of(*game);
            if (!takes(row.image)) row.image.clear();
            if (mode == Mode::load && !row.image.empty()) row.label += tr(" 引き継ぐ", " carry over");
            row.usable = !row.image.empty() || (of && mode == Mode::load);
        }
        if (mode != Mode::start || !row.image.empty()) rows_.push_back(std::move(row));
    }
    if (mode == Mode::load)
        for (int k = 0; k < msave::slot_count; ++k)
            if (const auto& image = home_->slots[std::size_t(k)]; msave::valid(image))
                rows_.push_back({Row::dump, k, dump_label(home_->path.stem().u8string(), k, image), image, true});
    if (mode == Mode::start) {
        for (const auto& b : shelf_.all())
            for (int k = 0; k < msave::slot_count; ++k)
                if (takes(b->slots[std::size_t(k)])) rows_.push_back({Row::dump, k, dump_label(b->path.stem().u8string(), k, b->slots[std::size_t(k)]), b->slots[std::size_t(k)], true});
        for (int k = 15; k >= 0; --k)                                     // the latest chapter first
            try {
                const auto image = doja::read_local_file(cleared_path(k), msave::slot_size);
                if (takes(image) && std::none_of(rows_.begin(), rows_.end(), [&](const Row& r) { return r.image == image; }))
                    rows_.push_back({Row::dump, k, dump_label(std::string(tr("クリア記録 ", "Kept clear save ")) + std::to_string(k), -1, image), image, true});
            } catch (const std::exception&) {}
        rows_.push_back({Row::cold, -1, tr("引き継がずに始める\n   (原作にはない)", "Start without a save\n   (not in the original)"), {}, true});
    }
    rows_.push_back({Row::back, -1, tr("もどる", "Back"), {}, true});
    mode_ = mode; cursor_ = 0;
}

void App::find_language() {
    std::error_code ec;
    std::filesystem::path found;
    for (const auto& folder : shelf_.folders())
        for (const auto& entry : std::filesystem::directory_iterator(folder.empty() ? std::filesystem::path(".") : folder, ec))
            if (entry.path().extension() == ".ftlang" && (found.empty() || entry.path() < found)) found = entry.path();
    if (found == pack_file_ && (found.empty() || std::filesystem::last_write_time(found, ec) == pack_time_)) return;
    pack_file_ = found;
    pack_time_ = found.empty() ? std::filesystem::file_time_type{} : std::filesystem::last_write_time(found, ec);
    try { lang::load(found.empty() ? nullptr : std::make_shared<const lang::Pack>(doja::read_local_file(found, 16 << 20))); }
    catch (const std::exception&) { lang::load(nullptr); }
}
void App::apply_language() {
    lang::use(options_.language != 0);
    icons_ = icons_japanese_;
    if (icons_ && lang::active()) { small_words(*icons_, 96, 40, 62, "JOB ABILITY"); small_words(*icons_, 96, 48, 40, "ABILITY"); }
    system_ = system_japanese_;
    for (auto& t : system_) t = lang::tr(lang::system, t);
    if (world_) world_->change_language();
}
std::string App::remembered() const {
    try { const auto b = doja::read_local_file(saves_ / "chapter.txt", 1024); return std::string(b.begin(), b.end()); } catch (const std::exception&) { return {}; }
}
std::shared_ptr<const mshelf::Cartridge> App::owner(const save::Game& game) {
    if (game.chapter_crc == home_->crc) return home_;
    for (const auto& c : shelf_.all()) if (c->crc == game.chapter_crc) return c;
    const auto p = msave::preview(game.image);                            // a chapter that was rebuilt since has another checksum
    if (!p) return nullptr;
    if (p->chapter == home_->id()) return home_;
    for (const auto& c : shelf_.stories()) if (c->id() == p->chapter) return c;
    return nullptr;
}
void App::open_stories() {
    shelf_.refresh();                                                     // files may have come since
    find_language();
    apply_language();
    stories_ = shelf_.stories();
    rows_.clear();
    cursor_ = 0;
    for (std::size_t i = 0; i < stories_.size(); ++i) {
        const auto& c = *stories_[i];
        std::error_code ec;
        const bool made = std::filesystem::file_size(c.path, ec) > 800064;   // more than a phone holds: no dump
        if (c.id() == home_->id()) cursor_ = int(i);
        rows_.push_back({Row::story, int(i), mshelf::story_name(c.id(), options_.language != 0) + (made ? tr("  (復元)", "  (rebuilt)") : ""), {}, true});
    }
    rows_.push_back({Row::rebuild, -1, tr("失われた章を復元する…", "Rebuild the lost chapters..."), {}, true});
    rows_.push_back({Row::back, -1, tr("もどる", "Back"), {}, true});
    after_slots_ = Mode::title;
    mode_ = Mode::story;
}
void App::take_story(std::shared_ptr<const mshelf::Cartridge> next) {
    world_.reset(); menu_.reset(); battle_.reset(); guest_.reset(); carried_.clear();
    home_ = std::move(next);
    use_sound();
    tables_.reset();
    try { tables_ = mdata::read_tables(*home_->chapter); } catch (const std::exception&) {}
    load_title();
    if (cfg_.smoke) return;
    std::error_code ec;
    std::filesystem::create_directories(saves_, ec);
    std::ofstream(saves_ / "chapter.txt", std::ios::binary | std::ios::trunc) << home_->path.filename().u8string();
}
void App::rebuild_chapters() {
#ifdef _WIN32
    const auto program = base_path() / "rebuilder" / "chapter_rebuilder.exe";
#else
    const auto program = base_path() / "rebuilder" / "chapter_rebuilder";
#endif
    std::error_code ec;
    const auto whole = [&ec](const std::filesystem::path& p) { return std::filesystem::absolute(p.empty() ? std::filesystem::path(".") : p, ec); };
    const auto folder = whole(shelf_.folders().front()), out = whole(shelf_.folders().back());
    std::vector<std::string> arguments{"--dumps", folder.u8string(), "--out", out.u8string()};
    if (!cfg_.jar.empty()) { arguments.push_back("--jar"); arguments.push_back(std::filesystem::absolute(cfg_.jar, ec).u8string()); }
    for (const auto& entry : std::filesystem::directory_iterator(folder, ec))
        if (entry.path().extension() == ".obb") { arguments.push_back("--obb"); arguments.push_back(entry.path().u8string()); break; }
    if (!cfg_.smoke && start_program(program, arguments)) {
        if (options_.fullscreen) SDL_MinimizeWindow(window_);
        toast_ = tr("別のウィンドウで開きました", "Opened in its own window"); toast_ticks_ = 45;
        return;
    }
    show_notice(std::string(tr("この版には復元ツールがありません。\nFFOracle の Ports > Lost chapters で作り、\nつぎのフォルダに入れてください:\n",
                               "This build has no rebuilder. Make the\nchapters with FFOracle (Ports > Lost\nchapters) and put them into this folder:\n")) + out.u8string());
}

std::unique_ptr<mfield::Field> App::make_world() {
    auto w = std::make_unique<mfield::Field>(*here().chapter, [this](int bank, int id) {
        mfield::Text t;
        const auto& names_ = here().names;
        if (bank == 0 && id >= 0 && std::size_t(id) < names_.size()) { t.text = names_[std::size_t(id)].first; t.speaker = names_[std::size_t(id)].second; }
        else if (bank == 1 && id >= 0 && std::size_t(id) < system_.size()) t.text = system_[std::size_t(id)];
        return t;
    }, std::uint64_t(std::time(nullptr)));
    w->new_game();                      // class_20 method_860 + method_932 (party state of a new game)
    w->set_images(jar_images());
    w->at_hand = [this](int id, int map) { return id == home_->id() || shelf_.find(id, map) != nullptr; };
    return w;
}
// A way of the Finale's world into a map of another chapter, and back: a fresh field on that chapter's file goes on with the
// party, the flags and the place (ENHANCEMENT; Android loads the other chapter's data at the same moment).
void App::visit(std::shared_ptr<const mshelf::Cartridge> next) {
    const auto luggage = world_->leave();
    menu_.reset();
    const bool other = next.get() != guest_.get();
    guest_ = next.get() == home_.get() ? nullptr : std::move(next);
    if (other) use_sound();
    world_ = make_world();
    world_->arrive(luggage);
    mshelf::fill_pages(world_->state, clear_images(), world_->tables());
}
void App::go_on(int chapter) {
    const auto next = shelf_.find(chapter, -1);
    if (!next || !tables_) { go_title(); return; }
    try {
        auto image = msave::save(world_->tables(), here().id(), world_->party, world_->state, world_->slot_state(int(play_ticks_ / 15)));
        keep_clear(image, here().id());
        world_.reset(); menu_.reset();
        guest_.reset(); home_ = next;
        use_sound();
        tables_ = mdata::read_tables(*home_->chapter);
        load_title();
        carried_ = {std::move(image)};
        begin_carried(false);
    } catch (const std::exception& e) { world_.reset(); show_notice(std::string(tr("次の章を始められません: ", "Cannot begin the next chapter: ")) + e.what()); }
}
std::filesystem::path App::cleared_path(int chapter) const { return saves_ / ("cleared_" + std::to_string(chapter) + ".slot"); }
void App::keep_clear(const doja::Bytes& image, int chapter) {
    std::error_code ec;
    std::filesystem::create_directories(saves_, ec);
    std::ofstream out(cleared_path(chapter), std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(image.data()), std::streamsize(image.size()));
}
void App::new_game() {
    come_home();
    // Chapter start map: boot section 0 detail field_943, which is 0 in all six dumps; the
    // header entry places the player (layer -1).
    try {
        menu_.reset();
        world_ = make_world();
        sound_.request_bgm(0);                                            // leave the title's music
        world_->request_map(0, -1, 0, 0, 0);
        play_ticks_ = 0;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        menu_.reset();
        world_.reset();
        show_notice(std::string(tr("ニューゲームを開始できません: ", "Cannot start a new game: ")) + e.what());
    }
}
void App::start_prototype() {
    come_home();
    try {
        menu_.reset();
        world_ = make_world();
        sound_.request_bgm(0);
        world_->party.slots[std::size_t(world_->party.side)][0] = prototype_member;
        world_->request_map(cfg_.map, -1, 0, 0, 0);
        play_ticks_ = 0;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        show_notice(std::string(tr("マップを読み込めません: ", "Cannot load the map: ")) + e.what());
    }
}
void App::load_slot(int slot) {
    const auto& game = slot_cache_[std::size_t(slot)];
    if (!game) return;
    const auto of = owner(*game);
    if (!of) {
        show_notice(tr("このセーブのチャプターのファイルが\nフォルダにありません。", "The chapter file of this save is not in\nthe folder."));
        return;
    }
    if (of->id() != home_->id() || (of->crc != home_->crc && of->crc == game->chapter_crc)) take_story(of);
    try {
        menu_.reset();
        come_home();
        if (game->visit >= 0) {
            guest_ = shelf_.find(game->visit, game->map);
            if (!guest_) { show_notice(std::string(tr("この章のファイルがありません: ", "The file of this chapter is not in the folder: ")) + std::to_string(game->visit)); return; }
            use_sound();
        }
        world_ = make_world();
        sound_.request_bgm(0);
        if (!game->anywhere && !game->image.empty()) {                      // a save the original also has: its own way in
            if (!world_->continue_slot(game->image)) throw std::runtime_error("save_image_refused");
            world_->state.pages = game->events.pages;
            play_ticks_ = game->ticks;
            mode_ = Mode::play;
            return;
        }
        world_->save_flags = world_->chapters_played = 0;
        if (!game->image.empty()) if (const auto p = msave::preview(game->image)) { world_->save_flags = p->flags; world_->chapters_played = p->played; }
        world_->state = game->events;
        world_->state.home_page = world_->state.page = field::page_of(here().id());
        if (game->image.empty()) world_->state.bank5_variables = {here().id(), here().id()};   // v3 files left them at 0
        world_->party = game->party;
        for (auto& m : world_->party.members) m.name = lang::shown_name(m.name);
        world_->dungeon() = game->dungeon;
        world_->request_map(game->map, game->layer, game->x, game->y, game->facing, 2);   // the continue load (method_189 mode 2)
        play_ticks_ = game->ticks;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        show_notice(std::string(tr("ロードできません: ", "Cannot load: ")) + e.what());
    }
}
void App::load_image(const doja::Bytes& image) {                          // class_20.method_1094 + class_10.method_177
    try {
        menu_.reset();
        come_home();
        world_ = make_world();
        sound_.request_bgm(0);
        int seconds = 0;
        if (!world_->continue_slot(image, &seconds)) throw std::runtime_error("save_image_refused");
        play_ticks_ = unsigned(std::max(seconds, 0)) * 15;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        menu_.reset(); world_.reset();
        show_notice(std::string(tr("ロードできません: ", "Cannot load: ")) + e.what());
    }
}
void App::come_home() {
    if (!guest_) return;
    guest_.reset();
    use_sound();
}
void App::carry(const doja::Bytes& image) {
    if (mode_ != Mode::start) carried_.clear();
    carried_.push_back(image);
    if (tables_ && int(carried_.size()) < msave::sources(*tables_, home_->id())) { open_rows(Mode::start); return; }   // Dusk: now the save of the other side
    if (tables_ && msave::offers_level(carried_, *tables_, home_->id())) { mode_ = Mode::level; cursor_ = 0; return; }   // class_20 state 122
    change_screen(3, 0, 3, [this] { begin_carried(false); });
}
void App::begin_carried(bool raise) {                                     // class_20.method_1099 + class_10.method_176
    try {
        menu_.reset();
        come_home();
        world_ = make_world();
        sound_.request_bgm(0);
        if (!world_->start_from(carried_, raise)) throw std::runtime_error("save_image_refused");
        if (home_->id() >= 11) mshelf::fill_pages(world_->state, clear_images(), world_->tables(), home_->id());
        play_ticks_ = 0;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        menu_.reset(); world_.reset();
        show_notice(std::string(tr("引き継げません: ", "Cannot carry the save over: ")) + e.what());
    }
}
void App::write_slot(int slot) {
    save::Game game;
    const auto& p = world_->player().w;
    game.chapter_crc = home_->crc;
    game.map = world_->map_id(); game.layer = p[2]; game.x = p[3]; game.y = p[4]; game.facing = p[23] & 3;
    game.ticks = play_ticks_;
    game.saved_at = std::uint64_t(std::time(nullptr));
    game.events = world_->state;
    game.party = world_->party;
    if (guest_) game.visit = guest_->id();
    game.dungeon = world_->dungeon();
    std::string error;
    auto moment = world_->slot_state(int(play_ticks_ / 15));
    const auto& ui = world_->ui_request();
    if (ui && ui->kind == mfield::Field::chapter_save) {                   // where the next chapter starts
        const auto& t = ui->resume;
        game.map = t.map; game.layer = t.layer; game.x = t.x; game.y = t.y; game.facing = t.dir & 3;
        moment.map = t.map; moment.layer = t.layer; moment.x = t.x; moment.y = t.y; moment.dir = t.dir;
    }
    game.anywhere = !(ui && (ui->kind == mfield::Field::save || ui->kind == mfield::Field::chapter_save)) &&
                    !(after_slots_ == Mode::menu && menu_ && menu_->want == mmenu::Want::save);
    try { if (!guest_) game.image = msave::save(world_->tables(), home_->id(), world_->party, world_->state, moment); }
    catch (const std::exception&) { game.image.clear(); game.anywhere = true; }
    if (guest_) game.anywhere = true;
    const bool written = save::write_slot(saves_, slot, game, &error);
    if (!game.image.empty() && ui && ui->kind == mfield::Field::chapter_save) keep_clear(game.image, home_->id());
    if (written) toast_ = tr("セーブしました", "Game saved");
    else toast_ = std::string(tr("セーブできません: ", "Cannot save: ")) + error;
    toast_ticks_ = 45;
    if (after_slots_ == Mode::menu && menu_) { menu_->resume(written); mode_ = Mode::menu; return; }   // the menu's save row
    if (world_->ui_request()) world_->finish_ui(written);
    mode_ = Mode::play;
}

// ------------------------------------------------------------------------------ input
void App::press_title(Key key) {
    if (key != Key::left && key != Key::right) take_sounds(1, 1, 0);
    if (!title_menu_) {                                        // PUSH ANY KEY
        if (key == Key::back) { mode_ = Mode::quit; cursor_ = 1; return; }   // the right soft key: 終了
        title_menu_ = true;
        refresh_slots();                                       // the jar starts on Load when a save exists
        cursor_ = 0;
        for (std::size_t i = 0; i < slot_cache_.size(); ++i)
            if (slot_cache_[i]) if (const auto of = owner(*slot_cache_[i]); of && of->id() == home_->id()) { cursor_ = 1; break; }
        return;
    }
    constexpr int count = 5;
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::confirm) {
        switch (cursor_) {
        case 0:
            if (tables_ && msave::needs(*tables_, home_->id()).required) { after_slots_ = Mode::title; carried_.clear(); open_rows(Mode::start); break; }
            change_screen(3, 0, 3, [this] { new_game(); }); break;        // method_189 from the title: method_1013(3, 0, 3)
        case 1: after_slots_ = Mode::title; open_rows(Mode::load); break;
        case 2: open_stories(); break;
        case 3: after_slots_ = Mode::title; mode_ = Mode::options; cursor_ = 0; break;
        default: change_screen(3, 0, 3, [this] { start_prototype(); }); break;
        }
    } else if (key == Key::back) title_menu_ = false;
}
void App::press_quit(Key key) {                                // method_1128(1, null, field_1040[430], 101, 2)
    if (key == Key::up || key == Key::down) { take_sounds(1, 1, 0); cursor_ ^= 1; }
    else if (key == Key::confirm || key == Key::back) {
        take_sounds(1, 1, 0);
        if (key == Key::confirm && cursor_ == 0) running_ = false;            // method_1113
        mode_ = Mode::title; cursor_ = 0;
    }
}
void App::press_options(Key key) {
#ifdef CONSOLE_UPDATES
    constexpr int count = 8;
    if (cursor_ == 6 && key == Key::confirm) { updates_.open(); return; }
#else
    constexpr int count = 7;
#endif
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::back || (key == Key::confirm && cursor_ == count - 1)) { mode_ = after_slots_ == Mode::pause ? Mode::pause : Mode::title; cursor_ = 0; }
    else if (key == Key::left || key == Key::right || key == Key::confirm) {
        const int step = key == Key::left ? -1 : 1;
        switch (cursor_) {
        case 0: options_.window_scale = (options_.window_scale + 7 + step) % 7; break;     // auto, 1x..6x
        case 1: options_.fullscreen = !options_.fullscreen; break;
        case 2: options_.show_help = !options_.show_help; break;
        case 3: options_.soft_keys = !options_.soft_keys; break;
        case 4: options_.language = options_.language ? 0 : 1; apply_language(); break;
        case 5: options_.volume = (options_.volume + 4 + step) % 4; apply_volume(); break;   // as soft key 1 in the jar (method_35)
        default: break;
        }
        apply_window();
        persist_options();
    }
}
void App::press_slots(Key key) {
    const int count = int(rows_.size());
    const Row row = rows_.at(std::size_t(cursor_));
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::back || (key == Key::confirm && row.kind == Row::back)) {
        cursor_ = mode_ == Mode::start ? 0 : mode_ == Mode::story ? 2 : 1; mode_ = after_slots_;
        if (mode_ == Mode::menu && menu_) menu_->resume(false);
        else if (mode_ == Mode::play && world_ && world_->ui_request()) world_->finish_ui(false);
    } else if (key == Key::confirm) {
        if (row.kind == Row::story) { if (stories_.at(std::size_t(row.slot))->crc != home_->crc) take_story(stories_[std::size_t(row.slot)]); go_title(); }
        else if (row.kind == Row::rebuild) rebuild_chapters();
        else if (mode_ == Mode::save) write_slot(row.slot);
        else if (row.kind == Row::cold) change_screen(3, 0, 3, [this] { new_game(); });
        else if (mode_ == Mode::start) carry(row.image);
        else if (row.kind == Row::dump) change_screen(3, 0, 3, [this, image = row.image] { load_image(image); });
        else if (!row.image.empty()) carry(row.image);                    // another chapter's clear save: this chapter can go on from it
        else if (row.usable) change_screen(3, 0, 3, [this, slot = row.slot] { load_slot(slot); });
        else load_slot(row.slot);                                         // nothing to load, or the notice
    }
}
void App::press_level(Key key) {
    if (key == Key::up || key == Key::down) cursor_ ^= 1;
    else if (key == Key::back) { mode_ = after_slots_; cursor_ = 0; }
    else if (key == Key::confirm) change_screen(3, 0, 3, [this, raise = cursor_ == 0] { begin_carried(raise); });
}
void App::press_pause(Key key) {
    constexpr int count = 4;                                   // resume, save, options, title
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::back) mode_ = Mode::play;
    else if (key == Key::confirm) {
        switch (cursor_) {
        case 0: mode_ = Mode::play; break;
        case 1:
            if (!world_->can_save()) { toast_ = tr("いまはセーブできません", "Cannot save during an event"); toast_ticks_ = 45; break; }
            after_slots_ = Mode::pause; open_rows(Mode::save); break;
        case 2: after_slots_ = Mode::pause; mode_ = Mode::options; cursor_ = 0; break;
        default: leave_to_title(); break;
        }
    }
}
void App::press_battle(Key key) {
    if (!battle_) return;
    if (!battle_->waiting_for_command()) {                          // the battle reads the DoJa keys itself
        static const std::uint32_t masks[6] = {mfield::keys::up, mfield::keys::down, mfield::keys::left, mfield::keys::right,
                                               mfield::keys::confirm, mfield::keys::soft2};
        pressed_ |= masks[int(key)];
        return;
    }
    if (key == Key::up || key == Key::down) cursor_ ^= 1;
    else if (key == Key::confirm) {
        if (cursor_ == 0) { battle_.reset(); world_->skip_battle(); mode_ = Mode::play; }
        else go_title();
    }
}
void App::press(Key key) {
    if (change_.active()) return;                                         // the loop skips the frame's logic
    switch (mode_) {
    case Mode::logo: if (key == Key::confirm) pressed_ |= mfield::keys::confirm; break;
    case Mode::quit: press_quit(key); break;
    case Mode::title: press_title(key); break;
    case Mode::options: press_options(key); break;
    case Mode::load: case Mode::save: case Mode::start: case Mode::story: press_slots(key); break;
    case Mode::level: press_level(key); break;
    case Mode::pause: press_pause(key); break;
    case Mode::battle: press_battle(key); break;
    case Mode::play: case Mode::menu: {
        static const std::uint32_t masks[6] = {mfield::keys::up, mfield::keys::down, mfield::keys::left, mfield::keys::right,
                                               mfield::keys::confirm, mfield::keys::soft2};
        pressed_ |= masks[int(key)];
        break;
    }
    case Mode::notice:
        if (key == Key::confirm || key == Key::back) go_title();
        break;
    }
}
std::uint32_t App::held_keys() const {
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    std::uint32_t held = 0;
    if (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) held |= mfield::keys::up;
    if (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) held |= mfield::keys::down;
    if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) held |= mfield::keys::left;
    if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) held |= mfield::keys::right;
    if (k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_SPACE]) held |= mfield::keys::confirm;
    const bool naming = mode_ == Mode::menu && menu_ && menu_->entering_name();
    if (k[SDL_SCANCODE_X] || (!naming && k[SDL_SCANCODE_BACKSPACE])) held |= mfield::keys::soft2;
    if (naming && k[SDL_SCANCODE_BACKSPACE]) held |= mfield::keys::soft1;
    if (pad_) {
        if (pad_->down(SDL_CONTROLLER_BUTTON_DPAD_UP)) held |= mfield::keys::up;
        if (pad_->down(SDL_CONTROLLER_BUTTON_DPAD_DOWN)) held |= mfield::keys::down;
        if (pad_->down(SDL_CONTROLLER_BUTTON_DPAD_LEFT)) held |= mfield::keys::left;
        if (pad_->down(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) held |= mfield::keys::right;
        if (pad_->down(SDL_CONTROLLER_BUTTON_A)) held |= mfield::keys::confirm;
        if (pad_->down(SDL_CONTROLLER_BUTTON_B)) held |= mfield::keys::soft2;
        if (pad_->down(SDL_CONTROLLER_BUTTON_X)) held |= mfield::keys::soft1;
        if (pad_->down(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) held |= 1u << 1;
        if (pad_->down(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) held |= 1u << 3;
    }
    if (k[SDL_SCANCODE_C] || k[SDL_SCANCODE_TAB]) held |= mfield::keys::soft1;
    if (k[SDL_SCANCODE_Q]) held |= 1u << 1;                                // the phone's 1 and 3: previous / next member, page
    if (k[SDL_SCANCODE_E]) held |= 1u << 3;
    return held;
}
void App::take_sounds(int kind, int id, int frames) {
    static const bool log = std::getenv("TRAINMAN_SOUND_LOG") != nullptr;   // debug: one line per class_1 request
    if (log) std::cerr << "sound " << kind << ' ' << id << ' ' << frames << " (tick " << play_ticks_ << ", mode " << int(mode_) << ")\n";
    switch (kind) {
    case 0: sound_.request_bgm(id); break;                                // method_39
    case 1: sound_.request_se(id); break;                                 // method_37
    case 2: sound_.request_jingle(id); break;                             // method_40
    case 3: sound_.fade(id, frames); break;                               // method_30
    case 4: sound_.mute_bgm(); break;                                     // method_34
    case 5: sound_.fade_cancel(); break;                                  // method_29
    case 7: sound_.request_se2(id); break;                                // method_38
    default: break;
    }
}
void App::pump_sound() {
    if (world_) {
        for (const auto& r : world_->sound_requests) take_sounds(r.kind, r.id, r.frames);
        world_->sound_requests.clear();
    }
    if (battle_) {
        for (const auto& r : battle_->sound_requests) take_sounds(r.first, r.second, 0);
        battle_->sound_requests.clear();
    }
    if (menu_) {
        for (const auto& r : menu_->sound_requests) take_sounds(r.first, r.second, 0);
        menu_->sound_requests.clear();
    }
    if (mode_ == Mode::play) sound_.fade_step();                          // class_10's field frame: method_31
    sound_.frame();                                                       // the main loop: method_33
    if (world_) world_->bgm_playing = sound_.bgm_playing();
    if (!mixer_) return;
    constexpr std::size_t frames = msynth::sample_rate / 15;              // one tick
    pcm_.resize(frames * 2);
    mixer_->render(pcm_.data(), frames, &sound_);
    if (audio_) {
        if (SDL_GetQueuedAudioSize(audio_) > std::uint32_t(msynth::sample_rate / 4 * 4)) SDL_ClearQueuedAudio(audio_);   // > 250 ms behind
        SDL_QueueAudio(audio_, pcm_.data(), std::uint32_t(pcm_.size() * sizeof(std::int16_t)));
    }
}
void App::tick() {
    tick_game();
    soft_keys();
    pump_sound();
    ++frames_;
}
void App::cycle_volume() {
    options_.volume = (std::clamp(options_.volume, 0, 3) + 1) % 4;
    apply_volume(); persist_options();
    if (options_.soft_keys) return;                                       // the label shows it
    toast_ = std::string(tr("音量: ", "Volume: ")) + std::to_string(std::array<int, 4>{0, 33, 66, 100}[std::size_t(options_.volume)]); toast_ticks_ = 20;
}
void App::soft_keys() {
    if (change_.active()) return;                                         // the loop skips the state: its labels stay
    mui::SoftKeys keys;
    bool volume = false;
    switch (mode_) {
    case Mode::logo: case Mode::notice: keys.set(0, 0); break;
    case Mode::title: keys.set(0, title_menu_ ? 1 : 3); volume = true; break;
    case Mode::quit: case Mode::options: case Mode::load: case Mode::save: case Mode::start: case Mode::story: case Mode::level: case Mode::pause: keys.set(0, 1); break;
    case Mode::play: if (world_) { keys = world_->labels(); volume = world_->volume_key(); } break;
    case Mode::menu: if (menu_) keys = menu_->labels; break;
    case Mode::battle: if (battle_) { keys = battle_->labels; volume = battle_->volume_key(); } break;
    }
    if (volume) keys.volume(std::clamp(options_.volume, 0, 3));
    shown_.set(keys.left, keys.right);
}
void App::change_screen(int next, int out, int in, std::function<void()> then) {
    if (!change_.start(next, out, in)) { then(); return; }               // both none: method_856 at once
    change_then_ = std::move(then);
}
void App::tick_game() {
    if (toast_ticks_) --toast_ticks_;
    if (change_.active()) {                                               // the field_905 block at the head of the loop
        const bool frozen = change_.update();
        if (change_.switched() && change_then_) {                         // the cover is whole: method_852 changes the state
            const auto then = std::move(change_then_);
            change_then_ = nullptr;
            then();
        }
        if (frozen) { pressed_ = 0; return; }
    }
    if (mode_ == Mode::title) ++title_ticks_;
    if (mode_ == Mode::logo) {
        const bool leave = logo_.update((pressed_ & mfield::keys::confirm) != 0);
        pressed_ = 0;
        logo_.draw(screen_, logos_[0] ? &*logos_[0] : nullptr, logos_[1] ? &*logos_[1] : nullptr);
        if (leave) change_screen(1, 1, 1, [this] { go_title(); });       // method_1013(1, 1, 1): white out and in
        return;
    }
    if (mode_ == Mode::battle && battle_) {
        battle_->update(pressed_, cfg_.smoke ? 0u : held_keys());
        if (battle_->volume_key() && (pressed_ & mfield::keys::soft1)) cycle_volume();
        pressed_ = 0;
        for (const auto& r : battle_->sound_requests) take_sounds(r.first, r.second, 0);   // before the battle may end
        battle_->sound_requests.clear();
        if (!battle_->error().empty()) {
            last_error_ = battle_->error();
            show_notice(std::string(tr("この戦闘はまだ実行できません: ", "This battle cannot run yet: ")) + battle_->error());
            battle_.reset();
        } else if (battle_->finished()) {                                 // method_641 handed a mode to the main loop
            if (battle_->next_mode() == 1) {
                // The game over: method_641 hands mode 1 (field_679) to the main loop, whose
                // method_852 tears the game down and opens the title (class_1.method_39(0), the
                // title's first state); unsaved progress is gone, as on the phone.
                battle_.reset();
                take_sounds(0, 0, 0);                                     // class_1.method_39(0)
                go_title();
            } else {
                const int flags = battle_->result_flags();
                battle_.reset();
                world_->finish_battle(flags);
                mode_ = Mode::play;
            }
        }
        return;
    }
    if ((mode_ != Mode::play && mode_ != Mode::menu) || !world_) return;
    mfield::Input in;
    in.pressed = pressed_;
    in.held = (cfg_.smoke ? 0u : held_keys()) | pressed_;
    in.repeat = repeat_.step(in.held, in.pressed);
    pressed_ = 0;
    if (mode_ == Mode::menu) {                                            // the main loop runs class_5 instead of the field
        if (!menu_) { mode_ = Mode::play; return; }
        menu_->play_seconds = play_ticks_ / 15;
        menu_->frame = int(frames_);
        const bool open = menu_->update(in);
        ++play_ticks_;
        if (menu_->volume_changed) { menu_->volume_changed = false; options_.volume = menu_->volume; apply_volume(); persist_options(); }
        switch (menu_->want) {
        case mmenu::Want::save: case mmenu::Want::suspend:                // the jar's save screens -> FFTrainman's slots (ENHANCEMENT)
            after_slots_ = Mode::menu; open_rows(Mode::save);
            return;
        case mmenu::Want::title:                                          // class_5: method_1013(1, 0, 0)
            leave_to_title();
            return;
        default: break;
        }
        if (open) return;
        world_->finish_ui();                                              // method_86; the field's frame follows in the same loop pass
        mode_ = Mode::play;
    }
    if (!world_->update(in)) {
        last_error_ = world_->error();
        show_notice(std::string(tr("このイベントはまだ実行できません: ", "This event cannot run yet: ")) + world_->error() +
                    tr("\n(マップ ", "\n(map ") + std::to_string(world_->map_id()) + ")");
        return;
    }
    ++play_ticks_;
    if (world_->volume_key() && (in.pressed & mfield::keys::soft1)) cycle_volume();
    if (world_->ui_request()) open_screen();
}
void App::open_screen() {
    const auto ui = *world_->ui_request();
    switch (ui.kind) {
    case mfield::Field::menu: case mfield::Field::party_swap: case mfield::Field::shop: case mfield::Field::name_input: case mfield::Field::help:
        if (!menu_) menu_ = std::make_unique<mmenu::Menu>(*world_, jar_images());
        menu_->volume = std::clamp(options_.volume, 0, 3);
        menu_->open(ui);                                                  // class_5.method_85; its first frame is the next one
        mode_ = Mode::menu;
        break;
    case mfield::Field::battle:
        cursor_ = 0; mode_ = Mode::battle;
        battle_ = std::make_unique<mbattle::Battle>(*here().chapter, world_->tables(), world_->party, world_->rng(), jar_images());
        battle_->begin(mbattle::Start{ui.args, world_->battle_fixed_party()});
        break;
    case mfield::Field::save: case mfield::Field::chapter_save:           // the jar's save screen -> FFTrainman's slots (ENHANCEMENT)
        after_slots_ = Mode::play; open_rows(Mode::save);
        break;
    case mfield::Field::other_chapter: {                                  // a way of the Finale's world
        const auto next = ui.args[1] ? nullptr : ui.args[0] == home_->id() ? home_ : shelf_.find(ui.args[0], ui.resume.map);
        if (next) { visit(next); break; }
        toast_ = std::string(tr("この先の章のファイルがありません: ", "The file of that chapter is not in the folder: ")) + std::to_string(ui.args[0]);
        toast_ticks_ = 60;
        world_->stay();
        break;
    }
    case mfield::Field::chapter_end:                                      // mode 1052672: method_1013(field_311[k], 0, 0)
        if (ui.args[0] >= 2) {                                            // through the gate 0x61 to another chapter
            if (guest_ && ui.args[1] == home_->id()) change_screen(3, 0, 3, [this] { visit(home_); });
            else change_screen(3, 0, 3, [this, chapter = ui.args[1]] { go_on(chapter); });
            break;
        }
        change_screen(1, 0, 0, [this] { world_.reset(); sound_.request_bgm(0); come_home(); go_title(); });
        break;
    default: world_->finish_ui();
    }
}

// ---------------------------------------------------------------------------- drawing
// The jar's title (j.c(Graphics), V 1 and 2). Text is FFTrainman's font (ENHANCEMENT); the
// picture, icons, positions, colours and window are the jar's. Story select is the jar's
// too; Options and the map are FFTrainman's (the jar also has server save, help and the official site).
std::vector<std::string> App::title_entries() const {
    return {options_.language ? "New Game" : sysmes(375, "ニューゲーム"), options_.language ? "Load Game" : sysmes(376, "ロードゲーム"),
            options_.language ? "Story select" : sysmes(378, "ストーリー選択"), tr("オプション", "Options"), tr("試作マップ", "Prototype Map")};
}
void App::present() {
    if (!frame_) frame_ = Texture(checked(SDL_CreateTexture(r_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 240, 320)), SDL_DestroyTexture);
    checked(SDL_UpdateTexture(frame_.get(), nullptr, screen_.pixels.data(), 240 * 4));
    checked(SDL_RenderCopy(r_, frame_.get(), nullptr, &picture));
}
void App::draw_logo() { drawn_ = {}; present(); }                          // painted by the tick
void App::window(int x, int y, int w, int h) {                             // eight bands, three border lines, icon_all corners
    mfx::Canvas cv{screen_};
    for (int n = 0; n < 8; ++n)
        cv.fill(x + 3, y + 3 + (h - 6) * n / 8, w - 6, (h - 6 + 7) / 8, 56 - n * 40 / 7, 56 - n * 40 / 7, 160 - n * 72 / 7, 255);
    static constexpr int greys[3] = {0xB4, 0xF8, 0x78};                   // j.n: -4934476, -460552, -8882056
    for (int n = 0; n < 3; ++n) {
        const int g = greys[n];
        cv.fill(x + 3, y + n, w - 5, 1, g, g, g, 255);                    // drawLine includes both ends
        cv.fill(x + 3, y + h - 3 + n, w - 5, 1, g, g, g, 255);
        cv.fill(x + n, y + 3, 1, h - 5, g, g, g, 255);
        cv.fill(x + w - 3 + n, y + 3, 1, h - 5, g, g, g, 255);
    }
    if (icons_) {
        cv.blit(*icons_, x, y, 0, 40, 4, 4); cv.blit(*icons_, x + w - 4, y, 4, 40, 4, 4);
        cv.blit(*icons_, x, y + h - 4, 0, 44, 4, 4); cv.blit(*icons_, x + w - 4, y + h - 4, 4, 44, 4, 4);
    }
}
void App::draw_quit() {                                                    // the title under the dialog (method_1132)
    draw_title();
    std::vector<std::string> rows{std::string()};
    for (const char c : options_.language ? std::string("Quit the game?") : sysmes(430, "終了しますか？"))
        if (c == '\n') rows.emplace_back(); else rows.back() += c;
    const int h = int(rows.size()) * 14 + 76, top = (320 - h) / 2, y = top + h - 40;
    window(6, top, 228, h);
    for (std::size_t k = 0; k < rows.size(); ++k) put_text(rows[k], 120 - text_width(rows[k]) / 2, top + 16 + int(k) * 14, 0xFFFFFFFFu);
    put_text(options_.language ? "Yes" : sysmes(1, "はい"), 100, y, 0xFFFFFFFFu);
    put_text(options_.language ? "No" : sysmes(2, "いいえ"), 100, y + 14, 0xFFFFFFFFu);
    const int sway = (frames_ & 8) ? 0 : 2;
    if (icons_) mfx::Canvas{screen_}.blit(*icons_, 82 - sway, y + cursor_ * 14, 8, 40, 16, 16);
    else put_text(">", 86, y + cursor_ * 14, 0xFFFFFFFFu);
    present();
}
void App::draw_soft_keys() {                                               // ENHANCEMENT: the phone drew these outside its 240 x 320 canvas
    checked(SDL_SetRenderDrawColor(r_, 24, 24, 32, 255));
    const SDL_Rect strip{0, 320, 240, strip_height};
    checked(SDL_RenderFillRect(r_, &strip));
    const auto put = [&](const std::string& text, int x, bool right, Uint8 shade) {
        SDL_Texture* t = line(text);
        int w = 0, h = 0; SDL_QueryTexture(t, nullptr, nullptr, &w, &h);
        SDL_SetTextureColorMod(t, shade, shade, shade);
        const SDL_Rect dest{right ? x - w : x, 320 + (strip_height - h) / 2, w, h};
        checked(SDL_RenderCopy(r_, t, nullptr, &dest));
        SDL_SetTextureColorMod(t, 255, 255, 255);
        return w;
    };
    const std::string left = mui::soft_key_text(shown_.left, options_.language != 0), right = mui::soft_key_text(shown_.right, options_.language != 0);
    const bool gamepad = pad_ && pad_->pad;
    if (mode_ == Mode::menu && menu_ && menu_->entering_name()) {
        put(gamepad ? "X  DEL" : "Backspace  DEL", 4, false, 255);
        put(gamepad ? "Y  OK" : "End  OK", 236, true, 255);
    } else {
        if (!left.empty()) put(left, 6 + put(gamepad ? "X" : "C", 4, false, 130) + 2, false, 255);
        if (!right.empty()) put(right, 236 - put(gamepad ? "B" : "X", 236, true, 130) - 4, true, 255);
    }
}
void App::draw_title() {
    drawn_ = {};
    for (unsigned y = 0; y < 320; ++y)
        std::copy_n(title_.pixels.begin() + std::ptrdiff_t(y * title_.width), 240, screen_.pixels.begin() + std::ptrdiff_t(y * 240));
    mfx::Canvas cv{screen_};
    const std::string copyright = sysmes(37, "SQUARE ENIX All Rights Reserved.");
    const int cx = (240 - (text_width(copyright) + 12)) / 2;
    if (icons_) cv.blit(*icons_, cx, 307, 184 + ((title_text_ & 0xFFFFFF) == 0 ? 0 : 9), 24, 9, 9);
    put_text(copyright, cx + 12, 306, title_text_);
    if (!title_menu_) {
        if (title_ticks_ % 30 < 20 && mode_ != Mode::quit) {
            const std::string push = sysmes(38, "PUSH ANY KEY");
            put_text(push, 120 - text_width(push) / 2, 240, title_text_);
        }
    } else {
        const auto entries = title_entries();
        const int d = int(entries.size());
        const int top = std::min((320 - d * 14) / 2 + 64, 320 - d * 14 - 24);
        const int x = 50, y = top - 12, w = 140, h = d * 14 + 24;
        window(x, y, w, h);
        for (int i = 0; i < d; ++i) put_text(entries[std::size_t(i)], 80, top + i * 14, 0xFFFFFFFFu);
        if (icons_) cv.blit(*icons_, 62, top + cursor_ * 14, 8, 40, 16, 16);   // j.k(62, n2 + X * 14)
        else put_text(">", 66, top + cursor_ * 14, 0xFFFFFFFFu);
    }
    present();
}
void App::draw_options() {
    const char* scale_names[] = {"auto", "1x", "2x", "3x", "4x", "5x", "6x"};
    const std::string rows[] = {
        std::string(tr("画面倍率: ", "Window scale: ")) + (options_.window_scale == 0 ? tr("自動(2x)", "auto (2x)") : scale_names[options_.window_scale]),
        std::string(tr("フルスクリーン: ", "Fullscreen: ")) + (options_.fullscreen ? tr("オン", "on") : tr("オフ", "off")),
        std::string(tr("操作ヘルプ: ", "Help panel: ")) + (options_.show_help ? tr("オン", "on") : tr("オフ", "off")),
        std::string(tr("ソフトキー表示: ", "Soft key labels: ")) + (options_.soft_keys ? tr("オン", "on") : tr("オフ", "off")),
        std::string("言語 / Language: ") + (!options_.language ? "日本語" : lang::loaded() ? "English" : "English (menus only)"),
        std::string(tr("音量: ", "Volume: ")) + (mixer_ ? std::to_string(std::array<int, 4>{0, 33, 66, 100}[std::size_t(std::clamp(options_.volume, 0, 3))]) : tr("(snd.dat なし)", "(no snd.dat)")),
#ifdef CONSOLE_UPDATES
        tr("アップデート", "Updates"),
#endif
        tr("もどる", "Back"),
    };
    draw_panel(tr("オプション", "Options"), 24, 0, 12, true);
    for (int i = 0; i < int(std::size(rows)); ++i) draw_panel(std::string(i == cursor_ ? "> " : "  ") + rows[i], 24, 0, 46 + i * 26, i == cursor_);
    draw_panel(tr("左右 / Enter: 変更   Esc: もどる", "Left/Right/Enter: change   Esc: back"), 24, 0, 52 + int(std::size(rows)) * 26, false);
}
void App::draw_slots() {
    draw_panel(mode_ == Mode::story ? tr("ストーリー選択", "Story select") : mode_ == Mode::load ? tr("ロードゲーム", "Load Game") : mode_ == Mode::save ? tr("セーブ", "Save")
                                   : !tables_ || msave::sources(*tables_, home_->id()) == 1 ? tr("引き継ぐクリアデータ", "Carry over a clear save")
                                   : carried_.empty() ? tr("引き継ぐクリアデータ (光)", "Carry over: the side of light") : tr("引き継ぐクリアデータ (闇)", "Carry over: the side of darkness"), 24, 0, 8, true);
    const bool list = mode_ == Mode::story;                                // one line each
    const int shown = list ? 14 : 7, step = list ? 20 : 38;
    const int first = std::clamp(cursor_ - shown + 2, 0, std::max(0, int(rows_.size()) - shown));
    for (int i = first; i < int(rows_.size()) && i < first + shown; ++i) {
        const Row& row = rows_[std::size_t(i)];
        draw_panel((i == cursor_ ? "> " : "  ") + row.label, row.label.find('\n') == std::string::npos ? list ? 20 : 24 : 34, 0, 38 + (i - first) * step, i == cursor_ && row.usable);
    }
}
void App::draw_level() {
    const int level = tables_ ? msave::needs(*tables_, home_->id()).level : 0;
    draw_panel(tr("途中の章のクリアデータがありません。\nレベルを推奨レベルまで上げますか？", "A chapter in between was not cleared.\nRaise the party to the recommended level?"), 38, 0, 96, true);
    const std::string yes = std::string(tr("はい (レベル ", "Yes (level ")) + std::to_string(level) + ")";
    for (int i = 0; i < 2; ++i) draw_panel((i == cursor_ ? "> " : "  ") + (i == 0 ? yes : std::string(tr("いいえ", "No"))), 24, 0, 150 + i * 28, i == cursor_);
}
void App::draw_world() {
    if (!world_) return;
    if (drawn_ != std::make_pair(static_cast<const void*>(world_.get()), world_->updates())) {   // once per update: some pictures build on the last one
        world_->draw(screen_, font_);
        drawn_ = {world_.get(), world_->updates()};
    }
    present();
}
void App::draw_pause() {
    draw_world();
    const std::string rows[] = {tr("つづける", "Resume"), std::string(tr("セーブ", "Save")) + (world_->can_save() ? "" : tr(" (イベント中)", " (event running)")),
                                tr("オプション", "Options"), tr("タイトルへ戻る", "Back to title")};
    for (int i = 0; i < 4; ++i) draw_panel(std::string(i == cursor_ ? "> " : "  ") + rows[i], 24, 0, 100 + i * 28, i == cursor_);
    if (show_help_)
        draw_panel(tr("矢印: 移動  Enter/Z: 決定・調べる\nX: キャンセル  Esc: このメニュー\nF11: 全画面  F10: 終了",
                      "Arrows: move  Enter/Z: confirm, talk\nX: cancel  Esc: this menu\nF11: fullscreen  F10: quit"), 52, 0, 224, false);
}
void App::draw_menu() {                                                    // class_5.method_135
    if (!menu_) { draw_world(); return; }
    menu_->frame = int(frames_);
    menu_->draw(screen_, font_);
    drawn_ = {};
    present();
}
void App::draw_battle() {
    if (!battle_) { draw_world(); return; }
    battle_->draw(screen_, font_);
    drawn_ = {};
    present();
    if (!battle_->waiting_for_command()) return;
    // Layer 2 of the battle port ends at the first command or the first action (docs/trainman/BATTLE.md).
    std::string why = battle_->stop() == mbattle::Battle::Stop::command
        ? tr("コマンド入力はまだ移植中です。", "Command input is not ported yet.")
        : battle_->stop() == mbattle::Battle::Stop::action ? tr("行動の実行はまだ移植中です。", "Executing actions is not ported yet.")
        : battle_->phase() == 3 ? tr("勝利の処理はまだ移植中です。", "Victory is not ported yet.")
        : tr("戦闘の終わりはまだ移植中です。", "The battle's ending is not ported yet.");
    std::size_t shown = 0;
    for (const auto& code : battle_->unported()) {                        // debug codes, as the port names them
        if (shown == 3) { why += ", …"; break; }
        why += (shown++ == 0 ? std::string(tr("\n未対応: ", "\nSkipped: ")) : std::string(", ")) + code;
    }
    const unsigned h = battle_->unported().empty() ? 24 : 38;
    draw_panel(why, h, 0, 316 - 56 - int(h), true);
    draw_panel(std::string(cursor_ == 0 ? "> " : "  ") + tr("勝ったことにして続ける (デバッグ)", "Continue as if won (debug)"), 24, 0, 264, cursor_ == 0);
    draw_panel(std::string(cursor_ == 1 ? "> " : "  ") + tr("タイトルへ戻る", "Back to title"), 24, 0, 292, cursor_ == 1);
}
void App::draw_notice() {
    const auto lines = font_.wrap(notice_);
    const unsigned height = unsigned(std::min<std::size_t>(lines.size(), 12) * 14 + 10);
    draw_panel(notice_, height, 0, int((320 - height) / 2), true);
    SDL_Texture* hint = line(tr("Enter: タイトルへ", "Enter: back to title"));
    int w = 0, h = 0; SDL_QueryTexture(hint, nullptr, nullptr, &w, &h);
    SDL_SetTextureColorMod(hint, 170, 170, 170);
    SDL_Rect dest{(240 - w) / 2, int((320 + height) / 2) + 10, w, h};
    checked(SDL_RenderCopy(r_, hint, nullptr, &dest));
}
void App::render() {
    // A screen change keeps the last picture under its cover: the state is painted only in the
    // frame of the call and in the first frame of the way in (class_20.method_850, field_1027).
    const bool changing = change_.active();
    const bool paint = !changing || change_.capture() || !kept_;
    if (changing && !kept_) {
        kept_ = Texture(checked(SDL_CreateTexture(r_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, 240, 320)), SDL_DestroyTexture);
        checked(SDL_SetRenderTarget(r_, kept_.get()));
        checked(SDL_SetRenderDrawColor(r_, 0, 0, 0, 255));
        checked(SDL_RenderClear(r_));
        checked(SDL_SetRenderTarget(r_, nullptr));
    }
    if (changing && paint) checked(SDL_SetRenderTarget(r_, kept_.get()));
    checked(SDL_SetRenderDrawColor(r_, 0, 0, 0, 255));
    checked(SDL_RenderClear(r_));
    if (paint) {
        switch (mode_) {
        case Mode::logo: draw_logo(); break;
        case Mode::quit: draw_quit(); break;
        case Mode::title: draw_title(); break;
        case Mode::options: if (world_) draw_world(); draw_options(); break;
        case Mode::load: case Mode::save: case Mode::start: case Mode::story: draw_slots(); break;
        case Mode::level: draw_level(); break;
        case Mode::pause: draw_pause(); break;
        case Mode::play: draw_world(); break;
        case Mode::menu: draw_menu(); break;
        case Mode::battle: draw_battle(); break;
        case Mode::notice: draw_notice(); break;
        }
    }
    if (changing) {
        if (paint) { checked(SDL_SetRenderTarget(r_, nullptr)); checked(SDL_RenderClear(r_)); }
        checked(SDL_RenderCopy(r_, kept_.get(), nullptr, &picture));
        checked(SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_BLEND));
        for (const auto& f : change_.fills()) {                           // method_851
            checked(SDL_SetRenderDrawColor(r_, Uint8(f.argb >> 16), Uint8(f.argb >> 8), Uint8(f.argb), Uint8(f.argb >> 24)));
            const SDL_Rect rect{f.x, f.y, f.w, f.h};
            checked(SDL_RenderFillRect(r_, &rect));
        }
        checked(SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_NONE));
    }
    if (options_.soft_keys) draw_soft_keys();
    if (toast_ticks_ && !toast_.empty()) {
        SDL_Texture* t = panel(toast_, 24);
        SDL_SetTextureColorMod(t, 255, 255, 255);
        SDL_Rect dest{0, 28, 240, 24};
        checked(SDL_RenderCopy(r_, t, nullptr, &dest));
    }
}

void App::handle(const SDL_Event& event) {
    if (event.type == SDL_QUIT) running_ = false;
    if (event.type == SDL_WINDOWEVENT) {
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) focused_ = false;
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
            focused_ = true;
            if (mode_ == Mode::story) { const int at = cursor_; open_stories(); cursor_ = std::min(at, int(rows_.size()) - 1); }   // back from the rebuilder
        }
    }
    if (event.type != SDL_KEYDOWN) {
        const auto mapped = pad_ ? pad_->key(event) : SDLK_UNKNOWN;
        if (mapped != SDLK_UNKNOWN) {
            SDL_Event press{};
            press.type = SDL_KEYDOWN;
            press.key.keysym.sym = mapped == SDLK_ESCAPE && mode_ == Mode::battle ? SDLK_p : mapped;
            handle(press);
        }
        return;
    }
    const auto key = event.key.keysym.sym;
#ifdef CONSOLE_UPDATES
    if (updates_.visible()) {
        if (!event.key.repeat) updates_.input(key == SDLK_LEFT ? -1 : key == SDLK_RIGHT ? 1 : 0,
            key == SDLK_RETURN || key == SDLK_z || key == SDLK_SPACE,
            key == SDLK_ESCAPE || key == SDLK_x || key == SDLK_BACKSPACE);
        pressed_ = 0;
        return;
    }
#endif
    const bool direction_key = key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT ||
                               key == SDLK_w || key == SDLK_a || key == SDLK_s || key == SDLK_d;
    // Key repeat scrolls menus and option values; in play the held-key poll drives walking.
    if (event.key.repeat && !(direction_key && mode_ != Mode::play && mode_ != Mode::menu)) return;
    if (mode_ == Mode::menu && menu_ && menu_->entering_name()) {
        if (key == SDLK_END || (key == SDLK_RETURN && (event.key.keysym.mod & KMOD_SHIFT))) {
            press(Key::back); // the phone's right soft key is OK here
            return;
        }
        if (key == SDLK_BACKSPACE) { pressed_ |= mfield::keys::soft1; return; }
    }
    if (key == SDLK_F10) { running_ = false; return; }
    if (key == SDLK_F11) {
        options_.fullscreen = !(SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN_DESKTOP);
        apply_window(); persist_options();
        return;
    }
    if (mode_ == Mode::play && (key == SDLK_ESCAPE || key == SDLK_TAB)) { mode_ = Mode::pause; cursor_ = 0; after_slots_ = Mode::pause; return; }
    switch (key) {
    case SDLK_UP: case SDLK_w: press(Key::up); break;
    case SDLK_DOWN: case SDLK_s: press(Key::down); break;
    case SDLK_LEFT: case SDLK_a: press(Key::left); break;
    case SDLK_RIGHT: case SDLK_d: press(Key::right); break;
    case SDLK_RETURN: case SDLK_z: case SDLK_SPACE: press(Key::confirm); break;
    case SDLK_ESCAPE: case SDLK_BACKSPACE: case SDLK_x: press(Key::back); break;
    case SDLK_c:                                                           // the left soft key
        if (mode_ == Mode::play || mode_ == Mode::menu || mode_ == Mode::battle) pressed_ |= mfield::keys::soft1;
        else if (mode_ == Mode::title && !change_.active()) cycle_volume();
        break;
    case SDLK_q: if (mode_ == Mode::menu || mode_ == Mode::battle) pressed_ |= 1u << 1; break;   // the phone's 1: previous member / page
    case SDLK_e: if (mode_ == Mode::menu || mode_ == Mode::battle) pressed_ |= 1u << 3; break;   // the phone's 3: next member / page
    case SDLK_p: case SDLK_0: if (mode_ == Mode::battle) pressed_ |= 1u; break;                  // the phone's 0: the battle's pause
    default: break;
    }
}

void App::write_report() const {
    if (cfg_.report.empty()) return;
    std::ofstream out(cfg_.report);
    static const char* names[] = {"logo", "quit", "title", "options", "load", "save", "pause", "play", "menu", "battle", "notice", "start", "level"};
    out << "{\n  \"mode\": \"" << names[int(mode_)] << "\", \"cursor\": " << cursor_ << ", \"play_ticks\": " << play_ticks_
        << ",\n  \"map\": " << (world_ ? world_->map_id() : -1)
        << ", \"x\": " << (world_ ? world_->player().w[3] : -1) << ", \"y\": " << (world_ ? world_->player().w[4] : -1)
        << ", \"view3d\": " << (world_ && world_->view3d() ? "true" : "false")
        << ", \"can_save\": " << (world_ && world_->can_save() ? "true" : "false")
        << ", \"error\": \"" << last_error_ << "\""
        << ",\n  \"slots\": [";
    for (int i = 0; i < save::slot_count; ++i) {
        bool damaged = false;
        const auto game = save::read_slot(saves_, i, &damaged);
        out << (i ? "," : "") << (game ? "\"ok\"" : damaged ? "\"damaged\"" : "\"empty\"");
    }
    out << "], \"options\": {\"scale\": " << options_.window_scale << ", \"fullscreen\": " << (options_.fullscreen ? "true" : "false")
        << ", \"help\": " << (options_.show_help ? "true" : "false") << ", \"language\": " << options_.language << "}"
        << ",\n  \"mobile_behavior_verified\": false, \"audio\": " << (mixer_ ? "true" : "false") << ", \"bgm\": " << sound_.current_bgm_ << ", \"battles\": false\n}\n";
}

int App::run() {
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    checked(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
    struct QuitSDL { ~QuitSDL() { SDL_Quit(); } } quit;
    Pad pad;
    if (!cfg_.smoke && SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0) {
        pad.connect();
        pad_ = &pad;
    }
    if (mixer_ && !cfg_.smoke && SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {   // no device: the sound state still runs
        SDL_AudioSpec want{}, have{};
        want.freq = msynth::sample_rate; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
        audio_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
        if (audio_) SDL_PauseAudioDevice(audio_, 0);
    }
    struct CloseAudio { SDL_AudioDeviceID& d; ~CloseAudio() { if (d) SDL_CloseAudioDevice(d); } } close_audio{audio_};
#ifdef TRAINMAN_DEVICE
    SDL_DisplayMode display{};
    checked(SDL_GetDesktopDisplayMode(0, &display));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(checked(SDL_CreateWindow(
        "FFTrainman", 0, 0, display.w, display.h, SDL_WINDOW_FULLSCREEN)), SDL_DestroyWindow);
    window_ = window.get();
#else
    const int scale = options_.window_scale == 0 ? 2 : options_.window_scale;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(checked(SDL_CreateWindow(
        (std::string("FFTrainman v") + trainman::version).c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        scale * 240, scale * height(), SDL_WINDOW_RESIZABLE | (cfg_.smoke ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN))), SDL_DestroyWindow);
    window_ = window.get();
    SDL_SetWindowMinimumSize(window_, 240, height());
#endif
    SDL_StopTextInput();
    SDL_Renderer* raw = SDL_CreateRenderer(window_, -1, cfg_.smoke ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!raw) raw = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(checked(raw), SDL_DestroyRenderer);
    r_ = raw;
    checked(SDL_RenderSetLogicalSize(r_, 240, height()));
#ifndef TRAINMAN_DEVICE
    checked(SDL_RenderSetIntegerScale(r_, SDL_TRUE));
#endif
    show_help_ = options_.show_help;
    if (options_.fullscreen && !cfg_.smoke) apply_window();
    load_title();
    if (!cfg_.smoke && logos_[0] && logos_[1]) go_logo();                 // the replays start at the title
    else sound_.request_bgm(1);                                           // j.method_854 case 0: the title music

    if (cfg_.smoke) {
        // Replay: U D L R I B press a key (in play, a direction is held for one 7-update step),
        // M opens the pause menu, O = the logos before the title, K = play the battle (confirm every 4 ticks) to its end, taking the
        // debug continue if it stops on something unported, W = 15 updates, . = 1.
        for (const char c : cfg_.replay) {
            if (c == '.') { tick(); continue; }
            if (c == 'W') { for (int i = 0; i < 15; ++i) tick(); continue; }
            if (c == 'I') { press(Key::confirm); continue; }
            if (c == 'B') { press(Key::back); continue; }
            if (c == 'M') { if (mode_ == Mode::play) { mode_ = Mode::pause; cursor_ = 0; after_slots_ = Mode::pause; } continue; }
            if (c == 'O') { go_logo(); continue; }
            if (c == 'K') {                                               // play the battle: confirm every 4 ticks (Fight, messages), then any debug continue
                for (int i = 0; i < 4000 && mode_ == Mode::battle && battle_ && !battle_->waiting_for_command(); ++i) {
                    if (i % 4 == 0) pressed_ |= mfield::keys::confirm;
                    tick();
                }
                if (mode_ == Mode::battle) { cursor_ = 0; press(Key::confirm); }
                continue;
            }
            const Key key = c == 'U' ? Key::up : c == 'D' ? Key::down : c == 'L' ? Key::left : Key::right;
            if (mode_ == Mode::play) {
                static const std::uint32_t masks[4] = {mfield::keys::up, mfield::keys::down, mfield::keys::left, mfield::keys::right};
                for (int i = 0; i < 8 && mode_ == Mode::play; ++i) {
                    mfield::Input in; in.held = masks[int(key)];
                    if (!world_->update(in)) { show_notice(world_->error()); break; }
                    ++play_ticks_;
                }
            } else press(key);
        }
        render();
        if (!cfg_.capture.empty()) {
            int w, h; checked(SDL_GetRendererOutputSize(r_, &w, &h));
            std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> image(
                checked(SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888)), SDL_FreeSurface);
            checked(SDL_RenderReadPixels(r_, nullptr, SDL_PIXELFORMAT_ARGB8888, image->pixels, image->pitch));
            checked(SDL_SaveBMP(image.get(), cfg_.capture.u8string().c_str()));
        }
        SDL_RenderPresent(r_);
    } else {
        double previous = double(SDL_GetPerformanceCounter()) / double(SDL_GetPerformanceFrequency());
        double accumulated = 0;
#ifdef CONSOLE_UPDATES
        updates_.start(device_root(), console_update::device("FFTrainman"), trainman::version);
#endif
        while (running_) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) handle(event);
#ifdef CONSOLE_UPDATES
            updates_.poll(mode_ == Mode::title && focused_);
            if (updates_.visible()) {
                checked(SDL_SetRenderDrawColor(r_, 0, 0, 0, 255));
                checked(SDL_RenderClear(r_));
                draw_panel(updates_.heading(), 32, 0, 92, true);
                draw_panel(updates_.detail(), 32, 0, 124, false);
                draw_panel(updates_.hint(), 32, 0, 156, false);
                SDL_RenderPresent(r_);
                SDL_Delay(16);
                previous = double(SDL_GetPerformanceCounter()) / double(SDL_GetPerformanceFrequency());
                continue;
            }
#endif
            const double now = double(SDL_GetPerformanceCounter()) / double(SDL_GetPerformanceFrequency());
            accumulated += std::min(now - previous, 0.2); previous = now;
            while (accumulated >= 1.0 / 15.0) {
                if (focused_) tick();
                accumulated -= 1.0 / 15.0;
            }
            render();
            SDL_RenderPresent(r_);
            SDL_Delay(1);
        }
    }
    write_report();
    return 0;
}
} // namespace

#if defined(__PS3__) || defined(__PS4__)
static int run_player(int argc, char** argv);
int main(int argc, char** argv) { return seraph::runGameThread(run_player, argc, argv); }
static int run_player(int argc, char** argv) {
#else
int main(int argc, char** argv) {
#endif
#ifdef __3DS__
    osSetSpeedupEnable(true);
#endif
    try {
        const Config config = parse_args(argc, argv);
        App app(config);
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "FFTrainman: " << error.what() << '\n';
#ifdef TRAINMAN_DEVICE
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "FFTrainman", error.what(), nullptr);
#endif
        return 1;
    }
}
