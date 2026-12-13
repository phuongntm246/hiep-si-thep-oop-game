#pragma once

#include <algorithm>
#include <cmath>

// Easing curves (t in 0..1 -> 0..1) shared by every animation of the UI.
namespace game::ui::ease {

inline float clamp01(float t) noexcept { return std::clamp(t, 0.0f, 1.0f); }
inline float lerp(float a, float b, float t) noexcept { return a + (b - a) * t; }
inline float inQuad(float t) noexcept { return t * t; }
inline float outQuad(float t) noexcept { return 1.0f - (1.0f - t) * (1.0f - t); }
inline float outCubic(float t) noexcept { const float u = 1.0f - t; return 1.0f - u * u * u; }
inline float inOutCubic(float t) noexcept {
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;
}
// Overshoots a little past 1 before settling (pop-in).
inline float outBack(float t) noexcept {
    const float c = 1.70158f;
    const float u = t - 1.0f;
    return 1.0f + (c + 1.0f) * u * u * u + c * u * u;
}
// 0 -> 1 -> 0 (a pulse that peaks in the middle).
inline float bump(float t) noexcept { return std::sin(clamp01(t) * 3.14159265f); }

}  // namespace game::ui::ease
