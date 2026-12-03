#include "mfi_playback_sdl.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <chrono>
#include <stdexcept>
#include <string>

namespace {
struct AudioSession {
    SDL_AudioDeviceID device = 0;

    ~AudioSession() {
        if (device != 0)
            SDL_CloseAudioDevice(device);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
};
} // namespace

void play_mfi_preview_sdl(const trainman::doja::MfiPreview& preview) {
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        throw std::runtime_error(std::string("Could not start SDL audio: ") + SDL_GetError());
    AudioSession audio;

    SDL_AudioSpec desired{};
    desired.freq = preview.sample_rate;
    desired.format = AUDIO_S16SYS;
    desired.channels = static_cast<Uint8>(preview.channel_count());
    desired.samples = 512;
    SDL_AudioSpec opened{};
    audio.device = SDL_OpenAudioDevice(nullptr, 0, &desired, &opened, 0);
    if (audio.device == 0)
        throw std::runtime_error(std::string("Could not open the default audio device: ") + SDL_GetError());

    const auto byte_count = static_cast<Uint32>(preview.samples.size() * sizeof(preview.samples.front()));
    if (SDL_QueueAudio(audio.device, preview.samples.data(), byte_count) != 0)
        throw std::runtime_error(std::string("Could not queue the preview: ") + SDL_GetError());

    using namespace std::chrono;
    const auto duration = milliseconds(preview.frame_count() * 1000 / preview.sample_rate);
    const auto deadline = steady_clock::now() + duration + seconds(3);
    SDL_PauseAudioDevice(audio.device, 0);
    while (SDL_GetQueuedAudioSize(audio.device) != 0) {
        if (SDL_GetAudioDeviceStatus(audio.device) != SDL_AUDIO_PLAYING)
            throw std::runtime_error("The audio device stopped before the preview was queued for output.");
        if (steady_clock::now() >= deadline)
            throw std::runtime_error("The audio device did not drain the preview queue in time.");
        SDL_Delay(5);
    }

    // The device may still hold the last samples after SDL empties its queue.
    const auto buffer_ms = (opened.samples * 1000u + opened.freq - 1) / opened.freq;
    SDL_Delay(2 * buffer_ms);
}
