// FFTrainman game shell: title screen, New Game, Load Game, Options and play, in one window.
// See docs/trainman/TITLE_AND_SAVES.md and docs/trainman/MOBILE_FIELD_RUNTIME.md.
//
// Evidence: the title flow, menus, name entry and saves are FFTrainman's own design
// (ENHANCEMENT). Play runs the native port of the Mobile field (trainman::mfield): the
// chapter's real scripts, charas, messages, 2D and 3D views. Battles are not implemented; the
// shell says so and offers a labelled debug continue. Nothing here is M-VERIFIED.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "trainman/mobile_field.hpp"
#include "trainman/native_scene.hpp"
#include "trainman/save.hpp"
#include <algorithm>
#include <cstdio>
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
    std::filesystem::path scratchpad, jar, font, saves, capture, report, references;
    std::string replay;
    int map = 500;                 // the prototype map offered on the title screen
    bool smoke = false;
};
Config parse_args(int argc, char** argv) {
    Config c;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--smoke") { c.smoke = true; continue; }
        if (arg != "--sp" && arg != "--jar" && arg != "--font" && arg != "--saves" && arg != "--map" &&
            arg != "--capture" && arg != "--report" && arg != "--replay" && arg != "--field-references")
            throw std::runtime_error("unknown option: " + arg);
        if (++i == argc) throw std::runtime_error("missing option value");
        if (arg == "--sp") c.scratchpad = std::filesystem::u8path(argv[i]);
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
    if (c.scratchpad.empty())
        throw std::runtime_error("usage: fftrainman_game --sp Chapter1.sp [--field-references DIR] [--jar game.jar] [--font font.ttf] [--saves DIR] [--map ID] "
                                 "[--smoke --replay UDLRIBMWK. --capture image.bmp --report session.json]");
    if (c.replay.size() > 8192 || c.replay.find_first_not_of("UDLRIBMWK.") != std::string::npos || (!c.smoke && !c.replay.empty()))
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


enum class Mode { title, options, load, save, pause, play, name, battle, notice };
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

class App {
public:
    explicit App(const Config& config)
        : cfg_(config),
          font_(doja::read_local_file(config.font.empty() ? default_font() : config.font, 8 * 1024 * 1024)) {
        const auto sp_bytes = doja::read_local_file(cfg_.scratchpad, 800064);
        chapter_crc_ = doja::crc32(sp_bytes);
        chapter_ = std::make_unique<doja::assets::Chapter>(doja::read_scratchpad(sp_bytes));
        saves_ = cfg_.saves.empty() ? base_path() / "saves" : cfg_.saves;
        options_ = save::read_options(saves_);
        names_ = doja::assets::field_names(*chapter_);
        members_ = doja::assets::chara_set_members(chapter_->require("chara_set.dat"));
        if (!cfg_.jar.empty())
            for (const auto& m : doja::read_zip(doja::read_local_file(cfg_.jar, 8 << 20)))
                if (m.name == "sysmes.dat" && m.valid) system_ = doja::assets::system_messages(m.data);
    }
    int run();
private:
    const Config& cfg_;
    field::PanelFont font_;
    std::uint32_t chapter_crc_ = 0;
    std::unique_ptr<doja::assets::Chapter> chapter_;
    std::filesystem::path saves_;
    save::Options options_;
    std::vector<std::pair<std::string, std::string>> names_;
    std::vector<doja::assets::Member> members_;
    std::vector<std::string> system_;

    SDL_Window* window_ = nullptr;
    SDL_Renderer* r_ = nullptr;
    std::map<std::string, Texture> panels_, lines_;
    Texture logo_{nullptr, SDL_DestroyTexture};
    unsigned logo_w_ = 0, logo_h_ = 0;
    Texture frame_{nullptr, SDL_DestroyTexture};
    Image screen_{240, 320, 0xFF000000u};

    Mode mode_ = Mode::title;
    Mode after_slots_ = Mode::title;               // where the slot picker came from
    int cursor_ = 0;
    bool running_ = true, focused_ = true, show_help_ = true;
    std::string notice_, toast_, name_;
    unsigned toast_ticks_ = 0;
    std::vector<std::optional<save::Game>> slot_cache_;
    std::vector<bool> slot_damaged_;

    std::unique_ptr<mfield::Field> world_;
    std::uint32_t pressed_ = 0;                    // DoJa keys pressed since the last update
    unsigned play_ticks_ = 0;
    std::string last_error_;

    const char* tr(const char* ja, const char* en) const { return options_.language ? en : ja; }
    SDL_Texture* panel(const std::string& text, unsigned height);
    SDL_Texture* line(const std::string& text);
    void draw_panel(const std::string& text, unsigned height, int x, int y, bool selected);
    void load_logo();
    void apply_window();
    void persist_options();
    void refresh_slots();
    std::string slot_label(int slot) const;

    void go_title() { mode_ = Mode::title; after_slots_ = Mode::title; cursor_ = 0; world_.reset(); SDL_StopTextInput(); }
    void show_notice(const std::string& text) { notice_ = text; mode_ = Mode::notice; }
    std::unique_ptr<mfield::Field> make_world();
    void new_game();
    void load_slot(int slot);
    void write_slot(int slot);
    void start_prototype();

    void press(Key);
    void press_title(Key);
    void press_options(Key);
    void press_slots(Key);
    void press_pause(Key);
    void press_name(Key);
    void press_battle(Key);
    std::uint32_t held_keys() const;
    void tick();
    void render();
    void draw_title();
    void draw_options();
    void draw_slots();
    void draw_pause();
    void draw_world();
    void draw_name();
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
void App::load_logo() {
    // The title picture is img_etc.dat entry 1. Chapter 1 does not carry it, so sibling
    // scratchpads in the same folder are tried (pixel-identical in Chapters 3, 5 and Gladiator Hall).
    std::vector<std::filesystem::path> candidates{cfg_.scratchpad};
    try {
        for (const auto& entry : std::filesystem::directory_iterator(cfg_.scratchpad.parent_path()))
            if (entry.path().extension() == ".sp" && entry.path() != cfg_.scratchpad) candidates.push_back(entry.path());
    } catch (const std::exception&) {}
    std::sort(candidates.begin() + 1, candidates.end());
    for (const auto& path : candidates) {
        try {
            std::unique_ptr<doja::assets::Chapter> other;
            const doja::assets::Chapter* chapter = chapter_.get();
            if (path != cfg_.scratchpad) {
                other = std::make_unique<doja::assets::Chapter>(doja::read_scratchpad(doja::read_local_file(path, 800064)));
                chapter = other.get();
            }
            const auto* pack = chapter->find("img_etc.dat");
            if (!pack || doja::assets::pack_entry_count(*pack) < 2 ||
                doja::assets::pack_picture_kind(*pack, 1) != doja::assets::PictureKind::ic) continue;
            const auto image = doja::assets::pack_entry_image(*pack, 1, 0);
            if (!image || image->width == 0 || image->width > 240 || image->height > 200) continue;
            logo_ = texture(r_, *image);
            logo_w_ = image->width; logo_h_ = image->height;
            return;
        } catch (const std::exception&) {}
    }
}
void App::apply_window() {
    const int scale = options_.window_scale == 0 ? 2 : options_.window_scale;
    const bool full = (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    if (options_.fullscreen != full) checked(SDL_SetWindowFullscreen(window_, options_.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    if (!options_.fullscreen) SDL_SetWindowSize(window_, scale * 240, scale * 320);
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
    std::string text = head + local_time(game->saved_at) + "\n" + detail;
    if (game->chapter_crc != chapter_crc_) text += options_.language ? "  [other chapter]" : "  [別チャプター]";
    return text;
}

std::unique_ptr<mfield::Field> App::make_world() {
    auto w = std::make_unique<mfield::Field>(*chapter_, [this](int bank, int id) {
        mfield::Text t;
        if (bank == 0 && id >= 0 && std::size_t(id) < names_.size()) { t.text = names_[std::size_t(id)].first; t.speaker = names_[std::size_t(id)].second; }
        else if (bank == 1 && id >= 0 && std::size_t(id) < system_.size()) t.text = system_[std::size_t(id)];
        return t;
    }, std::uint64_t(std::time(nullptr)));
    for (std::size_t k = 0; k < members_.size() && k < 20; ++k)
        w->party.members[k] = {members_[k].sheet, members_[k].palette, members_[k].record, 0, 0, 0, members_[k].name, 0};
    return w;
}
void App::new_game() {
    // Chapter start map: boot section 0 detail field_943, which is 0 in all six dumps; the
    // header entry places the player (layer -1).
    try {
        world_ = make_world();
        world_->request_map(0, -1, 0, 0, 0);
        play_ticks_ = 0;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        world_.reset();
        show_notice(std::string(tr("ニューゲームを開始できません: ", "Cannot start a new game: ")) + e.what());
    }
}
void App::start_prototype() {
    try {
        world_ = make_world();
        world_->party.slots[0][0] = prototype_member;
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
    if (game->chapter_crc != chapter_crc_) {
        show_notice(tr("このセーブは別のチャプターのものです。", "This save belongs to a different chapter."));
        return;
    }
    try {
        world_ = make_world();
        world_->state = game->events;
        world_->gil = game->gil;
        world_->party.side = game->side;
        world_->party.slots = game->slots;
        for (std::size_t k = 0; k < 20; ++k) {
            world_->party.members[k].condition = game->members[k].condition;
            world_->party.members[k].row = game->members[k].row;
            world_->party.members[k].name = game->members[k].name;
        }
        world_->dungeon() = game->dungeon;
        world_->request_map(game->map, game->layer, game->x, game->y, game->facing, 2);   // the continue load (method_189 mode 2)
        play_ticks_ = game->ticks;
        mode_ = Mode::play;
    } catch (const std::exception& e) {
        show_notice(std::string(tr("ロードできません: ", "Cannot load: ")) + e.what());
    }
}
void App::write_slot(int slot) {
    save::Game game;
    const auto& p = world_->player().w;
    game.chapter_crc = chapter_crc_;
    game.map = world_->map_id(); game.layer = p[2]; game.x = p[3]; game.y = p[4]; game.facing = p[23] & 3;
    game.ticks = play_ticks_;
    game.saved_at = std::uint64_t(std::time(nullptr));
    game.events = world_->state;
    game.gil = world_->gil;
    game.side = world_->party.side;
    game.slots = world_->party.slots;
    for (std::size_t k = 0; k < 20; ++k)
        game.members[k] = {world_->party.members[k].condition, world_->party.members[k].row, world_->party.members[k].name};
    game.dungeon = world_->dungeon();
    std::string error;
    if (save::write_slot(saves_, slot, game, &error)) toast_ = tr("セーブしました", "Game saved");
    else toast_ = std::string(tr("セーブできません: ", "Cannot save: ")) + error;
    toast_ticks_ = 45;
    mode_ = Mode::play;
}

// ------------------------------------------------------------------------------ input
void App::press_title(Key key) {
    constexpr int count = 4;
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::confirm) {
        switch (cursor_) {
        case 0: new_game(); break;
        case 1: refresh_slots(); after_slots_ = Mode::title; mode_ = Mode::load; cursor_ = 0; break;
        case 2: after_slots_ = Mode::title; mode_ = Mode::options; cursor_ = 0; break;
        default: start_prototype(); break;
        }
    }
}
void App::press_options(Key key) {
    constexpr int count = 5;
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::back || (key == Key::confirm && cursor_ == 4)) { mode_ = after_slots_ == Mode::pause ? Mode::pause : Mode::title; cursor_ = 0; }
    else if (key == Key::left || key == Key::right || key == Key::confirm) {
        const int step = key == Key::left ? -1 : 1;
        switch (cursor_) {
        case 0: options_.window_scale = (options_.window_scale + 7 + step) % 7; break;     // auto, 1x..6x
        case 1: options_.fullscreen = !options_.fullscreen; break;
        case 2: options_.show_help = !options_.show_help; break;
        case 3: options_.language = options_.language ? 0 : 1; break;
        default: break;
        }
        apply_window();
        persist_options();
    }
}
void App::press_slots(Key key) {
    const int count = save::slot_count + 1;                    // slots + Back
    if (key == Key::up) cursor_ = (cursor_ + count - 1) % count;
    else if (key == Key::down) cursor_ = (cursor_ + 1) % count;
    else if (key == Key::back || (key == Key::confirm && cursor_ == save::slot_count)) {
        mode_ = after_slots_; cursor_ = 1;
    } else if (key == Key::confirm) {
        if (mode_ == Mode::load) load_slot(cursor_);
        else write_slot(cursor_);
    }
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
            refresh_slots(); after_slots_ = Mode::pause; mode_ = Mode::save; cursor_ = 0; break;
        case 2: after_slots_ = Mode::pause; mode_ = Mode::options; cursor_ = 0; break;
        default: go_title(); break;
        }
    }
}
void App::press_name(Key key) {
    if (key != Key::confirm) return;
    SDL_StopTextInput();
    world_->finish_name(name_.empty() ? world_->ui_request()->initial : name_);
    mode_ = Mode::play;
}
void App::press_battle(Key key) {
    if (key == Key::up || key == Key::down) cursor_ ^= 1;
    else if (key == Key::confirm) {
        if (cursor_ == 0) { world_->skip_battle(); mode_ = Mode::play; }
        else go_title();
    }
}
void App::press(Key key) {
    switch (mode_) {
    case Mode::title: press_title(key); break;
    case Mode::options: press_options(key); break;
    case Mode::load: case Mode::save: press_slots(key); break;
    case Mode::pause: press_pause(key); break;
    case Mode::name: press_name(key); break;
    case Mode::battle: press_battle(key); break;
    case Mode::play: {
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
    if (k[SDL_SCANCODE_X] || k[SDL_SCANCODE_BACKSPACE]) held |= mfield::keys::soft2;
    return held;
}
void App::tick() {
    if (toast_ticks_) --toast_ticks_;
    if (mode_ != Mode::play || !world_) return;
    mfield::Input in;
    in.pressed = pressed_;
    in.held = (cfg_.smoke ? 0u : held_keys()) | pressed_;
    pressed_ = 0;
    if (!world_->update(in)) {
        last_error_ = world_->error();
        show_notice(std::string(tr("このイベントはまだ実行できません: ", "This event cannot run yet: ")) + world_->error() +
                    tr("\n(マップ ", "\n(map ") + std::to_string(world_->map_id()) + ")");
        return;
    }
    ++play_ticks_;
    if (const auto& ui = world_->ui_request()) {
        if (ui->kind == 1) { name_.clear(); mode_ = Mode::name; if (!cfg_.smoke) SDL_StartTextInput(); }
        else if (ui->kind == 2) { cursor_ = 0; mode_ = Mode::battle; }
    }
}

// ---------------------------------------------------------------------------- drawing
void App::draw_title() {
    if (logo_) {
        SDL_Rect dest{(240 - int(logo_w_)) / 2, 16, int(logo_w_), int(logo_h_)};
        checked(SDL_RenderCopy(r_, logo_.get(), nullptr, &dest));
    } else {
        SDL_Texture* t = line("FINAL FANTASY LEGENDS");
        int w = 0, h = 0; SDL_QueryTexture(t, nullptr, nullptr, &w, &h);
        SDL_Rect dest{(240 - w) / 2, 80, w, h};
        checked(SDL_RenderCopy(r_, t, nullptr, &dest));
    }
    const std::string items[] = {
        std::string(cursor_ == 0 ? "> " : "  ") + tr("ニューゲーム", "New Game"),
        std::string(cursor_ == 1 ? "> " : "  ") + tr("ロードゲーム", "Load Game"),
        std::string(cursor_ == 2 ? "> " : "  ") + tr("オプション", "Options"),
        std::string(cursor_ == 3 ? "> " : "  ") + tr("プロトタイプマップ", "Prototype Map"),
    };
    for (int i = 0; i < 4; ++i) draw_panel(items[i], 24, 0, 192 + i * 28, i == cursor_);
    SDL_Texture* version = line(std::string("FFTrainman v") + trainman::version);
    int w = 0, h = 0; SDL_QueryTexture(version, nullptr, nullptr, &w, &h);
    SDL_SetTextureColorMod(version, 150, 150, 150);
    SDL_Rect dest{(240 - w) / 2, 304, w, h};
    checked(SDL_RenderCopy(r_, version, nullptr, &dest));
}
void App::draw_options() {
    const char* scale_names[] = {"auto", "1x", "2x", "3x", "4x", "5x", "6x"};
    const std::string rows[] = {
        std::string(tr("画面倍率: ", "Window scale: ")) + (options_.window_scale == 0 ? tr("自動(2x)", "auto (2x)") : scale_names[options_.window_scale]),
        std::string(tr("フルスクリーン: ", "Fullscreen: ")) + (options_.fullscreen ? tr("オン", "on") : tr("オフ", "off")),
        std::string(tr("操作ヘルプ: ", "Help panel: ")) + (options_.show_help ? tr("オン", "on") : tr("オフ", "off")),
        std::string("言語 / Language: ") + (options_.language ? "English" : "日本語"),
        tr("もどる", "Back"),
    };
    draw_panel(tr("オプション", "Options"), 24, 0, 12, true);
    for (int i = 0; i < 5; ++i) draw_panel(std::string(i == cursor_ ? "> " : "  ") + rows[i], 24, 0, 56 + i * 28, i == cursor_);
    draw_panel(tr("左右 / Enter: 変更   Esc: もどる", "Left/Right/Enter: change   Esc: back"), 24, 0, 208, false);
}
void App::draw_slots() {
    draw_panel(mode_ == Mode::load ? tr("ロードゲーム", "Load Game") : tr("セーブ", "Save"), 24, 0, 12, true);
    for (int i = 0; i < save::slot_count; ++i) {
        const bool usable = mode_ == Mode::save || (slot_cache_[std::size_t(i)] && slot_cache_[std::size_t(i)]->chapter_crc == chapter_crc_);
        draw_panel((i == cursor_ ? "> " : "  ") + slot_label(i), 34, 0, 52 + i * 40, i == cursor_ && usable);
    }
    draw_panel(std::string(cursor_ == save::slot_count ? "> " : "  ") + tr("もどる", "Back"), 24, 0, 52 + 3 * 40, cursor_ == save::slot_count);
}
void App::draw_world() {
    if (!world_) return;
    world_->draw(screen_, font_);
    if (!frame_) frame_ = Texture(checked(SDL_CreateTexture(r_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 240, 320)), SDL_DestroyTexture);
    checked(SDL_UpdateTexture(frame_.get(), nullptr, screen_.pixels.data(), 240 * 4));
    checked(SDL_RenderCopy(r_, frame_.get(), nullptr, nullptr));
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
void App::draw_name() {                                                    // ENHANCEMENT: the class_5 naming screen is not ported
    draw_world();
    const auto& ui = world_->ui_request();
    const std::string title = ui ? ui->title : std::string();
    const std::string prompt = title.empty() ? tr("なまえを入力", "Enter a name") : title;
    const unsigned height = unsigned(std::min<std::size_t>(font_.wrap(prompt).size(), 6) * 14 + 10);
    draw_panel(prompt, height, 0, 40, true);
    const int y = 40 + int(height) + 6;
    draw_panel((name_.empty() ? (ui ? ui->initial : std::string()) : name_) + "_", 24, 0, y, true);
    draw_panel(tr("文字を入力  Backspace: けす\nEnter: 決定 (空ならそのまま)", "Type a name  Backspace: delete\nEnter: accept (empty keeps the default)"), 38, 0, y + 30, false);
}
void App::draw_battle() {
    draw_world();
    const auto& a = world_->ui_request()->args;
    char detail[96];
    std::snprintf(detail, sizeof detail, "%d %d %d %d %d %d %d", a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    draw_panel(std::string(tr("戦闘が始まります。モバイル版の戦闘はまだ実装されていません。\n戦闘データ: ",
                              "A battle starts here. The Mobile battle system is not implemented yet.\nBattle data: ")) + detail, 66, 0, 70, true);
    draw_panel(std::string(cursor_ == 0 ? "> " : "  ") + tr("勝ったことにして続ける (デバッグ)", "Continue as if won (debug)"), 24, 0, 146, cursor_ == 0);
    draw_panel(std::string(cursor_ == 1 ? "> " : "  ") + tr("タイトルへ戻る", "Back to title"), 24, 0, 174, cursor_ == 1);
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
    checked(SDL_SetRenderDrawColor(r_, 0, 0, 0, 255));
    checked(SDL_RenderClear(r_));
    switch (mode_) {
    case Mode::title: draw_title(); break;
    case Mode::options: if (world_) draw_world(); draw_options(); break;
    case Mode::load: case Mode::save: draw_slots(); break;
    case Mode::pause: draw_pause(); break;
    case Mode::play: draw_world(); break;
    case Mode::name: draw_name(); break;
    case Mode::battle: draw_battle(); break;
    case Mode::notice: draw_notice(); break;
    }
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
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) focused_ = true;
    }
    if (event.type == SDL_TEXTINPUT && mode_ == Mode::name) {
        int count = 0;
        for (unsigned char ch : name_) if ((ch & 0xC0) != 0x80) ++count;
        const std::string add = event.text.text;
        if (count < 8 && add.find_first_of("\r\n\t") == std::string::npos) name_ += add;
        return;
    }
    if (event.type != SDL_KEYDOWN) return;
    const auto key = event.key.keysym.sym;
    if (mode_ == Mode::name) {
        if (key == SDLK_BACKSPACE) {
            while (!name_.empty() && (static_cast<unsigned char>(name_.back()) & 0xC0) == 0x80) name_.pop_back();
            if (!name_.empty()) name_.pop_back();
        } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) press(Key::confirm);
        return;
    }
    const bool direction_key = key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT ||
                               key == SDLK_w || key == SDLK_a || key == SDLK_s || key == SDLK_d;
    // Key repeat scrolls menus and option values; in play the held-key poll drives walking.
    if (event.key.repeat && !(direction_key && mode_ != Mode::play)) return;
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
    default: break;
    }
}

void App::write_report() const {
    if (cfg_.report.empty()) return;
    std::ofstream out(cfg_.report);
    static const char* names[] = {"title", "options", "load", "save", "pause", "play", "name", "battle", "notice"};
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
        << ",\n  \"mobile_behavior_verified\": false, \"audio\": false, \"battles\": false\n}\n";
}

int App::run() {
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    checked(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
    struct QuitSDL { ~QuitSDL() { SDL_Quit(); } } quit;
    const int scale = options_.window_scale == 0 ? 2 : options_.window_scale;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(checked(SDL_CreateWindow(
        (std::string("FFTrainman v") + trainman::version).c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        scale * 240, scale * 320, SDL_WINDOW_RESIZABLE | (cfg_.smoke ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN))), SDL_DestroyWindow);
    window_ = window.get();
    SDL_SetWindowMinimumSize(window_, 240, 320);
    SDL_StopTextInput();
    SDL_Renderer* raw = SDL_CreateRenderer(window_, -1, cfg_.smoke ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!raw) raw = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(checked(raw), SDL_DestroyRenderer);
    r_ = raw;
    checked(SDL_RenderSetLogicalSize(r_, 240, 320));
    checked(SDL_RenderSetIntegerScale(r_, SDL_TRUE));
    show_help_ = options_.show_help;
    if (options_.fullscreen && !cfg_.smoke) apply_window();
    load_logo();

    if (cfg_.smoke) {
        // Replay: U D L R I B press a key (in play, a direction is held for one 7-update step),
        // M opens the pause menu, K = the battle notice's debug continue, W = 15 updates, . = 1.
        for (const char c : cfg_.replay) {
            if (c == '.') { tick(); continue; }
            if (c == 'W') { for (int i = 0; i < 15; ++i) tick(); continue; }
            if (c == 'I') { press(Key::confirm); continue; }
            if (c == 'B') { press(Key::back); continue; }
            if (c == 'M') { if (mode_ == Mode::play) { mode_ = Mode::pause; cursor_ = 0; after_slots_ = Mode::pause; } continue; }
            if (c == 'K') { if (mode_ == Mode::battle) { cursor_ = 0; press(Key::confirm); } continue; }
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
        while (running_) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) handle(event);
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

int main(int argc, char** argv) {
    try {
        const Config config = parse_args(argc, argv);
        App app(config);
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "FFTrainman: " << error.what() << '\n';
        return 1;
    }
}
