#pragma once

#include <cstddef>
#include <optional>

#include "game/app/VisualEventQueue.h"
#include "game/core/CombatEngine.h"
#include "game/core/ICombatObserver.h"

namespace game::app {

// Observer (spec BattleHUDView's raylib-free half): subscribes to the engine for its whole lifetime and turns events
// into VisualEventQueue animations. The UI's BattleHUDView reads queue() to animate; it never computes rules.
class BattleEventFeed final : public core::ICombatObserver {
public:
    explicit BattleEventFeed(core::CombatEngine& engine);  // attaches
    ~BattleEventFeed() override;                           // detaches
    BattleEventFeed(const BattleEventFeed&) = delete;
    BattleEventFeed& operator=(const BattleEventFeed&) = delete;

    void update(float dtSeconds, float speed) { queue_.update(dtSeconds, speed); }
    bool busy() const noexcept { return queue_.busy(); }
    const VisualEventQueue& queue() const noexcept { return queue_; }
    std::optional<core::BattleOutcome> ended() const noexcept { return ended_; }

    void onHpChanged(const core::Combatant& who, int oldHp, int newHp) override;
    void onBlockChanged(const core::Combatant& who, int newBlock) override;
    void onStatusesChanged(const core::Combatant& who) override;
    void onTurnStarted(core::Side side, int turnNumber) override;
    void onCardPlayed(const core::Card& card) override;
    void onPotionUsed(const core::Potion& potion) override;
    void onEnemyPhaseChanged(const core::Enemy& enemy, int phase) override;
    void onEnemyDefeated(const core::Enemy& enemy) override;
    void onBattleEnded(core::BattleOutcome outcome) override;

    // Animation lengths at speed 1 (presentation timing, not game rules).
    static constexpr float kHitSeconds = 0.35f;
    static constexpr float kShortSeconds = 0.2f;
    static constexpr float kBannerSeconds = 0.9f;

private:
    void pushFor(const core::Combatant& who, VisualEventQueue::Kind kind, int amount, float seconds);

    core::CombatEngine& engine_;  // association; outlives the feed
    VisualEventQueue queue_;      // composition
    std::optional<core::BattleOutcome> ended_;
};

}  // namespace game::app
