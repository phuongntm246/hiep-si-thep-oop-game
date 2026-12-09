#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Attack that heals the source by the HP actually removed (blocked damage does not heal).
class LifestealEffect final : public ICardEffect {
public:
    LifestealEffect(int amount, EffectTarget target);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;
    void contributeToIntent(Intent& intent) const override;

private:
    int amount_;
    EffectTarget target_;
};

}  // namespace game::core
