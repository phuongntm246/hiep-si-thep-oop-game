#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

#include "game/core/Types.h"

namespace game::app {

// Turns the engine's synchronous events into a timed FIFO of animations. Only presentation time is scaled by the
// animation speed setting; the game state is already resolved.
class VisualEventQueue final {
public:
    struct StatusChip {
        core::StatusType type = core::StatusType::Strength;
        int stacks = 0;
        bool operator==(const StatusChip& other) const noexcept {
            return type == other.type && stacks == other.stacks;
        }
    };
    enum class Kind { Damage, Heal, Block, Status, CardPlayed, PotionUsed, EnemyDefeated, TurnStarted, BossPhase,
                      BattleEnded, DeckReshuffled };
    struct VisualEvent {
        Kind kind = Kind::Damage;
        core::Side side = core::Side::Player;  // whose widget animates
        std::size_t enemyIndex = 0;            // meaningful when side == Enemy
        int amount = 0;                        // damage/heal/block/phase/turn number
        float duration = 0.0f;                 // seconds at speed 1 (0 = state marker only, nothing to animate)
        // State of that combatant just before this event, so the HUD can show what the player has "seen".
        int blockBefore = 0;                       // Block events
        std::vector<StatusChip> statusesBefore;    // Status events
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
    // The game state is resolved before its animations play, so the HUD subtracts what is still queued behind the
    // current event to show the value the player has "seen" so far.
    // HP still to be lost by that combatant in the events after current() (Damage minus Heal; negative = net heal).
    int pendingHpLoss(core::Side side, std::size_t enemyIndex) const noexcept;
    // True if an event of this kind for that combatant is queued after current().
    bool hasPending(Kind kind, core::Side side, std::size_t enemyIndex) const noexcept {
        return firstPending(kind, side, enemyIndex) != nullptr;
    }
    // First event of this kind for that combatant queued after current(); nullptr if none.
    const VisualEvent* firstPending(Kind kind, core::Side side, std::size_t enemyIndex) const noexcept;
    // True if any queued event (current() included) is of this kind for that side, e.g. the Player TurnStarted
    // that ends an enemy turn's animations.
    bool contains(Kind kind, core::Side side) const noexcept;

private:
    void pop() noexcept;
    std::deque<VisualEvent> events_;
    float elapsed_ = 0.0f;
    std::uint64_t started_ = 0;
};

}  // namespace game::app
