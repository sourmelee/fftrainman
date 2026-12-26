#pragma once
#include <SDL.h>
#include <filesystem>
#include <stdexcept>
#include <memory>

namespace trainman {
#ifdef TRAINMAN_DEVICE
inline std::filesystem::path device_root() {
#if defined(__3DS__)
    return "sdmc:/3ds/FFTrainman";
#elif defined(__SWITCH__)
    return "sdmc:/switch/FFTrainman";
#elif defined(__WIIU__)
    return "/vol/external01/wiiu/apps/FFTrainman";
#elif defined(__vita__)
    return "ux0:data/FFTrainman";
#elif defined(__PS3__)
    return "/dev_hdd0/game/FFTR00001/USRDIR";
#elif defined(__PS4__)
    return "/data/FFTrainman";
#elif defined(__XSDK__)
    return "game:";
#elif defined(__ANDROID__)
    const char* dir = SDL_AndroidGetExternalStoragePath();
    if (!dir || !*dir) throw std::runtime_error("Android app storage unavailable");
    return std::filesystem::u8path(dir);
#else
    return ".";
#endif
}
#endif

// SDL controller events and the touch strip enter the same press and hold
// paths as the keyboard. One active controller, with hot-plug support.
struct Pad {
    std::unique_ptr<SDL_GameController, decltype(&SDL_GameControllerClose)> pad{nullptr, SDL_GameControllerClose};
    void connect() {
        if (pad && SDL_GameControllerGetAttached(pad.get())) return;
        pad.reset();
        for (int i = 0; i < SDL_NumJoysticks() && !pad; ++i)
            if (SDL_IsGameController(i)) pad.reset(SDL_GameControllerOpen(i));
    }
    bool down(SDL_GameControllerButton button) const {
        return pad && SDL_GameControllerGetButton(pad.get(), button);
    }
    SDL_Keycode key(const SDL_Event& e) {
        if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_CONTROLLERDEVICEREMOVED) connect();
        if (!pad || e.type != SDL_CONTROLLERBUTTONDOWN ||
            e.cbutton.which != SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get()))) return SDLK_UNKNOWN;
        switch (e.cbutton.button) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return SDLK_UP;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return SDLK_DOWN;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return SDLK_LEFT;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return SDLK_RIGHT;
        case SDL_CONTROLLER_BUTTON_A: return SDLK_RETURN;
        case SDL_CONTROLLER_BUTTON_B: return SDLK_x;
        case SDL_CONTROLLER_BUTTON_X: return SDLK_c;
        case SDL_CONTROLLER_BUTTON_Y: return SDLK_END;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return SDLK_q;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return SDLK_e;
        case SDL_CONTROLLER_BUTTON_START: return SDLK_ESCAPE;
        case SDL_CONTROLLER_BUTTON_BACK: return SDLK_p;
        default: return SDLK_UNKNOWN;
        }
    }
};
}
