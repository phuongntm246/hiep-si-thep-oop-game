#pragma once

#include "AudioDevice.h"
#include "ResourceCache.h"
#include "widgets/Button.h"

#include <game/app/ActiveRun.h>
#include <game/app/AppServices.h>
#include <game/app/Scene.h>

namespace game::ui {

// What every raylib scene receives from SceneLoader (non-owning; GameApp owns all of it).
struct SceneContext {
    app::AppServices& services;
    app::ActiveRun& run;
    const ResourceCache& res;
    AudioDevice& audio;  // mutable on purpose: only SettingsScene changes the master volume
};

// Base of the raylib scenes: access to fonts/sounds plus the shared "button clicked -> click sound" helper.
// Still abstract: handleInput/update/draw stay pure virtual.
class UiScene : public app::Scene {
protected:
    UiScene(app::SceneNavigator& nav, const ResourceCache& res) noexcept : Scene(nav), res_(res) {}

    const ResourceCache& res() const noexcept { return res_; }
    bool clicked(Button& button, const app::InputSnapshot& input) const {
        if (button.handle(input)) {
            res_.play(Sfx::Click);
            return true;
        }
        return false;
    }

private:
    const ResourceCache& res_;  // association; outlives every scene
};

}  // namespace game::ui
