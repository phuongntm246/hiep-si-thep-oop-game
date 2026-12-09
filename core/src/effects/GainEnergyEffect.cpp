#include "game/core/effects/GainEnergyEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"

namespace game::core {

GainEnergyEffect::GainEnergyEffect(int amount)
    : amount_(detail::requireNonNegative(amount, "GainEnergyEffect amount")) {}

void GainEnergyEffect::execute(Combatant& /*source*/, Combatant* /*target*/, ICombatContext& ctx) const {
    ctx.gainEnergy(amount_);
}

}  // namespace game::core
