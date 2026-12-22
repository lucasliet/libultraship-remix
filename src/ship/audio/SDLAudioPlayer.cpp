#include "ship/audio/SDLAudioPlayer.h"
#include <spdlog/spdlog.h>
#include <string>

namespace Ship {

SDLAudioPlayer::~SDLAudioPlayer() {
    SPDLOG_TRACE("destruct SDL audio player");
    DoClose();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void SDLAudioPlayer::DoClose() {
    if (mDevice != 0) {
        // Pause playback first
        SDL_PauseAudioDevice(mDevice, 1);
        // Clear any queued audio to prevent glitches when reopening
        SDL_ClearQueuedAudio(mDevice);
        SDL_CloseAudioDevice(mDevice);
        mDevice = 0;
    }
}

bool SDLAudioPlayer::DoInit() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        SPDLOG_ERROR("SDL init error: {}", SDL_GetError());
        return OpenDeviceWithAnyDriver();
    }
    if (OpenDevice()) {
        return true;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return OpenDeviceWithAnyDriver();
}

bool SDLAudioPlayer::OpenDeviceWithAnyDriver() {
    for (int i = 0; i < SDL_GetNumAudioDrivers(); i++) {
        const std::string driver = SDL_GetAudioDriver(i);
        if (driver == "disk" || driver == "dummy") {
            continue;
        }

        SDL_setenv("SDL_AUDIODRIVER", driver.c_str(), 1);
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            SPDLOG_ERROR("SDL audio driver {} init error: {}", driver, SDL_GetError());
            continue;
        }
        if (OpenDevice()) {
            return true;
        }
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    return false;
}

bool SDLAudioPlayer::OpenDevice() {
    // Always open with the correct number of output channels
    mNumChannels = this->GetNumOutputChannels();

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = this->GetSampleRate();
    want.format = AUDIO_S16SYS;
    want.channels = mNumChannels;
    want.samples = this->GetSampleLength();
    want.callback = NULL;

    mDevice = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (mDevice == 0) {
        SPDLOG_ERROR("SDL_OpenAudio error: {}", SDL_GetError());
        return false;
    }

    SPDLOG_INFO("SDL Audio initialized: driver {}, {} channels, {} Hz", SDL_GetCurrentAudioDriver(), mNumChannels,
                this->GetSampleRate());

    SDL_PauseAudioDevice(mDevice, 0);
    return true;
}

int SDLAudioPlayer::Buffered() {
    return SDL_GetQueuedAudioSize(mDevice) / (sizeof(int16_t) * mNumChannels);
}

void SDLAudioPlayer::DoPlay(const uint8_t* buf, size_t len) {
    if (Buffered() < 6000) {
        // Don't fill the audio buffer too much in case this happens
        SDL_QueueAudio(mDevice, buf, len);
    }
}
} // namespace Ship
