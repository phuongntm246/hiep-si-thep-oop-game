#include "game/core/effects/DrawCardsEffect.h"

#include "../Require.h"
#include "game/core/Combatant.h"
#include "game/core/ICombatContext.h"

namespace game::core {

DrawCardsEffect::DrawCardsEffect(int count)
    : count_(detail::requireNonNegative(count, "DrawCardsEffect count")) {}

void DrawCardsEffect::execute(Combatant& /*source*/, Combatant* /*target*/, ICombatContext& ctx) const {
    ctx.drawCards(count_);
}

}  // namespace game::core
