#pragma once

#include "fx/ParticleEmitter.h"

#include <cstdint>

namespace game::ui {

// Layered dungeon behind the battle: wall, arches, pillars with torches, tiled floor, drifting dust and a
// vignette. The mood only changes colours and props (elite hall, boss throne room).
class BattleBackdrop final {
public:
    enum class Mood { Normal, Elite, Boss };

    explicit BattleBackdrop(Mood mood) noexcept : mood_(mood) {}

    void update(float dtSeconds);
    void draw() const;      // everything behind the combatants
    void drawFront() const; // dust motes and vignette, over the combatants

private:
    Mood mood_;
    float time_ = 0.0f;
    float nextDust_ = 0.0f;
    std::uint32_t seed_ = 12345u;
    fx::ParticleEmitter dust_;  // composition
};

}  // namespace game::ui
