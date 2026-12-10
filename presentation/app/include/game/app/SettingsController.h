#pragma once

#include <string>
#include <vector>

#include "game/app/SceneNavigator.h"
#include "game/infra/save/SettingsStore.h"

namespace game::app {

// F1.1.3: master volume and animation speed (allowed speeds come from data/settings.default.json).
class SettingsController final {
public:
    SettingsController(infra::GameSettings& settings, const infra::SettingsStore& store, SceneNavigator& nav) noexcept
        : settings_(settings), store_(store), nav_(nav) {}

    const infra::GameSettings& current() const noexcept { return settings_; }
    const std::vector<float>& animationSpeeds() const noexcept { return store_.animationSpeeds(); }
    void setVolume(float volume01) noexcept { settings_.setMasterVolume(volume01); }  // clamped to [0, 1]
    bool setAnimationSpeed(float speed);  // false (unchanged) if not an allowed speed
    bool save();                          // writes settings.json; false + message on failure
    const std::string& message() const noexcept { return message_; }
    void close();                         // save, then back to the previous scene

private:
    infra::GameSettings& settings_;
    const infra::SettingsStore& store_;
    SceneNavigator& nav_;
    std::string message_;
};

}  // namespace game::app
