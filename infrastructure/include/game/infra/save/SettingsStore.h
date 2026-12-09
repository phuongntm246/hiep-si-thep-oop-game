#pragma once

#include <filesystem>
#include <vector>

namespace game::infra {

// User settings (F1.1.3). Invariants: 0 <= masterVolume <= 1, animationSpeed > 0.
class GameSettings final {
public:
    GameSettings(float masterVolume, float animationSpeed);  // throws std::invalid_argument

    float masterVolume() const noexcept { return masterVolume_; }
    float animationSpeed() const noexcept { return animationSpeed_; }
    void setMasterVolume(float volume) noexcept;  // clamped to [0, 1]
    void setAnimationSpeed(float speed);          // throws std::invalid_argument unless > 0

private:
    float masterVolume_;
    float animationSpeed_;
};

// settings.json next to the executable; defaults and the allowed animation speeds come from
// data/settings.default.json, so there are no in-code defaults.
class SettingsStore final {
public:
    // Reads and validates the defaults file now; throws DataLoadError if it is missing or invalid.
    SettingsStore(std::filesystem::path file, const std::filesystem::path& defaultsFile);

    const GameSettings& defaults() const noexcept { return defaults_; }
    const std::vector<float>& animationSpeeds() const noexcept { return speeds_; }  // e.g. 0.5, 1, 2
    GameSettings load() const;  // the user file if valid, otherwise the defaults (never blocks startup)
    // Throws std::invalid_argument for a speed not in animationSpeeds(), SaveError if the file cannot be written.
    void save(const GameSettings& settings) const;

private:
    struct Defaults {  // contents of settings.default.json
        std::vector<float> speeds;
        GameSettings settings;
    };
    SettingsStore(std::filesystem::path file, Defaults defaults);
    static Defaults readDefaults(const std::filesystem::path& defaultsFile);
    bool isAllowedSpeed(float speed) const noexcept;

    std::filesystem::path file_;
    std::vector<float> speeds_;
    GameSettings defaults_;
};

}  // namespace game::infra
