#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "trainman/survey.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <optional>

namespace {
using namespace trainman::survey;
constexpr int canvas_width = 580, canvas_height = 420, pitch = 66;
constexpr int board_x = 34, board_y = 45;
constexpr double turn = 6.283185307179586;

void check(int result) {
    if (result < 0) throw std::runtime_error(SDL_GetError());
}

void ink(SDL_Renderer* render, unsigned rgb) {
    check(SDL_SetRenderDrawColor(render, Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb), 255));
}

void rect(SDL_Renderer* render, int x, int y, int w, int h, unsigned rgb) {
    ink(render, rgb);
    const SDL_Rect box{x, y, w, h};
    check(SDL_RenderFillRect(render, &box));
}

void line(SDL_Renderer* render, int x, int y, int end_x, int end_y, unsigned rgb) {
    ink(render, rgb);
    check(SDL_RenderDrawLine(render, x, y, end_x, end_y));
}

void disc(SDL_Renderer* render, int x, int y, int radius, unsigned rgb) {
    ink(render, rgb);
    for (int dy = -radius; dy <= radius; ++dy) {
        const auto half = int(std::sqrt(radius * radius - dy * dy));
        check(SDL_RenderDrawLine(render, x - half, y + dy, x + half, y + dy));
    }
}

void label(SDL_Renderer* render, std::string_view text, int x, int y, int scale, unsigned rgb) {
    constexpr std::array<std::array<unsigned, 7>, 26> letters{{
        {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
        {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
        {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
    }};
    ink(render, rgb);
    for (char ch : text) {
        if (ch >= 'A' && ch <= 'Z') {
            const auto& glyph = letters[ch - 'A'];
            for (int row = 0; row < 7; ++row) {
                for (int column = 0; column < 5; ++column) {
                    if (!(glyph[row] & (16u >> column))) continue;
                    const SDL_Rect pixel{x + column * scale, y + row * scale, scale, scale};
                    check(SDL_RenderFillRect(render, &pixel));
                }
            }
        }
        x += 6 * scale;
    }
}

bool visited(const Survey& survey, std::size_t station) {
    return (survey.readings & (1u << station)) != 0;
}

std::pair<int, int> center(double x, double y) {
    return {board_x + pitch / 2 + int(std::lround(x * pitch)),
            board_y + pitch / 2 + int(std::lround(y * pitch))};
}

void paint_rover(SDL_Renderer* render, const Walk& walk) {
    const auto [x, y] = center(walk.x(), walk.y());
    const double swing = walk.moving() ? std::sin(turn * walk.phase()) : 0;
    const int stride = int(std::lround(swing * 8));
    const int lift = int(std::lround(std::abs(swing) * 3));
    const auto direction = walk.direction();
    const bool sideways = direction == Direction::west || direction == Direction::east;
    const bool reverse = direction == Direction::west || direction == Direction::north;
    const int delta = reverse ? -stride : stride;

    rect(render, x - 17, y + 13, 34, 6, 0x091b25);
    for (int leg : {-1, 1}) {
        const int foot_x = x + leg * 9 + (sideways ? leg * delta : 0);
        const int foot_y = y + 9 + (sideways ? 0 : leg * delta);
        const auto leg_color = leg < 0 ? 0x8a5838 : 0x72482f;
        line(render, x + leg * 10, y + 1 - lift, foot_x, foot_y + 3, leg_color);
        rect(render, foot_x - 4, foot_y + 2, 8, 6, leg_color);
    }
    rect(render, x - 15, y - 15 - lift, 30, 20, 0xffc073);
    rect(render, x - 12, y - 12 - lift, 24, 13, 0xe59a57);
    const int visor_x = sideways ? x + (reverse ? -11 : 4) : x - 8;
    const int visor_y = y - 10 - lift;
    rect(render, visor_x, visor_y, sideways ? 7 : 16, 5,
         direction == Direction::north ? 0xaa754e : 0x2c474c);
    line(render, x + 7, y - 16 - lift, x + 7, y - 23 - lift, 0xffc073);
    disc(render, x + 7, y - 24 - lift, 2, 0xeaf0b1);
}

void paint(SDL_Renderer* render, const Walk& walk) {
    const auto stage = walk.survey().stage();
    ink(render, 0x102530);
    check(SDL_RenderClear(render));
    label(render, "WEATHER STATION SURVEY", 34, 17, 2, 0xe9a46c);
    rect(render, 398, 45, 148, 330, 0x172f3a);
    for (unsigned y = 0; y < side; ++y) {
        for (unsigned x = 0; x < side; ++x) {
            const int left = board_x + int(x) * pitch;
            const int top = board_y + int(y) * pitch;
            rect(render, left, top, pitch - 2, pitch - 2, (x + y) % 2 ? 0x23434b : 0x284a52);
            line(render, left + 6, top + 8, left + 16, top + 8, 0x37606a);
            line(render, left + 6, top + 8, left + 6, top + 16, 0x37606a);
        }
    }
    const auto pad_color = stage == Stage::collect ? 0x639ca5u : 0x78ddb8u;
    const auto [base_x, base_y] = center(base % side, base / side);
    rect(render, base_x - 24, base_y - 24, 48, 48, pad_color);
    rect(render, base_x - 22, base_y - 22, 44, 44, 0x193740);
    label(render, "BASE", base_x - 11, base_y + 23, 1, pad_color);
    label(render, "READINGS", 414, 64, 2, 0xafd6d8);
    for (std::size_t station = 0; station < sensors.size(); ++station) {
        const auto tile = sensors[station];
        const auto [x, y] = center(tile % side, tile / side);
        const auto light = visited(walk.survey(), station) ? 0x78ddb8u : 0xedb383u;
        disc(render, x, y, 16, 0x193740);
        disc(render, x, y, 11, light);
        disc(render, x, y, 7, 0x254751);
        line(render, x - 4, y, x + 4, y, light);
        line(render, x, y - 4, x, y + 4, light);
        const int row = 108 + int(station) * 45;
        disc(render, 426, row, 9, light);
        disc(render, 426, row, 5, visited(walk.survey(), station) ? light : 0x172f3a);
        label(render, visited(walk.survey(), station) ? "RECORDED" : "PENDING", 446, row - 3, 1, light);
    }
    paint_rover(render, walk);

    line(render, 414, 222, 530, 222, 0x37606a);
    if (stage == Stage::collect)
        label(render, "VISIT THE SENSORS", 414, 245, 1, 0xafd6d8);
    else if (stage == Stage::return_to_base)
        label(render, "RETURN TO BASE", 414, 245, 1, pad_color);
    else if (stage == Stage::ready) {
        label(render, "READY", 414, 245, 2, pad_color);
        label(render, "ENTER TO TRANSMIT", 414, 268, 1, 0xafd6d8);
    } else {
        label(render, "MISSION", 414, 245, 2, pad_color);
        label(render, "COMPLETE", 414, 264, 2, pad_color);
        label(render, "RESULT SAVED", 414, 294, 1, 0xafd6d8);
        label(render, "N FOR NEW SURVEY", 414, 316, 1, 0xafd6d8);
    }
    label(render, "ARROWS MOVE   K SAVE   L LOAD   ESC QUIT", 34, 395, 1, 0xafd6d8);
}

std::optional<Direction> direction_for(SDL_Keycode key) {
    switch (key) {
    case SDLK_UP: case SDLK_w: return Direction::north;
    case SDLK_DOWN: case SDLK_s: return Direction::south;
    case SDLK_LEFT: case SDLK_a: return Direction::west;
    case SDLK_RIGHT: case SDLK_d: return Direction::east;
    default: return std::nullopt;
    }
}

std::optional<Direction> held_direction() {
    const auto* keys = SDL_GetKeyboardState(nullptr);
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) return Direction::north;
    if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) return Direction::south;
    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) return Direction::west;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) return Direction::east;
    return std::nullopt;
}

void capture(SDL_Renderer* render, const char* path) {
    std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> pixels(
        SDL_CreateRGBSurfaceWithFormat(0, canvas_width, canvas_height, 32, SDL_PIXELFORMAT_ARGB8888),
        SDL_FreeSurface);
    if (!pixels) throw std::runtime_error(SDL_GetError());
    check(SDL_RenderReadPixels(render, nullptr, pixels->format->format, pixels->pixels, pixels->pitch));
    check(SDL_SaveBMP(pixels.get(), path));
}

void set_title(SDL_Window* window, const Walk& walk, const std::string& notice = "") {
    unsigned count = 0;
    for (std::size_t i = 0; i < sensors.size(); ++i)
        count += visited(walk.survey(), i);
    const auto title = "Weather Station Survey  |  " + std::to_string(count) +
        "/3 readings  |  Arrows move   K save   L load   Esc quit" +
        (notice.empty() ? "" : "  |  " + notice);
    SDL_SetWindowTitle(window, title.c_str());
}

int run(int argc, char** argv) {
    const bool smoke = (argc == 3 || argc == 4) && std::string_view(argv[1]) == "--smoke";
    if (argc != 2 && !smoke) {
        std::cerr << "Use fftrainman_survey FILE.ftc or --smoke IMAGE.bmp [FILE.ftc]\n";
        return 2;
    }
    const auto path = std::filesystem::u8path(argv[1]);
    Walk walk;
    std::string notice;
    if (!smoke) {
        if (path.extension() != ".ftc") throw std::runtime_error("Choose a .ftc checkpoint file.");
        if (std::filesystem::symlink_status(path).type() != std::filesystem::file_type::not_found) {
            walk.restore(Survey::restore(path));
            notice = "Restored";
        }
    }
    SDL_SetMainReady();
    check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow(
        "Weather Station Survey", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        smoke ? canvas_width : 870, smoke ? canvas_height : 630,
        smoke ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE), SDL_DestroyWindow);
    if (!window) throw std::runtime_error(SDL_GetError());
    auto* raw = SDL_CreateRenderer(window.get(), -1, smoke ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_PRESENTVSYNC);
    if (!raw && !smoke) raw = SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> render(raw, SDL_DestroyRenderer);
    if (!render) throw std::runtime_error(SDL_GetError());
    check(SDL_RenderSetLogicalSize(raw, canvas_width, canvas_height));
    if (smoke) {
        if (argc == 4) {
            walk.restore(Survey::restore(std::filesystem::u8path(argv[3])));
        } else {
            walk.restore({4, 1});
            walk.start(Direction::south);
            walk.advance(Walk::step_ms / 4);
        }
        paint(raw, walk);
        capture(raw, argv[2]);
        return 0;
    }
    set_title(window.get(), walk, notice);
    auto previous = SDL_GetTicks();
    bool running = true;
    while (running) {
        const auto now = SDL_GetTicks();
        const bool was_moving = walk.moving();
        walk.advance(now - previous);
        previous = now;
        if (was_moving && !walk.moving()) set_title(window.get(), walk);
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type != SDL_KEYDOWN || event.key.repeat) continue;
            const auto key = event.key.keysym.sym;
            if (key == SDLK_ESCAPE || key == SDLK_q) running = false;
            else if (const auto direction = direction_for(key)) walk.start(*direction);
            else if (key == SDLK_n && walk.survey().stage() == Stage::complete) {
                walk.restore({});
                set_title(window.get(), walk);
            } else if (key == SDLK_k || key == SDLK_l || key == SDLK_RETURN) {
                try {
                    if (key == SDLK_k) {
                        walk.survey().save(path);
                        set_title(window.get(), walk, "Saved");
                    } else if (key == SDLK_l) {
                        walk.restore(Survey::restore(path));
                        set_title(window.get(), walk, "Restored");
                    } else if (walk.transmit(path)) {
                        set_title(window.get(), walk, "Mission complete");
                    }
                } catch (const std::exception& error) {
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "Checkpoint", error.what(), window.get());
                    previous = SDL_GetTicks();
                }
            }
        }
        if (!walk.moving())
            if (const auto direction = held_direction()) walk.start(*direction);
        paint(raw, walk);
        SDL_RenderPresent(raw);
        SDL_Delay(4);
    }
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    try { return run(argc, argv); }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
