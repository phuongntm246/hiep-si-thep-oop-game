#pragma once

#include <raylib.h>

#include <filesystem>

namespace game::ui {

// RAII, move-only owner of one raylib Sound (LoadWaveFromMemory -> LoadSoundFromWave -> UnloadSound).
// Requires an initialised AudioDevice that outlives it.
class SoundResource final {
public:
    explicit SoundResource(const std::filesystem::path& wav);  // throws std::runtime_error
    ~SoundResource();
    SoundResource(SoundResource&& other) noexcept;
    SoundResource& operator=(SoundResource&& other) noexcept;
    SoundResource(const SoundResource&) = delete;
    SoundResource& operator=(const SoundResource&) = delete;

    void play() const;

private:
    void release() noexcept;

    Sound sound_{};
    bool owns_ = false;
};

}  // namespace game::ui
