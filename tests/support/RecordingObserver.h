#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "game/core/Card.h"
#include "game/core/Combatant.h"
#include "game/core/Enemy.h"
#include "game/core/ICombatObserver.h"
#include "game/core/Potion.h"

namespace game::test {

// Logs every event as a short string; an optional hook runs after each event (re-entrancy tests).
class RecordingObserver final : public core::ICombatObserver {
public:
    std::function<void(const std::string&)> hook;

    void onHpChanged(const core::Combatant& who, int oldHp, int newHp) override {
        record("Hp:" + who.name() + ":" + std::to_string(oldHp) + "->" + std::to_string(newHp));
    }
    void onBlockChanged(const core::Combatant& who, int newBlock) override {
        record("Block:" + who.name() + ":" + std::to_string(newBlock));
    }
    void onStatusesChanged(const core::Combatant& who) override { record("Statuses:" + who.name()); }
    void onEnergyChanged(int current, int max) override {
        record("Energy:" + std::to_string(current) + "/" + std::to_string(max));
    }
    void onTurnStarted(core::Side side, int turnNumber) override {
        record(std::string("TurnStarted:") + (side == core::Side::Player ? "Player:" : "Enemy:") + std::to_string(turnNumber));
    }
    void onHandChanged() override { record("Hand"); }
    void onDeckReshuffled() override { record("Reshuffle"); }
    void onCardPlayed(const core::Card& card) override { record("CardPlayed:" + card.id()); }
    void onPotionUsed(const core::Potion& potion) override { record("PotionUsed:" + potion.id()); }
    void onIntentChanged(const core::Enemy& enemy) override { record("Intent:" + enemy.name()); }
    void onEnemyPhaseChanged(const core::Enemy& enemy, int phase) override {
        record("Phase:" + enemy.name() + ":" + std::to_string(phase));
    }
    void onEnemyDefeated(const core::Enemy& enemy) override { record("Defeated:" + enemy.name()); }
    void onCommandRejected(core::CommandResult reason) override {
        record("Rejected:" + std::to_string(static_cast<int>(reason)));
    }
    void onBattleEnded(core::BattleOutcome outcome) override {
        record(std::string("BattleEnded:") + (outcome == core::BattleOutcome::Victory ? "Victory" : "Defeat"));
    }

    const std::vector<std::string>& events() const noexcept { return events_; }
    bool has(const std::string& event) const { return indexOf(event) >= 0; }
    // Position of the first event equal to `event`, or -1.
    long indexOf(const std::string& event) const {
        const auto it = std::find(events_.begin(), events_.end(), event);
        return it == events_.end() ? -1 : static_cast<long>(it - events_.begin());
    }
    std::size_t count(const std::string& event) const {
        return static_cast<std::size_t>(std::count(events_.begin(), events_.end(), event));
    }
    void clear() { events_.clear(); }

private:
    void record(std::string event) {
        events_.push_back(event);
        if (hook) hook(event);
    }

    std::vector<std::string> events_;
};

}  // namespace game::test
