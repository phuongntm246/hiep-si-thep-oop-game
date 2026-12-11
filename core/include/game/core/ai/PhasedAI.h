#pragma once

#include <memory>
#include <vector>

#include "game/core/ICardEffect.h"
#include "game/core/IEnemyAI.h"

namespace game::core {

// Strategy that selects one of two sub-strategies by phase (State-like phase switch): every call is delegated to
// exactly one of them. Switches to phase 2 once, at the start of the enemy's own turn, when its HP <= thresholdHp;
// runs the on-enter effects and replaces the planned move.
class PhasedAI final : public IEnemyAI {
public:
    PhasedAI(std::unique_ptr<IEnemyAI> phase1, std::unique_ptr<IEnemyAI> phase2, int thresholdHp,
             std::vector<std::unique_ptr<ICardEffect>> onEnterEffects);
    int phase() const noexcept { return phase_; }  // 1 or 2
    void decideNextMove(const Enemy& self) override;
    const EnemyMove* plannedMove() const noexcept override { return current().plannedMove(); }
    void executeMove(Enemy& self, ICombatContext& ctx) override;

private:
    IEnemyAI& current() noexcept { return phase_ == 1 ? *phase1_ : *phase2_; }
    const IEnemyAI& current() const noexcept { return phase_ == 1 ? *phase1_ : *phase2_; }

    std::unique_ptr<IEnemyAI> phase1_;  // composition
    std::unique_ptr<IEnemyAI> phase2_;  // composition
    int thresholdHp_;
    std::vector<std::unique_ptr<ICardEffect>> onEnterEffects_;
    int phase_ = 1;
};

}  // namespace game::core
