#include "game/core/effects/ApplyStatusEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"
#include "game/core/Intent.h"
#include "game/core/effects/TargetResolver.h"

namespace game::core {

ApplyStatusEffect::ApplyStatusEffect(StatusType status, int stacks, EffectTarget target)
    : status_(status), stacks_(detail::requireNonNegative(stacks, "ApplyStatusEffect stacks")), target_(target) {}

void ApplyStatusEffect::execute(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (Combatant* t : detail::resolveTargets(target_, source, target, ctx)) ctx.applyStatus(*t, status_, stacks_);
}

void ApplyStatusEffect::contributeToIntent(Intent& intent) const { intent.addStatus(StatusGrant(status_, stacks_, target_ == EffectTarget::Self)); }

}  // namespace game::core
