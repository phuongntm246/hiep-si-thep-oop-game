#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>

#include "game/core/Types.h"

namespace game::app {

// Turns the engine's synchronous events into a timed FIFO of animations. Only presentation time is scaled by the
// animation speed setting; the game state is already resolved.
class VisualEventQueue final {
public:
    enum class Kind { Damage, Heal, Block, Status, CardPlayed, PotionUsed, EnemyDefeated, TurnStarted, BossPhase,
                      BattleEnded };
    struct VisualEvent {
        Kind kind = Kind::Damage;
        core::Side side = core::Side::Player;  // whose widget animates
        std::size_t enemyIndex = 0;            // meaningful when side == Enemy
        int amount = 0;                        // damage/heal/block/phase/turn number
        float duration = 0.0f;                 // seconds at speed 1
    };

    void push(const VisualEvent& event);
    void update(float dtSeconds, float speed);  // effective time = dt * speed
    bool busy() const noexcept { return !events_.empty(); }
    std::size_t size() const noexcept { return events_.size(); }
    const VisualEvent* current() const noexcept { return events_.empty() ? nullptr : &events_.front(); }
    float progress() const noexcept;  // 0..1 of the current event
    void clear() noexcept;
    // Number of events that have become current() so far (lets the HUD start a sound once per animation).
    std::uint64_t startedCount() const noexcept { return started_; }

private:
    void pop() noexcept;
    std::deque<VisualEvent> events_;
    float elapsed_ = 0.0f;
    std::uint64_t started_ = 0;
};

}  // namespace game::app
