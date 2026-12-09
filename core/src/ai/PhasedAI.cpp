#include "game/core/ai/PhasedAI.h"

#include <stdexcept>
#include <utility>

#include "../Require.h"
#include "game/core/Enemy.h"
#include "game/core/ICombatContext.h"

namespace game::core {

PhasedAI::PhasedAI(std::unique_ptr<IEnemyAI> phase1, std::unique_ptr<IEnemyAI> phase2, int thresholdHp,
                   std::vector<std::unique_ptr<ICardEffect>> onEnterEffects)
    : phase1_(std::move(phase1)),
      phase2_(std::move(phase2)),
      thresholdHp_(detail::requireNonNegative(thresholdHp, "PhasedAI thresholdHp")),
      onEnterEffects_(std::move(onEnterEffects)) {
    if (!phase1_ || !phase2_) throw std::invalid_argument("PhasedAI: null phase AI");
    detail::requireNoNulls(onEnterEffects_, "PhasedAI onEnterEffects");
}

const EnemyMove& PhasedAI::decideNextMove(const Enemy& self) { return current().decideNextMove(self); }

void PhasedAI::executeMove(Enemy& self, ICombatContext& ctx) {
    if (phase_ == 1 && self.isAlive() && self.currentHp() <= thresholdHp_) {
        phase_ = 2;
        for (const auto& effect : onEnterEffects_) effect->execute(self, nullptr, ctx);
        self.replan(phase2_->decideNextMove(self));
        ctx.reportPhaseChange(self, phase_);
    }
    current().executeMove(self, ctx);
}

}  // namespace game::core
