#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <vector>

#include "game/app/VisualEventQueue.h"
#include "game/core/CombatEngine.h"
#include "game/core/ICombatObserver.h"

namespace game::app {

// Spec "BattleHUDView" (Observer, §7.2.5): subscribes to CombatEngine for its whole lifetime and turns each event
// that needs feedback into a VisualEventQueue animation (push). Values that need none (energy, hand, intents) are
// read from the engine each frame by ui::BattleHUDRenderer (pull), so those events are not overridden.
// Kept raylib-free so it is unit-testable; ui::BattleHUDRenderer only draws it.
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

    // Block / statuses as the player has "seen" them: the live value, or the value before the first still-queued
    // change of that combatant (so chips update in step with the animations, like the HP bars).
    int shownBlock(core::Side side, std::size_t enemyIndex) const;
    std::vector<VisualEventQueue::StatusChip> shownStatuses(core::Side side, std::size_t enemyIndex) const;

    // Phase announced by onEnemyPhaseChanged for the enemy at that index (1 until a phase change is reported).
    int enemyPhase(std::size_t enemyIndex) const;

    void onHpChanged(const core::Combatant& who, int oldHp, int newHp) override;
    void onBlockChanged(const core::Combatant& who, int newBlock) override;
    void onStatusesChanged(const core::Combatant& who) override;
    void onTurnStarted(core::Side side, int turnNumber) override;
    void onDeckReshuffled() override;  // UC03 «extend»: discard pile shuffled into the draw pile
    void onCardPlayed(const core::Card& card) override;
    void onPotionUsed(const core::Potion& potion) override;
    void onEnemyPhaseChanged(const core::Enemy& enemy, int phase) override;
    void onEnemyDefeated(const core::Enemy& enemy) override;
    void onBattleEnded(core::BattleOutcome outcome) override;

    // Animation lengths at speed 1 (presentation timing, not game rules).
    static constexpr float kHitSeconds = 0.35f;
    static constexpr float kShortSeconds = 0.2f;
    static constexpr float kBannerSeconds = 0.9f;
    static constexpr float kToastSeconds = 0.6f;

private:
    static VisualEventQueue::VisualEvent event(VisualEventQueue::Kind kind, core::Side side, int amount, float seconds);
    static std::vector<VisualEventQueue::StatusChip> snapshot(const core::Combatant& who);
    VisualEventQueue::VisualEvent eventFor(const core::Combatant& who, VisualEventQueue::Kind kind, int amount,
                                           float seconds) const;
    const core::Combatant& combatant(core::Side side, std::size_t enemyIndex) const;

    core::CombatEngine& engine_;  // association; outlives the view
    VisualEventQueue queue_;      // composition
    std::optional<core::BattleOutcome> ended_;
    std::map<std::size_t, int> phases_;  // enemy index -> announced phase
    // Last reported Block / statuses per combatant: the "before" state stored in the next change's event.
    std::map<const core::Combatant*, int> lastBlock_;
    std::map<const core::Combatant*, std::vector<VisualEventQueue::StatusChip>> lastStatuses_;
};

}  // namespace game::app
