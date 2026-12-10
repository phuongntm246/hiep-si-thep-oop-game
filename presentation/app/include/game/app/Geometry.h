#pragma once

namespace game::app {

// Virtual-screen coordinates (1280x720), independent of any graphics library.
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    constexpr bool contains(Vec2 p) const noexcept { return p.x >= x && p.x < x + width && p.y >= y && p.y < y + height; }
    constexpr Vec2 center() const noexcept { return {x + width / 2.0f, y + height / 2.0f}; }
};

inline constexpr float kScreenWidth = 1280.0f;
inline constexpr float kScreenHeight = 720.0f;

}  // namespace game::app
