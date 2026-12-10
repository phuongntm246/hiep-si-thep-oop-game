#pragma once

#include <memory>

#include "game/app/Scene.h"
#include "game/app/SceneId.h"
#include "game/app/SceneNavigator.h"

namespace game::app {

// Factory Method for scenes: SceneManager depends on this abstraction, the UI layer implements it (DIP).
class ISceneFactory {
public:
    virtual ~ISceneFactory() = default;
    virtual std::unique_ptr<Scene> create(SceneId id, SceneNavigator& nav) = 0;
};

}  // namespace game::app
