#include "game/core/effects/PureDamageEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/Intent.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

PureDamageEffect::PureDamageEffect(int amount, EffectTarget target, int hits)
    : amount_(detail::requireNonNegative(amount, "PureDamageEffect amount")), target_(target), hits_(detail::requirePositive(hits, "PureDamageEffect hits")) {}

void PureDamageEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) {
        for (int i = 0; i < hits_ && t->isAlive(); ++i) ctx.dealPureDamage(*t, amount_);
    }
}

void PureDamageEffect::contributeToIntent(Intent& intent) const { intent.addAttack(amount_, hits_); }

}  // namespace game::core
