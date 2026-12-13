#include "RaylibInput.h"

#include "Viewport.h"

#include <raylib.h>

#include <algorithm>

namespace game::ui {

namespace {
constexpr float kMaxFrameSeconds = 0.1f;  // a dragged/blocked window must not fast-forward animations
}

app::InputSnapshot RaylibInput::poll() {
    app::InputSnapshot in;
    const Vector2 mouse = GetMousePosition();
    in.mouse = Viewport::fit(GetScreenWidth(), GetScreenHeight()).toVirtual(mouse.x, mouse.y);
    in.leftPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    in.leftReleased = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    in.leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    in.rightPressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    in.escPressed = IsKeyPressed(KEY_ESCAPE);
    in.enterPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    in.endTurnKey = IsKeyPressed(KEY_E);
    for (int digit = 1; digit <= 9; ++digit) {
        if (IsKeyPressed(KEY_ZERO + digit) || IsKeyPressed(KEY_KP_0 + digit)) {
            in.digitPressed = digit;
            break;
        }
    }
    return in;
}

float RaylibInput::frameSeconds() const { return std::min(GetFrameTime(), kMaxFrameSeconds); }

bool RaylibInput::takeFullscreenToggle() { return IsKeyPressed(KEY_F11); }

std::optional<std::filesystem::path> RaylibInput::takeScreenshotRequest() {
    if (IsKeyPressed(KEY_F12)) {
        return std::filesystem::path{};
    }
    return std::nullopt;
}

}  // namespace game::ui
