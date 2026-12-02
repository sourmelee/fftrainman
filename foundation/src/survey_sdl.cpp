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
    ink(render, 0x102530);
    check(SDL_RenderClear(render));
    rect(render, 34, 24, 330, 3, 0xe9a46c);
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
    for (std::size_t station = 0; station < sensors.size(); ++station) {
        const auto tile = sensors[station];
        const auto [x, y] = center(tile % side, tile / side);
        const auto light = visited(walk.survey(), station) ? 0x78ddb8u : 0xedb383u;
        disc(render, x, y, 16, 0x193740);
        disc(render, x, y, 11, light);
        disc(render, x, y, 7, 0x254751);
        line(render, x - 4, y, x + 4, y, light);
        line(render, x, y - 4, x, y + 4, light);
        const int row = 93 + int(station) * 91;
        disc(render, 426, row, 9, light);
        disc(render, 426, row, 5, visited(walk.survey(), station) ? light : 0x172f3a);
        rect(render, 446, row - 5, 76, 2, 0x2f535c);
        rect(render, 446, row + 4, visited(walk.survey(), station) ? 76 : 32, 3, light);
    }
    paint_rover(render, walk);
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
    const bool smoke = argc == 3 && std::string_view(argv[1]) == "--smoke";
    if (argc != 2 && !smoke) {
        std::cerr << "Use fftrainman_survey FILE.ftc or --smoke IMAGE.bmp\n";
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
        walk.restore({4, 1});
        walk.start(Direction::south);
        walk.advance(Walk::step_ms / 4);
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
            else if (key == SDLK_k || key == SDLK_l) {
                try {
                    if (key == SDLK_k) walk.survey().save(path);
                    else walk.restore(Survey::restore(path));
                    set_title(window.get(), walk, key == SDLK_k ? "Saved" : "Restored");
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
