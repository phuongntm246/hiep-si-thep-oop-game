#include "RaylibInput.h"

#include <raylib.h>

namespace game::ui {

app::InputSnapshot RaylibInput::poll() {
    app::InputSnapshot in;
    const Vector2 mouse = GetMousePosition();
    in.mouse = app::Vec2{mouse.x, mouse.y};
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

}  // namespace game::ui
