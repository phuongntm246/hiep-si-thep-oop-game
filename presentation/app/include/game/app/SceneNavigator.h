#pragma once

#include "game/app/SceneId.h"

namespace game::app {

// ISP: what scenes and controllers may ask of the scene stack. Every request is deferred to the end of the frame.
class SceneNavigator {
public:
    virtual ~SceneNavigator() = default;
    virtual void push(SceneId id) = 0;     // overlay / sub-screen on top
    virtual void pop() = 0;                // back to the scene below
    virtual void replace(SceneId id) = 0;  // swap the top scene
    virtual void resetTo(SceneId id) = 0;  // clear the stack, then open id
    virtual void quit() = 0;
};

}  // namespace game::app
