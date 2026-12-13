#pragma once

#include "ResourceCache.h"

#include <raylib.h>

#include <string>
#include <vector>

namespace game::ui::fx {

// Layer of short-lived texts that pop, rise and fade (damage numbers, "+Giáp", gold gained...).
class FloatingTextLayer final {
public:
    void add(std::string text, Vector2 origin, Color color, FontRole role = FontRole::Heading, float seconds = 1.0f);
    void update(float dt);
    void draw(const ResourceCache& res) const;
    void clear() noexcept { items_.clear(); }

private:
    struct Item {
        std::string text;
        Vector2 origin;
        Color color;
        FontRole role;
        float age;
        float life;
        float drift;  // horizontal px over its life, so stacked numbers fan out
    };
    std::vector<Item> items_;
    int spawned_ = 0;
};

// Full-screen fade used for scene transitions: start(seconds) fades from black to clear.
class ScreenFade final {
public:
    void start(float seconds) noexcept {
        duration_ = seconds;
        left_ = seconds;
    }
    void update(float dt) noexcept { left_ = left_ > dt ? left_ - dt : 0.0f; }
    void draw() const;

private:
    float duration_ = 0.0f;
    float left_ = 0.0f;
};

}  // namespace game::ui::fx
