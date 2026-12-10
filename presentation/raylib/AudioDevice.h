#pragma once

#include <raylib.h>

namespace game::ui {

// RAII owner of the audio device (InitAudioDevice/CloseAudioDevice). A machine without a sound card
// still runs the game: ready() is false and ResourceCache loads no sounds.
class AudioDevice final {
public:
    AudioDevice() { InitAudioDevice(); }
    ~AudioDevice() {
        if (IsAudioDeviceReady()) {
            CloseAudioDevice();
        }
    }
    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;

    bool ready() const { return IsAudioDeviceReady(); }
};

}  // namespace game::ui
