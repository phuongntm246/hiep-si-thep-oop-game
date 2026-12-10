#include "SoundResource.h"

#include "FileBytes.h"

#include <stdexcept>
#include <utility>
#include <vector>

namespace game::ui {

SoundResource::SoundResource(const std::filesystem::path& wav) {
    const std::vector<unsigned char> bytes = readFileBytes(wav);
    Wave wave = LoadWaveFromMemory(".wav", bytes.data(), static_cast<int>(bytes.size()));
    if (!IsWaveValid(wave)) {
        throw std::runtime_error("Không nạp được âm thanh: " + wav.u8string());
    }
    sound_ = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (!IsSoundValid(sound_)) {
        throw std::runtime_error("Không nạp được âm thanh: " + wav.u8string());
    }
    owns_ = true;
}

SoundResource::~SoundResource() { release(); }

SoundResource::SoundResource(SoundResource&& other) noexcept
    : sound_(other.sound_), owns_(std::exchange(other.owns_, false)) {}

SoundResource& SoundResource::operator=(SoundResource&& other) noexcept {
    if (this != &other) {
        release();
        sound_ = other.sound_;
        owns_ = std::exchange(other.owns_, false);
    }
    return *this;
}

void SoundResource::play() const {
    if (owns_) {
        PlaySound(sound_);
    }
}

void SoundResource::release() noexcept {
    if (owns_) {
        UnloadSound(sound_);
        owns_ = false;
    }
}

}  // namespace game::ui
