#pragma once

#include "game/app/Geometry.h"

namespace game::app {

// Value object: everything the scenes need from one frame of raw input (built by the UI layer).
struct InputSnapshot {
    Vec2 mouse;
    bool leftPressed = false;
    bool leftReleased = false;
    bool leftDown = false;
    bool rightPressed = false;
    bool escPressed = false;
    bool enterPressed = false;
    bool endTurnKey = false;  // E
    int digitPressed = -1;    // -1, or 1..9 (keyboard alternative to dragging)
};

}  // namespace game::app
