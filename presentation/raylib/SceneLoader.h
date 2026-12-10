#pragma once

#include "scenes/UiScene.h"

#include <game/app/ISceneFactory.h>

namespace game::ui {

// Spec "SceneLoader": Factory Method building the raylib scene for each SceneId. SceneManager only knows the
// ISceneFactory abstraction (DIP); adding a screen = one new Scene subclass + one case here (OCP).
class SceneLoader final : public app::ISceneFactory {
public:
    explicit SceneLoader(SceneContext context) noexcept : context_(context) {}

    std::unique_ptr<app::Scene> create(app::SceneId id, app::SceneNavigator& nav) override;

private:
    SceneContext context_;
};

}  // namespace game::ui
