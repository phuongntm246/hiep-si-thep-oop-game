#include "game/core/effects/DamageEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/Intent.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

DamageEffect::DamageEffect(int amount, EffectTarget target, int hits)
    : amount_(detail::requireNonNegative(amount, "DamageEffect amount")), target_(target), hits_(detail::requirePositive(hits, "DamageEffect hits")) {}

void DamageEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) {
        for (int i = 0; i < hits_ && t->isAlive(); ++i) ctx.dealAttackDamage(source, *t, amount_);
    }
}

void DamageEffect::contributeToIntent(Intent& intent) const { intent.addAttack(amount_, hits_); }

}  // namespace game::core
