#pragma once
#include "AudioPlayer.h"
#include <SDL2/SDL.h>

namespace Ship {
class SDLAudioPlayer final : public AudioPlayer {
  public:
    SDLAudioPlayer(AudioSettings settings) : AudioPlayer(settings) {
    }
    ~SDLAudioPlayer();

    int Buffered() override;

  protected:
    bool DoInit() override;
    void DoClose() override;
    void DoPlay(const uint8_t* buf, size_t len) override;

  private:
    /**
     * Opens the default output device of the SDL audio driver in use and starts playback.
     * @return true when the device is open.
     */
    bool OpenDevice();

    /**
     * Tries every real SDL audio driver in turn, for systems where the default one fails.
     * @return true when one of them opened a device.
     */
    bool OpenDeviceWithAnyDriver();

    SDL_AudioDeviceID mDevice = 0;
    int32_t mNumChannels = 2;
};
} // namespace Ship
