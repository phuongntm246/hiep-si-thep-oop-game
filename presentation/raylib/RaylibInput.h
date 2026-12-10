#pragma once

#include <game/app/InputSnapshot.h>

namespace game::ui {

// Adapter: polls raylib once per frame and builds the library-independent InputSnapshot the scenes consume.
class RaylibInput final {
public:
    static app::InputSnapshot poll();
};

}  // namespace game::ui
