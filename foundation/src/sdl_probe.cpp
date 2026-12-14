#include "trainman/foundation.hpp"
#include <SDL.h>
#include <stdexcept>
class SDLRenderer final : public trainman::Renderer {
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
public:
    SDLRenderer() {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(SDL_GetError());
        window_ = SDL_CreateWindow((std::string("FFTrainman ") + trainman::version + " - synthetic probe").c_str(), SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED, 480, 640, SDL_WINDOW_RESIZABLE);
        if (window_) renderer_ = SDL_CreateRenderer(window_, -1, 0);
        if (!renderer_) {
            const std::string error = SDL_GetError();
            if (window_) SDL_DestroyWindow(window_);
            SDL_Quit();
            throw std::runtime_error(error);
        }
        SDL_RenderSetLogicalSize(renderer_, 240, 320);
        SDL_RenderSetIntegerScale(renderer_, SDL_TRUE);
    }
    ~SDLRenderer() override {
        SDL_DestroyRenderer(renderer_); SDL_DestroyWindow(window_); SDL_Quit();
    }
    void present(const trainman::Frame& frame) override {
        if (frame.width != 240 || frame.height != 320 || frame.argb.size() != 240 * 320)
            throw std::invalid_argument("invalid probe frame");
        SDL_Texture* texture = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STATIC, 240, 320);
        if (!texture) throw std::runtime_error(SDL_GetError());
        const bool failed = SDL_UpdateTexture(texture, nullptr, frame.argb.data(), 240 * 4) != 0
            || SDL_RenderClear(renderer_) != 0 || SDL_RenderCopy(renderer_, texture, nullptr, nullptr) != 0;
        SDL_DestroyTexture(texture);
        if (failed) throw std::runtime_error(SDL_GetError());
        SDL_RenderPresent(renderer_);
    }
};
int main(int, char**) {
    try {
        SDLRenderer renderer;
        trainman::Frame frame;
        frame.argb.assign(240 * 320, 0xff182838);
        renderer.present(frame);
        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (event.type == SDL_QUIT || event.type == SDL_KEYDOWN) break;
            if (event.type == SDL_WINDOWEVENT) renderer.present(frame);
        }
    } catch (const std::exception& error) {
        SDL_Log("%s", error.what()); return 1;
    }
    return 0;
}
