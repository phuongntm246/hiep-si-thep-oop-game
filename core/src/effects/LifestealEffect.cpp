#include "game/core/effects/LifestealEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/Intent.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

LifestealEffect::LifestealEffect(int amount, EffectTarget target)
    : amount_(detail::requireNonNegative(amount, "LifestealEffect amount")), target_(target) {}

void LifestealEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) {
        const DamageResult result = ctx.dealAttackDamage(source, *t, amount_);
        ctx.heal(source, result.hpLost());
    }
}

void LifestealEffect::contributeToIntent(Intent& intent) const { intent.addAttack(amount_, 1); }

}  // namespace game::core
