#include "game/core/effects/LoseHpEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

LoseHpEffect::LoseHpEffect(int amount, EffectTarget target)
    : amount_(detail::requireNonNegative(amount, "LoseHpEffect amount")), target_(target) {}

void LoseHpEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) ctx.loseHp(*t, amount_);
}

}  // namespace game::core
