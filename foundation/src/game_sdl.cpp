// FFTrainman game shell: title screen, New Game (real Chapter start script), Load Game,
// Options and the field prototype, in one window. See docs/trainman/TITLE_AND_SAVES.md.
//
// Evidence: the title flow and menus are FFTrainman's own design (ENHANCEMENT). The New Game
// path runs the chapter's real map-0 and common-event scripts through trainman::story (data
// and control flow compared with FFOracle, tools/trainman/verify_story.py); presentation
// timing is MEDIUM. Nothing here is M-VERIFIED.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "trainman/field.hpp"
#include "trainman/native_scene.hpp"
#include "trainman/save.hpp"
#include "trainman/story.hpp"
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
using field::Direction;
using field::EventStatus;
using field::Scene;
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
                                 "[--smoke --replay UDLRIBMW. --capture image.bmp --report session.json]");
    if (c.replay.size() > 8192 || c.replay.find_first_not_of("UDLRIBMW.") != std::string::npos || (!c.smoke && !c.replay.empty()))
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

enum class Mode { title, options, load, save, pause, story, field, notice };
enum class Key { up, down, left, right, confirm, back };

// ---------------------------------------------------------------------------------------
// The field: the prototype's scene, walker, object events and message panels.
struct Field {
    Scene scene;
    field::Walker walker;
    field::EventRunner events;
    int map = 0;
    Texture lower, upper, avatar, name, help, info, nothing;
    std::vector<Texture> objects;
    std::vector<std::vector<Texture>> messages;
    unsigned panel = 0, message_page = 0, inspections = 0;
    int message_index = -1;
    std::uint32_t ticks = 0;

    Field(SDL_Renderer* r, Scene s, int map_id)
        : scene(std::move(s)), walker(scene), map(map_id),
          lower(texture(r, scene.lower, false)), upper(texture(r, scene.upper)), avatar(texture(r, scene.avatar)),
          name(texture(r, scene.name)), help(texture(r, scene.help)), info(texture(r, scene.info)),
          nothing(texture(r, scene.nothing)) {
        for (const auto& object : scene.objects) objects.push_back(texture(r, object.image));
        for (const auto& message : scene.messages) {
            std::vector<Texture> pages;
            for (const auto& page : message.pages) pages.push_back(texture(r, page));
            messages.push_back(std::move(pages));
        }
    }
    bool busy() const { return events.status() == EventStatus::message || events.status() == EventStatus::frames; }
    bool idle() const { return !walker.moving() && !panel && !busy(); }
    int binding(int bank, int id) const {
        for (std::size_t i = 0; i < scene.messages.size(); ++i)
            if (scene.messages[i].bank == bank && scene.messages[i].id == id) return int(i);
        return -1;
    }
    void sync_event() {
        panel = 0; message_index = -1; message_page = 0;
        if (events.status() == EventStatus::blocked) panel = 1;
        if (events.status() == EventStatus::message) {
            message_index = binding(events.message().bank, events.message().id);
            panel = message_index >= 0 ? 3 : 1;
        }
    }
    void interact() {
        if (panel == 3) {
            if (message_page + 1 < messages[std::size_t(message_index)].size()) ++message_page;
            else { events.acknowledge(); sync_event(); }
        } else if (panel) panel = 0;
        else if (!walker.moving() && !busy()) {
            ++inspections;
            const int object = walker.object_ahead();
            if (object < 0) { panel = 2; return; }
            const auto& program = scene.objects[std::size_t(object)].program;
            for (const auto& command : program) if (command.size() == 7 && command[0] == 0) {
                const int id = int(command[1]) * 256 + command[2];
                if (binding(command[5] & 16 ? 0 : 1, id) < 0) { panel = 1; return; }
            }
            events.start(program); sync_event();
        }
    }
    void tick() {
        ++ticks;
        const auto previous = events.status(); events.tick();
        if (previous != events.status()) sync_event();
        if (!panel && !busy()) walker.tick();
    }
    void draw(SDL_Renderer* raw, bool show_help, bool collision) const {
        const int camera_x = std::clamp(walker.pixel_x() - 120, 0, std::max(0, int(scene.width) * 16 - 240));
        const int camera_y = std::clamp(walker.pixel_y() - 160, 0, std::max(0, int(scene.height) * 16 - 320));
        SDL_Rect map_dest{-camera_x, -camera_y, int(scene.width) * 16, int(scene.height) * 16};
        checked(SDL_RenderCopy(raw, lower.get(), nullptr, &map_dest));
        struct Sprite { int y, x; SDL_Texture* image; SDL_Rect source; };
        std::vector<Sprite> sprites;
        for (std::size_t i = 0; i < scene.objects.size(); ++i)
            sprites.push_back({int(scene.objects[i].y) * 16 + 16, int(scene.objects[i].x) * 16 + 8, objects[i].get(), {0, 0, 32, 48}});
        sprites.push_back({walker.pixel_y(), walker.pixel_x(), avatar.get(),
                           {int(walker.pose()) * 32, int(walker.facing()) * 48, 32, 48}});
        std::stable_sort(sprites.begin(), sprites.end(), [](const auto& a, const auto& b) { return a.y < b.y; });
        for (const auto& sprite : sprites) {
            SDL_Rect dest{sprite.x - 16 - camera_x, sprite.y - 32 - camera_y, 32, 48};
            checked(SDL_RenderCopy(raw, sprite.image, &sprite.source, &dest));
        }
        checked(SDL_RenderCopy(raw, upper.get(), nullptr, &map_dest));
        if (collision) {
            checked(SDL_SetRenderDrawBlendMode(raw, SDL_BLENDMODE_BLEND));
            for (unsigned y = 0; y < scene.height; ++y) for (unsigned x = 0; x < scene.width; ++x) {
                const auto mask = scene.masks[y * scene.width + x];
                checked(SDL_SetRenderDrawColor(raw, mask ? 30 : 255, mask ? 220 : 40, 40, 70));
                SDL_Rect tile{int(x) * 16 - camera_x, int(y) * 16 - camera_y, 16, 16};
                checked(SDL_RenderFillRect(raw, &tile));
            }
            checked(SDL_SetRenderDrawBlendMode(raw, SDL_BLENDMODE_NONE));
        }
        SDL_Rect name_rect{0, 0, 240, 24}; checked(SDL_RenderCopy(raw, name.get(), nullptr, &name_rect));
        if (panel == 3 && message_index >= 0) {
            SDL_Rect rect{0, events.message().flags & 8 ? 0 : 264, 240, 56};
            checked(SDL_RenderCopy(raw, messages[std::size_t(message_index)][message_page].get(), nullptr, &rect));
        } else if (panel) {
            SDL_Rect rect{0, 264, 240, 56}; checked(SDL_RenderCopy(raw, panel == 1 ? info.get() : nothing.get(), nullptr, &rect));
        } else if (show_help) {
            SDL_Rect rect{0, 236, 240, 84}; checked(SDL_RenderCopy(raw, help.get(), nullptr, &rect));
        }
    }
};

int held_direction() {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) return 0;
    if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) return 1;
    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) return 2;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) return 3;
    return -1;
}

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

// ---------------------------------------------------------------------------------------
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
    }
    int run();
private:
    const Config& cfg_;
    field::PanelFont font_;
    std::uint32_t chapter_crc_ = 0;
    std::unique_ptr<doja::assets::Chapter> chapter_;
    std::filesystem::path saves_;
    save::Options options_;

    SDL_Window* window_ = nullptr;
    SDL_Renderer* r_ = nullptr;
    std::map<std::string, Texture> panels_, lines_;
    Texture logo_{nullptr, SDL_DestroyTexture};
    unsigned logo_w_ = 0, logo_h_ = 0;

    Mode mode_ = Mode::title;
    Mode after_slots_ = Mode::title;               // where the slot picker came from
    int cursor_ = 0;
    bool running_ = true, focused_ = true, show_help_ = true, collision_ = false, key_latched_ = false;
    std::string notice_, toast_;
    unsigned toast_ticks_ = 0;
    std::vector<std::optional<save::Game>> slot_cache_;
    std::vector<bool> slot_damaged_;

    std::unique_ptr<Field> field_;
    // Story state. The program and message tables must outlive the runner.
    std::unique_ptr<story::Program> program_;
    std::unique_ptr<story::Messages> messages_;
    std::unique_ptr<story::Runner> runner_;
    unsigned story_ticks_ = 0;
    std::string last_story_result_ = "none";

    const char* tr(const char* ja, const char* en) const { return options_.language ? en : ja; }
    SDL_Texture* panel(const std::string& text, unsigned height);
    SDL_Texture* line(const std::string& text);
    void draw_panel(const std::string& text, unsigned height, int x, int y, bool selected);
    void load_logo();
    void apply_window();
    void persist_options();
    void refresh_slots();
    std::string slot_label(int slot) const;

    void go_title() { mode_ = Mode::title; after_slots_ = Mode::title; cursor_ = 0; runner_.reset(); program_.reset(); field_.reset(); }
    void show_notice(const std::string& text) { notice_ = text; mode_ = Mode::notice; }
    void new_game();
    void load_slot(int slot);
    void write_slot(int slot);
    void start_prototype();
    void enter_field_from_story();
    std::unique_ptr<Field> make_field(int map);

    void press(Key);
    void press_title(Key);
    void press_options(Key);
    void press_slots(Key);
    void press_pause(Key);
    void press_field(Key);
    void tick();
    void render();
    void draw_title();
    void draw_options();
    void draw_slots();
    void draw_pause();
    void draw_story();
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
    std::snprintf(detail, sizeof detail, "map %d  (%d,%d)  %u:%02u  %u %s", game->map, game->x, game->y,
                  minutes / 60, minutes % 60, game->steps, options_.language ? "steps" : "歩");
    std::string text = head + local_time(game->saved_at) + "\n" + detail;
    if (game->chapter_crc != chapter_crc_) text += options_.language ? "  [other chapter]" : "  [別チャプター]";
    return text;
}

std::unique_ptr<Field> App::make_field(int map) {
    field::NativeSceneRequest request;
    request.scratchpad = cfg_.scratchpad; request.jar = cfg_.jar;
    request.references = cfg_.references;
    request.font = cfg_.font.empty() ? default_font() : cfg_.font;
    request.map_id = map;
    request.help_text = options_.language
        ? "FFTrainman field prototype\nArrows / WASD: move   Enter / Z: examine\nEsc / Tab / X: pause menu (save)\nC: collision   H: help\nF10: quit   Battles are not ready"
        : "FFTrainman フィールド試作版\n矢印 / WASD: 移動　Enter / Z: 調べる\nEsc / Tab / X: ポーズ(セーブ)\nC: 当たり判定　H: 操作表示\nF10: 終了　戦闘は準備中";
    field::NativeSceneReport report;
    const auto bundle = field::build_native_scene_bundle(request, &report);
    for (const auto& link : report.references_used)
        std::cerr << "FFTrainman: external field reference " << link << '\n';
    return std::make_unique<Field>(r_, field::parse_scene(bundle), map);
}
void App::start_prototype() {
    try {
        field_ = make_field(cfg_.map);
        field_->events.state = field::EventState{};
        mode_ = Mode::field;
    } catch (const std::exception& e) {
        show_notice(std::string(tr("マップを読み込めません: ", "Cannot load the map: ")) + e.what());
    }
}
void App::new_game() {
    // Chapter start map: boot section 0 detail field_943, which is 0 in all six dumps.
    constexpr int start_map = 0;
    try {
        program_ = std::make_unique<story::Program>(story::load_program(*chapter_, start_map));
        messages_ = std::make_unique<story::Messages>(story::load_messages(*chapter_));
        runner_ = std::make_unique<story::Runner>(*program_, story::message_text, messages_.get());
        runner_->enter(program_->entry[0], program_->entry[1], program_->entry[2]);
        story_ticks_ = 0;
        key_latched_ = false;
        mode_ = Mode::story;
    } catch (const std::exception& e) {
        runner_.reset(); program_.reset();
        show_notice(std::string(tr("ニューゲームを開始できません: ", "Cannot start a new game: ")) + e.what());
    }
}
void App::enter_field_from_story() {
    const story::Transition t = *runner_->transition();
    const auto events = runner_->state;
    last_story_result_ = "map " + std::to_string(t.map);
    std::int32_t flags = 0;
    try {
        const auto bytes = doja::assets::map_bytes(*chapter_, t.map);
        if (bytes.empty()) throw std::runtime_error("map_missing");
        flags = doja::assets::parse_map(bytes).flags;
    } catch (const std::exception& e) {
        runner_.reset();
        show_notice(std::string(tr("開始マップを読み込めません: ", "Cannot read the start map: ")) + e.what());
        return;
    }
    if (flags & 2048) {
        runner_.reset();
        show_notice(options_.language
            ? "The opening ran to the end and sent the party to map " + std::to_string(t.map) +
              ", a 3D map. The 3D renderer is not implemented yet, so play stops here."
            : "オープニングは最後まで実行され、マップ" + std::to_string(t.map) +
              "(3Dマップ)へ移動しました。3D描画は未実装のため、ここで終了します。");
        return;
    }
    try {
        auto next = make_field(t.map);
        next->events.state = events;
        next->walker.place(unsigned(t.x), unsigned(t.y), static_cast<Direction>(unsigned(t.direction) & 3), 0);
        field_ = std::move(next);
        runner_.reset(); program_.reset();
        mode_ = Mode::field;
    } catch (const std::exception& e) {
        runner_.reset();
        show_notice(std::string(tr("マップ", "Map ")) + std::to_string(t.map) + tr("を表示できません: ", " cannot be shown: ") + e.what());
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
        auto next = make_field(game->map);
        next->events.state = game->events;
        next->walker.place(unsigned(game->x), unsigned(game->y), static_cast<Direction>(game->facing), game->steps);
        next->ticks = game->ticks;
        field_ = std::move(next);
        mode_ = Mode::field;
    } catch (const std::exception& e) {
        show_notice(std::string(tr("ロードできません: ", "Cannot load: ")) + e.what());
    }
}
void App::write_slot(int slot) {
    save::Game game;
    game.chapter_crc = chapter_crc_;
    game.map = field_->map; game.x = int(field_->walker.x()); game.y = int(field_->walker.y());
    game.facing = int(field_->walker.facing()); game.steps = field_->walker.steps(); game.ticks = field_->ticks;
    game.saved_at = std::uint64_t(std::time(nullptr));
    game.events = field_->events.state;
    std::string error;
    if (save::write_slot(saves_, slot, game, &error)) toast_ = tr("セーブしました", "Game saved");
    else toast_ = std::string(tr("セーブできません: ", "Cannot save: ")) + error;
    toast_ticks_ = 45;
    mode_ = Mode::field;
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
    else if (key == Key::back) mode_ = Mode::field;
    else if (key == Key::confirm) {
        switch (cursor_) {
        case 0: mode_ = Mode::field; break;
        case 1: refresh_slots(); after_slots_ = Mode::pause; mode_ = Mode::save; cursor_ = 0; break;
        case 2: after_slots_ = Mode::pause; mode_ = Mode::options; cursor_ = 0; break;
        default: go_title(); break;
        }
    }
}
void App::press_field(Key key) {
    if (key == Key::confirm) field_->interact();
    else if (key == Key::back) {
        if (field_->panel) field_->interact();
        else if (field_->idle()) { mode_ = Mode::pause; cursor_ = 0; after_slots_ = Mode::pause; }
    } else if (field_->idle()) field_->walker.move(static_cast<Direction>(unsigned(key)));
}
void App::press(Key key) {
    switch (mode_) {
    case Mode::title: press_title(key); break;
    case Mode::options: press_options(key); break;
    case Mode::load: case Mode::save: press_slots(key); break;
    case Mode::pause: press_pause(key); break;
    case Mode::field: press_field(key); break;
    case Mode::story:
        if (key == Key::confirm || key == Key::back) key_latched_ = true;
        break;
    case Mode::notice:
        if (key == Key::confirm || key == Key::back) go_title();
        break;
    }
}
void App::tick() {
    if (toast_ticks_) --toast_ticks_;
    if (mode_ == Mode::story && runner_) {
        runner_->tick(key_latched_);
        key_latched_ = false;
        ++story_ticks_;
        if (!runner_->error().empty()) {
            const std::string why = runner_->error();
            last_story_result_ = "error " + why;
            runner_.reset();
            show_notice(std::string(tr("オープニングを実行できません: ", "The opening cannot continue: ")) + why);
        } else if (runner_->transition()) enter_field_from_story();
    } else if (mode_ == Mode::field && field_) field_->tick();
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
void App::draw_pause() {
    field_->draw(r_, show_help_, collision_);
    const std::string rows[] = {tr("つづける", "Resume"), tr("セーブ", "Save"), tr("オプション", "Options"), tr("タイトルへ戻る", "Back to title")};
    for (int i = 0; i < 4; ++i) draw_panel(std::string(i == cursor_ ? "> " : "  ") + rows[i], 24, 0, 100 + i * 28, i == cursor_);
}
void App::draw_story() {
    if (!runner_) return;
    const auto& boxes = runner_->boxes();
    for (std::size_t b = 0; b < boxes.size(); ++b) {
        const auto& v = boxes[b].w;
        if (v[0] == 0) continue;
        const int mode = v[7];
        // Text colours and line reveal follow FFOracle's field_text._box (colour fade between B and A).
        auto channel = [&](int shift, int n, int d, bool toward_a) {
            const int a = (v[14] >> shift) & 255, c = (v[15] >> shift) & 255;
            if (d <= 0) return toward_a ? a : c;
            return toward_a ? c + (a - c) * n / d : a + (c - a) * n / d;
        };
        int y = v[11];
        SDL_Rect clip{v[10], v[11], std::max(1, v[12]), std::max(1, v[13])};
        checked(SDL_RenderSetClipRect(r_, &clip));
        for (int j = 0; j < v[3] && std::size_t(j) < boxes[b].lines.size(); ++j) {
            int cr = (v[14] >> 16) & 255, cg = (v[14] >> 8) & 255, cb = v[14] & 255;
            bool skip = false;
            if (v[0] == 1 && mode == 0) { cr = channel(16, v[2], v[4], true); cg = channel(8, v[2], v[4], true); cb = channel(0, v[2], v[4], true); }
            else if (v[0] == 3 && mode == 0) { cr = channel(16, v[2], v[6], false); cg = channel(8, v[2], v[6], false); cb = channel(0, v[2], v[6], false); }
            else if (mode == 2 && v[0] == 1 && v[3] > 0) {
                const int k = std::min(v[2] - j * v[4] / v[3], v[4] / v[3]);
                if (k < 0) skip = true;
                else {
                    const int denom = v[4];
                    cr = ((v[15] >> 16) & 255) + ((((v[14] >> 16) & 255) - ((v[15] >> 16) & 255)) * k * v[3]) / std::max(1, denom);
                    cg = ((v[15] >> 8) & 255) + ((((v[14] >> 8) & 255) - ((v[15] >> 8) & 255)) * k * v[3]) / std::max(1, denom);
                    cb = (v[15] & 255) + (((v[14] & 255) - (v[15] & 255)) * k * v[3]) / std::max(1, denom);
                }
            }
            if (!skip && !boxes[b].lines[std::size_t(j)].empty()) {
                SDL_Texture* t = line(boxes[b].lines[std::size_t(j)]);
                int w = 0, h = 0; SDL_QueryTexture(t, nullptr, nullptr, &w, &h);
                SDL_SetTextureColorMod(t, Uint8(std::clamp(cr, 0, 255)), Uint8(std::clamp(cg, 0, 255)), Uint8(std::clamp(cb, 0, 255)));
                const int x = v[8] == 0 ? v[10] + v[12] / 2 - w / 2 : v[8] == 1 ? v[10] : v[10] + v[12] - w;
                SDL_Rect dest{x, y - 1, w, h};
                checked(SDL_RenderCopy(r_, t, nullptr, &dest));
            }
            y += 12 + v[9];
        }
        checked(SDL_RenderSetClipRect(r_, nullptr));
    }
    int alpha = 0;
    const std::uint32_t rgb = runner_->fade_argb(&alpha);
    if (alpha > 0) {
        checked(SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_BLEND));
        checked(SDL_SetRenderDrawColor(r_, Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb), Uint8(alpha)));
        SDL_Rect all{0, 0, 240, 320};
        checked(SDL_RenderFillRect(r_, &all));
        checked(SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_NONE));
    }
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
    case Mode::options: draw_options(); break;
    case Mode::load: case Mode::save: draw_slots(); break;
    case Mode::pause: draw_pause(); break;
    case Mode::story: draw_story(); break;
    case Mode::notice: draw_notice(); break;
    case Mode::field: field_->draw(r_, show_help_, collision_); break;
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
    if (event.type != SDL_KEYDOWN) return;
    const auto key = event.key.keysym.sym;
    const bool direction_key = key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT ||
                               key == SDLK_w || key == SDLK_a || key == SDLK_s || key == SDLK_d;
    // Key repeat scrolls menus and option values; in the field the held-key poll drives walking.
    if (event.key.repeat && !(direction_key && mode_ != Mode::field && mode_ != Mode::story)) return;
    if (key == SDLK_F10) { running_ = false; return; }
    if (key == SDLK_F11) {
        options_.fullscreen = !(SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN_DESKTOP);
        apply_window(); persist_options();
        return;
    }
    if (mode_ == Mode::field) {
        if (key == SDLK_h) { show_help_ = !show_help_; return; }
        if (key == SDLK_c) { collision_ = !collision_; return; }
        if (key == SDLK_TAB) { press(Key::back); return; }
    }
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
    static const char* names[] = {"title", "options", "load", "save", "pause", "story", "field", "notice"};
    out << "{\n  \"mode\": \"" << names[int(mode_)] << "\", \"cursor\": " << cursor_
        << ", \"story_ticks\": " << story_ticks_ << ", \"story_result\": \"" << last_story_result_ << "\""
        << ",\n  \"field_map\": " << (field_ ? field_->map : -1)
        << ", \"x\": " << (field_ ? int(field_->walker.x()) : -1) << ", \"y\": " << (field_ ? int(field_->walker.y()) : -1)
        << ", \"steps\": " << (field_ ? field_->walker.steps() : 0)
        << ",\n  \"slots\": [";
    for (int i = 0; i < save::slot_count; ++i) {
        bool damaged = false;
        const auto game = save::read_slot(saves_, i, &damaged);
        out << (i ? "," : "") << (game ? "\"ok\"" : damaged ? "\"damaged\"" : "\"empty\"");
    }
    out << "], \"options\": {\"scale\": " << options_.window_scale << ", \"fullscreen\": " << (options_.fullscreen ? "true" : "false")
        << ", \"help\": " << (options_.show_help ? "true" : "false") << ", \"language\": " << options_.language << "}"
        << ",\n  \"mobile_behavior_verified\": false, \"audio\": false\n}\n";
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
        for (const char c : cfg_.replay) {
            if (c == '.') { tick(); continue; }
            if (c == 'W') { for (int i = 0; i < 15; ++i) tick(); continue; }
            if (c == 'I') { press(Key::confirm); continue; }
            if (c == 'B') { press(Key::back); continue; }
            if (c == 'M') { if (mode_ == Mode::field) press(Key::back); continue; }
            const Key key = c == 'U' ? Key::up : c == 'D' ? Key::down : c == 'L' ? Key::left : Key::right;
            const bool walking = mode_ == Mode::field && field_->idle();
            press(key);
            if (walking) for (unsigned i = 0; i < field::Walker::ticks_per_tile; ++i) tick();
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
                if (mode_ == Mode::field && focused_ && field_ && field_->idle()) {
                    const int d = held_direction();
                    if (d >= 0) field_->walker.move(static_cast<Direction>(d));
                }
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
