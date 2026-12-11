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
    // Non-const: changes the device's global state, so only holders of a mutable AudioDevice& may call it.
    void setMasterVolume(float volume01) {
        if (ready()) {
            SetMasterVolume(volume01);
        }
    }
};

}  // namespace game::ui
