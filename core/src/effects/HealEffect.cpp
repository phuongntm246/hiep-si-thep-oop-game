#include "game/core/effects/HealEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

HealEffect::HealEffect(int amount, EffectTarget target)
    : amount_(detail::requireNonNegative(amount, "HealEffect amount")), target_(target) {}

void HealEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) ctx.heal(*t, amount_);
}

}  // namespace game::core
