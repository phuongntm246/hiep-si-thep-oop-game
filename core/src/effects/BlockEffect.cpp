#include "game/core/effects/BlockEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/Intent.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

BlockEffect::BlockEffect(int amount, EffectTarget target)
    : amount_(detail::requireNonNegative(amount, "BlockEffect amount")), target_(target) {}

void BlockEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) ctx.gainBlock(*t, amount_);
}

void BlockEffect::contributeToIntent(Intent& intent) const { intent.addBlock(amount_); }

}  // namespace game::core
