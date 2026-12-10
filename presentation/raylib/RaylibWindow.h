#pragma once

#include <raylib.h>

namespace game::ui {

// RAII owner of the raylib window + OpenGL context (InitWindow/CloseWindow). One per process,
// non-copyable and non-movable. Declared first in GameApp so it is destroyed last.
class RaylibWindow final {
public:
    RaylibWindow(int width, int height, const char* utf8Title) {
        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
        InitWindow(width, height, utf8Title);
        SetTargetFPS(60);
        SetExitKey(KEY_NULL);  // ESC opens the Pause overlay instead of closing the game
    }
    ~RaylibWindow() { CloseWindow(); }
    RaylibWindow(const RaylibWindow&) = delete;
    RaylibWindow& operator=(const RaylibWindow&) = delete;

    bool ready() const { return IsWindowReady(); }
    bool closeRequested() const { return WindowShouldClose(); }
};

}  // namespace game::ui
