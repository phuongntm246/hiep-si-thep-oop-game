#pragma once

#include "game/app/InputSnapshot.h"
#include "game/app/SceneNavigator.h"

namespace game::app {

// One application state (State pattern at app level). Subclasses draw and translate input; rules live in core,
// flow in controllers.
class Scene {
public:
    virtual ~Scene() = default;
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void onPause() {}   // an overlay/sub-scene was pushed on top
    virtual void onResume() {}  // the scene above was popped
    virtual void handleInput(const InputSnapshot& input) = 0;
    virtual void update(float dtSeconds) = 0;
    virtual void draw() const = 0;
    virtual bool isOverlay() const { return false; }  // true: the scene below is drawn (but not updated)

protected:
    explicit Scene(SceneNavigator& nav) noexcept : nav_(nav) {}
    SceneNavigator& nav() const noexcept { return nav_; }

private:
    SceneNavigator& nav_;  // association; the manager outlives its scenes
};

}  // namespace game::app
