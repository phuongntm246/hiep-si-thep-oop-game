#pragma once

#include <string>
#include <utility>
#include <vector>

#include "game/core/CombatRules.h"
#include "game/core/DamageCalculator.h"
#include "game/core/Enemy.h"
#include "game/core/ICombatContext.h"
#include "game/core/Player.h"

namespace game::test {

// ICombatContext without an engine: applies changes directly and logs each call, so effects and AIs
// can be tested in isolation (the DIP seam).
class FakeCombatContext final : public core::ICombatContext {
public:
    FakeCombatContext(core::Player& player, std::vector<core::Enemy*> enemies, core::CombatRules rules)
        : player_(player), enemies_(std::move(enemies)), rules_(rules) {}

    core::Player& combatPlayer() override { return player_; }
    std::vector<core::Enemy*> livingEnemies() override {
        std::vector<core::Enemy*> living;
        for (core::Enemy* e : enemies_)
            if (e->isAlive()) living.push_back(e);
        return living;
    }
    core::DamageResult dealAttackDamage(core::Combatant& source, core::Combatant& target, int base) override {
        log_.push_back("attack");
        return target.takeDamage(core::DamageCalculator::compute(base, &source, target));
    }
    core::DamageResult dealPureDamage(core::Combatant& target, int amount) override {
        log_.push_back("pure");
        return target.takeDamage(core::DamageCalculator::compute(amount, nullptr, target));
    }
    int loseHp(core::Combatant& target, int amount) override {
        log_.push_back("loseHp");
        return target.loseHp(amount);
    }
    void gainBlock(core::Combatant& target, int amount) override {
        log_.push_back("block");
        target.addBlock(amount);
    }
    void applyStatus(core::Combatant& target, core::StatusType type, int stacks) override {
        log_.push_back("status");
        target.applyStatus(core::makeStatus(type, stacks, rules_));
    }
    int heal(core::Combatant& target, int amount) override {
        log_.push_back("heal");
        return target.heal(amount);
    }
    void gainEnergy(int amount) override {
        log_.push_back("energy");
        player_.gainEnergy(amount);
    }
    int drawCards(int count) override {
        log_.push_back("draw");
        cardsRequested_ += count;
        return count;
    }
    void reportPhaseChange(const core::Enemy& enemy, int phase) override { phaseReports_.emplace_back(&enemy, phase); }

    const std::vector<std::string>& log() const noexcept { return log_; }
    int cardsRequested() const noexcept { return cardsRequested_; }
    const std::vector<std::pair<const core::Enemy*, int>>& phaseReports() const noexcept { return phaseReports_; }

private:
    core::Player& player_;
    std::vector<core::Enemy*> enemies_;
    core::CombatRules rules_;
    std::vector<std::string> log_;
    int cardsRequested_ = 0;
    std::vector<std::pair<const core::Enemy*, int>> phaseReports_;
};

}  // namespace game::test
