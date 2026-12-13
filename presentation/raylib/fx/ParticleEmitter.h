#pragma once

#include <raylib.h>

#include <cstdint>
#include <vector>

namespace game::ui::fx {

// How a burst of particles looks and moves (presentation only).
struct ParticleStyle {
    Color color{255, 255, 255, 255};
    float speedMin = 40.0f;
    float speedMax = 160.0f;
    float lifeMin = 0.3f;
    float lifeMax = 0.8f;
    float sizeMin = 2.0f;
    float sizeMax = 5.0f;
    float gravity = 0.0f;     // px/s^2, positive = falls
    float spreadDeg = 360.0f; // cone width around directionDeg
    float directionDeg = -90.0f;
};

// Small pooled particle system: emit bursts, update, draw. Owns its particles (composition) and its own
// deterministic random stream, so it never touches the game's IRandom.
class ParticleEmitter final {
public:
    void emit(Vector2 origin, int count, const ParticleStyle& style);
    void update(float dt);
    void draw() const;  // soft additive-looking dots
    void clear() noexcept { particles_.clear(); }
    bool empty() const noexcept { return particles_.empty(); }

private:
    struct Particle {
        Vector2 pos;
        Vector2 vel;
        float life;
        float maxLife;
        float size;
        float gravity;
        Color color;
    };
    float random01() noexcept;

    std::vector<Particle> particles_;
    std::uint32_t state_ = 0x9E3779B9u;
};

}  // namespace game::ui::fx
