#include "game/app/SettingsController.h"

#include <algorithm>
#include <stdexcept>

#include "game/app/UiText.h"
#include "game/infra/save/ISaveRepository.h"

namespace game::app {

bool SettingsController::setAnimationSpeed(float speed) {
    const auto& allowed = store_.animationSpeeds();
    if (std::find(allowed.begin(), allowed.end(), speed) == allowed.end()) return false;
    settings_.setAnimationSpeed(speed);
    return true;
}

bool SettingsController::save() {
    try {
        store_.save(settings_);
        message_.clear();
        return true;
    } catch (const infra::SaveError&) {
        message_ = text::kSettingsSaveFailed;
        return false;
    }
}

void SettingsController::close() {
    save();
    nav_.pop();
}

}  // namespace game::app
