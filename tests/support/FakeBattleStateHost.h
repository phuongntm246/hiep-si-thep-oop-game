#pragma once

#include <functional>
#include <utility>
#include <vector>

#include "game/core/CombatRules.h"
#include "game/core/DeckManager.h"
#include "game/core/Enemy.h"
#include "game/core/IBattleStateHost.h"
#include "game/core/Player.h"
#include "support/FakeCombatContext.h"
#include "support/FakeRandom.h"
#include "support/RecordingObserver.h"

namespace game::test {

// Stands in for CombatEngine (TV1) so the battle states (TV2) can be tested without the real engine:
// records what a state asks for and never changes phase by itself.
class FakeBattleStateHost final : public core::IBattleStateHost {
public:
    FakeBattleStateHost(core::Player& player, std::vector<core::Enemy*> enemies, core::CombatRules rules)
        : player_(player),
          enemies_(std::move(enemies)),
          rules_(rules),
          deck_(player.masterDeckView(), rng_, rules.maxHandSize()),
          context_(player, enemies_, rules) {
        deck_.startBattle();
    }

    core::Player& hostPlayer() override { return player_; }
    const std::vector<core::Enemy*>& hostEnemies() override { return enemies_; }
    core::DeckManager& hostDeck() override { return deck_; }
    core::ICombatContext& context() override { return context_; }
    const core::CombatRules& hostRules() override { return rules_; }
    int incrementTurn() override { return ++turn_; }
    int turnCount() const override { return turn_; }
    void requestTransition(core::BattlePhase next) override { transitions.push_back(next); }
    bool checkBattleEnd() override {
        ++endChecks;
        return battleEnds && battleEnds();
    }
    void triggerRelics(core::RelicTrigger moment) override { relicMoments.push_back(moment); }
    core::ICombatObserver& events() override { return hud; }

    const FakeCombatContext& fakeContext() const noexcept { return context_; }

    std::function<bool()> battleEnds;  // stubbed answer of checkBattleEnd(); empty = the battle goes on
    std::vector<core::BattlePhase> transitions;
    std::vector<core::RelicTrigger> relicMoments;
    int endChecks = 0;
    RecordingObserver hud;

private:
    core::Player& player_;
    std::vector<core::Enemy*> enemies_;
    core::CombatRules rules_;
    FakeRandom rng_;
    core::DeckManager deck_;
    FakeCombatContext context_;
    int turn_ = 0;
};

}  // namespace game::test
