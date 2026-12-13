#pragma once

#include "fx/Easing.h"

#include <raylib.h>

#include <algorithm>

namespace game::ui::fx {

// Critically-damped-ish spring: `value` chases `target` smoothly whatever the frame rate.
struct Spring {
    float value = 0.0f;
    float velocity = 0.0f;
    float target = 0.0f;

    void snap(float v) noexcept {
        value = target = v;
        velocity = 0.0f;
    }
    void update(float dt, float stiffness = 220.0f, float damping = 24.0f) noexcept {
        // Sub-step so a long frame cannot make the integration explode.
        for (float left = std::min(dt, 0.1f); left > 0.0f; left -= 1.0f / 120.0f) {
            const float h = std::min(left, 1.0f / 120.0f);
            velocity += ((target - value) * stiffness - velocity * damping) * h;
            value += velocity * h;
        }
    }
};

struct Spring2 {
    Spring x;
    Spring y;

    void snap(Vector2 v) noexcept {
        x.snap(v.x);
        y.snap(v.y);
    }
    void setTarget(Vector2 v) noexcept {
        x.target = v.x;
        y.target = v.y;
    }
    void update(float dt, float stiffness = 220.0f, float damping = 24.0f) noexcept {
        x.update(dt, stiffness, damping);
        y.update(dt, stiffness, damping);
    }
    Vector2 value() const noexcept { return Vector2{x.value, y.value}; }
};

// Fixed-length 0..1 timer for one-shot animations (lunge, flash, fade).
class Tween final {
public:
    void start(float seconds) noexcept {
        duration_ = seconds;
        elapsed_ = 0.0f;
    }
    void update(float dt) noexcept { elapsed_ = std::min(elapsed_ + dt, duration_); }
    bool active() const noexcept { return elapsed_ < duration_; }
    float t() const noexcept { return duration_ > 0.0f ? elapsed_ / duration_ : 1.0f; }  // 1 when idle

private:
    float duration_ = 0.0f;
    float elapsed_ = 0.0f;
};

}  // namespace game::ui::fx
