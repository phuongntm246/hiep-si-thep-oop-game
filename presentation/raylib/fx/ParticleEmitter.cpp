#include "fx/ParticleEmitter.h"

#include <algorithm>
#include <cmath>

namespace game::ui::fx {

namespace {
constexpr std::size_t kMaxParticles = 600;
}

float ParticleEmitter::random01() noexcept {
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return static_cast<float>(state_ & 0xFFFFFFu) / static_cast<float>(0x1000000u);
}

void ParticleEmitter::emit(Vector2 origin, int count, const ParticleStyle& style) {
    for (int i = 0; i < count && particles_.size() < kMaxParticles; ++i) {
        const float angle = (style.directionDeg + (random01() - 0.5f) * style.spreadDeg) * DEG2RAD;
        const float speed = style.speedMin + (style.speedMax - style.speedMin) * random01();
        const float life = style.lifeMin + (style.lifeMax - style.lifeMin) * random01();
        particles_.push_back(Particle{origin, Vector2{std::cos(angle) * speed, std::sin(angle) * speed}, life, life,
                                      style.sizeMin + (style.sizeMax - style.sizeMin) * random01(), style.gravity,
                                      style.color});
    }
}

void ParticleEmitter::update(float dt) {
    for (Particle& p : particles_) {
        p.vel.y += p.gravity * dt;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.life -= dt;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(), [](const Particle& p) { return p.life <= 0.0f; }),
                     particles_.end());
}

void ParticleEmitter::draw() const {
    for (const Particle& p : particles_) {
        const float t = p.life / p.maxLife;
        DrawCircleV(p.pos, p.size * 2.2f, Fade(p.color, 0.18f * t));
        DrawCircleV(p.pos, p.size * (0.4f + 0.6f * t), Fade(p.color, t));
    }
}

}  // namespace game::ui::fx
