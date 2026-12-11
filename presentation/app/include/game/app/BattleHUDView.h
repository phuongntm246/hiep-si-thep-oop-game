#pragma once

#include <cstddef>
#include <map>
#include <optional>

#include "game/app/VisualEventQueue.h"
#include "game/core/CombatEngine.h"
#include "game/core/ICombatObserver.h"

namespace game::app {

// Spec "BattleHUDView" (Observer, §7.2.5): subscribes to CombatEngine for its whole lifetime and turns each event
// into a VisualEventQueue animation. Kept raylib-free so it is unit-testable; ui::BattleHUDRenderer only draws it.
class BattleHUDView final : public core::ICombatObserver {
public:
    explicit BattleHUDView(core::CombatEngine& engine);  // attaches
    ~BattleHUDView() override;                           // detaches
    BattleHUDView(const BattleHUDView&) = delete;
    BattleHUDView& operator=(const BattleHUDView&) = delete;

    void update(float dtSeconds, float speed) { queue_.update(dtSeconds, speed); }
    bool busy() const noexcept { return queue_.busy(); }
    const VisualEventQueue& queue() const noexcept { return queue_; }
    std::optional<core::BattleOutcome> ended() const noexcept { return ended_; }

    // Phase announced by onEnemyPhaseChanged for the enemy at that index (1 until a phase change is reported).
    int enemyPhase(std::size_t enemyIndex) const;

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

    core::CombatEngine& engine_;  // association; outlives the view
    VisualEventQueue queue_;      // composition
    std::optional<core::BattleOutcome> ended_;
    std::map<std::size_t, int> phases_;  // enemy index -> announced phase
};

}  // namespace game::app
